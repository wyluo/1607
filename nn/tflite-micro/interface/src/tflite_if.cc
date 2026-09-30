/***************************************************************************
 *
 * Copyright 2015-2025 BES.
 * All rights reserved. All unpublished rights reserved.
 *
 * No part of this work may be used or reproduced in any form or by any
 * means, or stored in a database or retrieval system, without prior written
 * permission of BES.
 *
 * Use of this work is governed by a license granted by BES.
 * This work contains confidential and proprietary information of
 * BES. which is protected by copyright, trade secret,
 * trademark and other intellectual property rights.
 *
 ****************************************************************************/
#include "tflite_if.h"
#include "hal_trace.h"

#include "tensorflow/lite/micro/micro_interpreter.h"
#include "tensorflow/lite/micro/micro_profiler_interface.h"
#include "tensorflow/lite/micro/micro_mutable_op_resolver.h"
#include "tensorflow/lite/micro/cortex_m_generic/debug_log_callback.h"
#include "tensorflow/lite/schema/schema_utils.h"

#ifndef TFLM_OPERATORS_NUM
#define TFLM_OPERATORS_NUM 98
#endif

struct TfLiteTensor;

struct TfliteState {
    uint8_t *tensor_arena;
    size_t tensor_arena_size;
    const tflite::Model *model = nullptr;
    tflite::MicroOpResolver *micro_op_resolver;
    tflite::MicroInterpreter *interpreter = nullptr;
    tflite::MicroProfilerInterface *profiler = nullptr;
    TfliteOpResolver *op_resolver = nullptr;
    custom_allocator *allocator;
};

struct TfliteOpResolver {
    tflite::MicroMutableOpResolver<TFLM_OPERATORS_NUM> impl;
    custom_allocator *allocator;
};

#define TFLITE_IF_DEFINE_OP(op_name) \
    void tflite_if_op_add_##op_name(TfliteOpResolver *resolver) { resolver->impl.Add##op_name(); }
TFLITE_IF_FOREACH_OP(TFLITE_IF_DEFINE_OP)
#undef TFLITE_IF_DEFINE_OP

static TfliteOpResolver* CreateResolver(custom_allocator *allocator) {
    if (!allocator) return nullptr;

    void *mem = allocator->calloc(1, sizeof(TfliteOpResolver));
    if (!mem) return nullptr;

    TfliteOpResolver *resolver = new (mem) TfliteOpResolver();
    resolver->allocator = allocator;
    return resolver;
}

static void DestroyResolver(TfliteOpResolver *resolver) {
    if (!resolver) return;

    custom_allocator *allocator = resolver->allocator;
    resolver->~TfliteOpResolver();
    allocator->free(resolver);
}

static void CleanDCache(TfliteState *st) {
#if defined(CPU_CACHE_ENABLE) && defined(__DCACHE_PRESENT) && (__DCACHE_PRESENT == 1U)
    // Make sure the tensor arena is 32 byte aligned (or aligned to your systems cache line size)
    // Clean the cache for the whole tensor arena as it's unknown if the IFM tensors are aligned
    // according to cache line requirements.
    SCB_CleanDCache_by_Addr(reinterpret_cast<uint32_t *>(st->tensor_arena), st->tensor_arena_size);
#endif
}

static void TfluDebugLog(const char *s) {
     TRACE(TR_LEVEL_DEBUG, "%s", s);
}

static const tflite::Model *GetModel(const void *buffer, size_t size) {
    // Verify buffer
    flatbuffers::Verifier base_verifier(reinterpret_cast<const uint8_t *>(buffer), size);
    if (!tflite::VerifyModelBuffer(base_verifier)) {
        TRACE(TR_LEVEL_ERROR, "The model is not valid\n");
        return nullptr;
    }

    // Create model handle
    const tflite::Model *model = tflite::GetModel(buffer);
    if (model->subgraphs() == nullptr) {
        TRACE(TR_LEVEL_ERROR, "Nullptr subgraph\n");
        return nullptr;
    }

    return model;
}

static bool CreateInterpreter(TfliteState *st) {
    if (!st || !st->model || !st->micro_op_resolver) {
        return false;
    }

    void *mem = st->allocator->calloc(1, sizeof(tflite::MicroInterpreter));
    if (!mem) {
        TRACE(TR_LEVEL_ERROR, "CreateInterpreter calloc failed.");
        return false;
    }

    st->interpreter = new (mem)tflite::MicroInterpreter(
        st->model,
        *(st->micro_op_resolver),
        st->tensor_arena,
        st->tensor_arena_size,
        nullptr,
        st->profiler
    );

    if (!st->interpreter) {
        TRACE(TR_LEVEL_ERROR, "CreateInterpreter Variable definition failed.");
        st->allocator->free(mem);
        return false;
    }

    return true;
}

static void FreeMem(TfliteState *st)
{
    if (!st) {
        return;
    }

    if (st->interpreter) {
        st->allocator->free(st->interpreter);
        st->interpreter = nullptr;
    }

    if (st->op_resolver) {
        DestroyResolver(st->op_resolver);
        st->op_resolver = nullptr;
    }

    st->allocator->free(st);
}

TfliteState *tflite_if_create(
    uint8_t **inputs,
    uint8_t **outputs,
    uint8_t *tensor_arena,
    size_t tensor_arena_size,
    const void *model_data,
    size_t model_size,
    tflite_if_register_ops_cb register_ops,
    custom_allocator *allocator)
{
    // Validate essential parameters
    if (!inputs || !outputs || !tensor_arena || !model_data || !allocator || !register_ops) {
        TRACE(TR_LEVEL_ERROR, "Invalid null parameter(s)");
        return nullptr;
    }

    // Register debug log callback for profiling
#if !defined(XTENSA)
    RegisterDebugLogCallback(TfluDebugLog);
#endif

    TfliteState *st = (TfliteState*)allocator->calloc(1, sizeof(TfliteState));
    if (st == nullptr) {
        TRACE(TR_LEVEL_ERROR, "TfliteState calloc failed.");
        return nullptr;
    }
    st->allocator = allocator;
    st->tensor_arena = tensor_arena;
    st->tensor_arena_size = tensor_arena_size;

    // Get model handle and verify that the version is correct
    st->model = GetModel(model_data, model_size);
    if (st->model == nullptr) {
        FreeMem(st);
        TRACE(TR_LEVEL_ERROR, "Invalid model");
        return nullptr;
    }

    st->op_resolver = CreateResolver(allocator);
    if (!st->op_resolver) {
        FreeMem(st);
        TRACE(TR_LEVEL_ERROR, "Resolver create failed");
        return nullptr;
    }

    // Create the TFL micro interpreter
    register_ops(st->op_resolver);
    st->micro_op_resolver = &st->op_resolver->impl;
    st->profiler = nullptr;
    bool status = CreateInterpreter(st);
    if (!status) {
        FreeMem(st);
        TRACE(TR_LEVEL_ERROR, "Failed to create interpreter for inference");
        return nullptr;
    }

    // Allocate tensors
    TfLiteStatus tflite_status = st->interpreter->AllocateTensors();
    if (tflite_status != kTfLiteOk) {
        FreeMem(st);
        TRACE(TR_LEVEL_ERROR, "Failed to allocate tensors for inference");
        return nullptr;
    }

    TRACE(TR_LEVEL_INFO, "tflite interpreter: inputs size %d", st->interpreter->inputs_size());
    for (size_t i = 0; i < st->interpreter->inputs_size(); ++i) {
        TfLiteTensor *tensor = st->interpreter->input(i);
        if (tensor != nullptr && tensor->bytes > 0) {
            inputs[i] = tensor->data.uint8;
            TRACE(TR_LEVEL_INFO, "tflite interpreter: inputs[%d] size %d", i, tensor->bytes);
        }
    }

    TRACE(TR_LEVEL_INFO, "tflite interpreter: outputs size %d", st->interpreter->outputs_size());
    for (size_t i = 0; i < st->interpreter->outputs_size(); ++i) {
        TfLiteTensor *tensor = st->interpreter->output(i);
        if (tensor != nullptr && tensor->bytes > 0) {
            outputs[i] = tensor->data.uint8;
            TRACE(TR_LEVEL_INFO, "tflite interpreter: outputs[%d] size %d", i, tensor->bytes);
        }
    }

    size_t arena_used_size = st->interpreter->arena_used_bytes();
    TRACE(TR_LEVEL_INFO, "arena_used_size: %d", arena_used_size);

    return st;
}

bool tflite_if_process(TfliteState *st)
{
    if (!st || !st->interpreter) {
        TRACE(TR_LEVEL_ERROR, "Invalid state or interpreter");
        return false;
    }

    // Clean the data cache for the tensor arena so IFM data is available in memory for NPU
    CleanDCache(st);

    // Run the inference
    TfLiteStatus status =  st->interpreter->Invoke();
    if (status != kTfLiteOk) {
        TRACE(TR_LEVEL_ERROR, "Inference failed (status: %d)", status);
        return false;
    }

    return true;
}

void tflite_if_destory(TfliteState *st)
{
    if (!st) {
        return;
    }

    FreeMem(st);
}

int tflite_if_diagnose_ops(
    const void *model_data,
    size_t model_size,
    tflite_if_register_ops_cb register_ops,
    custom_allocator *allocator)
{
    if (!model_data || !allocator || !register_ops) {
        TRACE(TR_LEVEL_ERROR, "Invalid null parameter(s)");
        return -1;
    }

    const tflite::Model *model = tflite::GetModel(model_data);
    if (model == nullptr || model->subgraphs() == nullptr) {
        TRACE(TR_LEVEL_ERROR, "Invalid model");
        return -1;
    }

    auto *opcodes = model->operator_codes();
    if (opcodes == nullptr) {
        TRACE(TR_LEVEL_ERROR, "No operator codes in model");
        return -1;
    }

    TfliteOpResolver *resolver = CreateResolver(allocator);
    if (!resolver) {
        TRACE(TR_LEVEL_ERROR, "Resolver create failed");
        return -1;
    }
    register_ops(resolver);

    int missing_count = 0;
    TRACE(TR_LEVEL_INFO, "[%s] Checking %d operator codes...", __func__, opcodes->size());
    for (size_t i = 0; i < opcodes->size(); i++) {
        const auto *opcode = opcodes->Get(i);
        auto builtin_code = tflite::GetBuiltinCode(opcode);

        const TFLMRegistration *reg = nullptr;
        if (builtin_code == tflite::BuiltinOperator_CUSTOM) {
            const char *custom_name = opcode->custom_code() ? opcode->custom_code()->c_str() : "(null)";
            reg = resolver->impl.FindOp(custom_name);
            if (reg == nullptr) {
                TRACE(TR_LEVEL_ERROR, "[%s] missing custom op: %s", __func__, custom_name);
                missing_count++;
            }
        } else {
            reg = resolver->impl.FindOp(builtin_code);
            if (reg == nullptr) {
                // Convert ALL_CAPS name to CamelCase for easier lookup of register functions
                // TRANSPOSE -> Transpose, AVERAGE_POOL_2D -> AveragePool2D
                char camel_name[64];
                const char *upper_name = tflite::EnumNameBuiltinOperator(builtin_code);
                size_t si = 0, di = 0;
                bool new_word = true;
                while (upper_name[si] && di < sizeof(camel_name) - 1) {
                    char c = upper_name[si++];
                    if (c == '_') { new_word = true; continue; }
                    bool is_alpha = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
                    if (new_word) {
                        if (is_alpha && c >= 'a' && c <= 'z') c -= 32;
                        new_word = false;
                    } else {
                        if (is_alpha) {
                            // Letter after a digit stays uppercase (e.g. 2D), otherwise lowercase
                            if (di > 0 && camel_name[di-1] >= '0' && camel_name[di-1] <= '9') {
                                if (c >= 'a' && c <= 'z') c -= 32;
                            } else {
                                if (c >= 'A' && c <= 'Z') c += 32;
                            }
                        }
                    }
                    camel_name[di++] = c;
                }
                camel_name[di] = '\0';
                TRACE(TR_LEVEL_ERROR, "tflite_if_op_add_%s(r);", camel_name);
                missing_count++;
            }
        }
    }

    if (missing_count == 0) {
        TRACE(TR_LEVEL_INFO, "[%s] All operators registered.", __func__);
    } else {
        TRACE(TR_LEVEL_ERROR, "[%s] %d operator(s) not registered.", __func__, missing_count);
    }

    DestroyResolver(resolver);
    return missing_count;
}
