/*
 * SPDX-FileCopyrightText: Copyright 2019-2024 Arm Limited and/or its affiliates <open-source-office@arm.com>
 * SPDX-License-Identifier: Apache-2.0
 *
 * Licensed under the Apache License, Version 2.0 (the License); you may
 * not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an AS IS BASIS, WITHOUT
 * WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#ifndef INFERENCE_PROCESS_OPS_RESOLVER
#include "micro_mutable_all_ops_resolver.h"
#else
#define _STRINGIFY(a) #a
#define STRINGIFY(a)  _STRINGIFY(a)
#include STRINGIFY(INFERENCE_PROCESS_OPS_RESOLVER)
#endif
#include "tensorflow/lite/micro/cortex_m_generic/debug_log_callback.h"
#include "tensorflow/lite/micro/micro_interpreter.h"
#include "tensorflow/lite/micro/micro_time.h"
#include "tensorflow/lite/schema/schema_generated.h"

#include "arm_profiler.hpp"
#include "cmsis_compiler.h"
#include "crc.hpp"
#include "ethosu_log.h"
#include "inference_process.hpp"
#include "hal_timer.h"

#include <inttypes.h>

// BES modification. Use to print uint64_t value. The print format is %u%u
#ifndef U64_TO_2_U32
#define U64_TO_2_U32(val)   (uint32_t)((val) >> 32), (uint32_t)(val)
#endif

using namespace std;

namespace {
const char *BASE64 = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

void printBase64(const uint8_t *data, size_t len) {
    size_t count     = len / 3;
    size_t remainder = len % 3;
    char buf[]       = "====";
    while (count--) {
        buf[0] = BASE64[data[0] >> 2];
        buf[1] = BASE64[(data[0] & 3) << 4 | data[1] >> 4];
        buf[2] = BASE64[(data[1] & 0xf) << 2 | data[2] >> 6];
        buf[3] = BASE64[data[2] & 0x3f];
        LOG("%s", buf);
        data += 3;
    }
    if (remainder) {
        uint8_t b2 = remainder > 1 ? data[1] : 0;
        buf[0]     = BASE64[data[0] >> 2];
        buf[1]     = BASE64[(data[0] & 3) << 4 | b2 >> 4];
        buf[2]     = remainder > 1 ? BASE64[(b2 & 0xf) << 2] : '=';
        buf[3]     = '=';
        LOG("%s", buf);
    }
}

} // namespace

namespace InferenceProcess {
DataPtr::DataPtr(void *_data, size_t _size) : data(_data), size(_size) {}

char *DataPtr::begin() const {
    return static_cast<char *>(data);
}

char *DataPtr::end() const {
    return static_cast<char *>(data) + size;
}

InferenceJob::InferenceJob() : numBytesToPrint(0), externalContext(nullptr) {}

InferenceJob::InferenceJob(const string &_name,
                           const DataPtr &_networkModel,
                           const vector<DataPtr> &_input,
                           const vector<DataPtr> &_output,
                           const vector<DataPtr> &_expectedOutput,
                           const size_t _numBytesToPrint,
                           void *_externalContext) :
    name(_name),
    networkModel(_networkModel), input(_input), output(_output), expectedOutput(_expectedOutput),
    numBytesToPrint(_numBytesToPrint), externalContext(_externalContext) {}

void InferenceProcess::cleanDCache() {
#if defined(CPU_CACHE_ENABLE) && defined(__DCACHE_PRESENT) && (__DCACHE_PRESENT == 1U)
    // Make sure the tensor arena is 32 byte aligned (or aligned to your systems cache line size)
    // Clean the cache for the whole tensor arena as it's unknown if the IFM tensors are aligned
    // according to cache line requirements.
    SCB_CleanDCache_by_Addr(reinterpret_cast<uint32_t *>(tensorArena), tensorArenaSize);
#endif
}

#ifdef BES_MODIFICATION
extern "C" void ethosu_runtime_print(void);
#endif
InferenceProcess::InferenceProcess(uint8_t *_tensorArena, size_t _tensorArenaSize) :
    tensorArena(_tensorArena), tensorArenaSize(_tensorArenaSize), interpreter_(nullptr) {}


bool InferenceProcess::init(InferenceJob &job) {
    // Register debug log callback for profiling
    RegisterDebugLogCallback(tfluDebugLog);

    // Get model handle and verify that the version is correct
    const tflite::Model *model = parser.getModel(job.networkModel.data, job.networkModel.size);
    if (model == nullptr) {
        LOG_ERR("Invalid model");
        return true;
    }

    // Create the TFL micro interpreter
#ifdef BES_MODIFICATION
    get_resolver();
#else
    tflite::MicroMutableOpResolver<kNumberOperators> resolver = get_resolver();
#endif

    // tflite::MicroInterpreter interpreter(model, micro_op_resolver, tensorArena, tensorArenaSize, nullptr, &profiler);
    interpreter_ = std::make_unique<tflite::MicroInterpreter>(
            model, micro_op_resolver, tensorArena, tensorArenaSize, nullptr, &profiler);

    // Allocate tensors
    TfLiteStatus status = interpreter_->AllocateTensors();
    if (status != kTfLiteOk) {
        LOG_ERR("Failed to allocate tensors for inference: job=%s", job.name.c_str());
        return true;
    }

    // Set external context
    if (job.externalContext != nullptr) {
        interpreter_->SetMicroExternalContext(job.externalContext);
    }

    return true;
}

bool InferenceProcess::process(InferenceJob &job) {
    bool is_first_run = true;
    LOG("########## Running inference job: %s ##########\n", job.name.c_str());

    // Copy IFM data from job descriptor to TFLu arena
    if (copyIfm(job, *interpreter_)) {
        return true;
    }

    for (int i = 1; i < 10; i++) {
        // Clean the data cache for the tensor arena so IFM data is available in memory for NPU
        cleanDCache();

#ifdef BES_MODIFICATION
        // Get the current sys timer
        uint32_t cpuTicksBegin = hal_fast_sys_timer_get();
#endif
        // Get the current cycle counter value
        uint32_t cpuCyclesBegin = tflite::GetCurrentTimeTicks();

        // Run the inference
        TfLiteStatus status = interpreter_->Invoke();

        // Calculate nbr of CPU cycles for the Invoke call
        job.cpuCycles = tflite::GetCurrentTimeTicks() - cpuCyclesBegin;
#ifdef BES_MODIFICATION
        uint32_t cpuTicks = hal_fast_sys_timer_get() - cpuTicksBegin;
#endif

        // Just compare the result for first time
        if (is_first_run == true) {
            if (status != kTfLiteOk) {
                LOG_ERR("Invoke failed for inference: job=%s", job.name.c_str());
                return true;
            }

            // Copy output data from TFLu arena to job descriptor
            if (copyOfm(job, *interpreter_)) {
                return true;
            }

#ifndef BES_MODIFICATION
            printJob(job, *interpreter_);
#endif

            // Compare the OFM with the expected reference data
            if (compareOfm(job, *interpreter_)) {
                return true;
            }

            profiler.ReportResults();

            is_first_run = false;
        }

        LOG("########## Run: %d ##########", i);
        LOG("TFLM: Operator(s) total: %u%u CPU cycles", U64_TO_2_U32(profiler.GetTotalTicks()));
        LOG("# Cortex-M55 inference runtime: %uus, %u%u CPU cycles", FAST_TICKS_TO_US(cpuTicks), U64_TO_2_U32(job.cpuCycles));
        ethosu_runtime_print();
    }

    LOG("########## Finished running job: %s ##########\n", job.name.c_str());

    LOG("[%s] arena_used_bytes: %d/%d", __func__, interpreter_->arena_used_bytes(), tensorArenaSize);

    return false;
}

bool InferenceProcess::runJob(InferenceJob &job) {
    init(job);
    process(job);
    return false;
}

bool InferenceProcess::copyIfm(InferenceJob &job, tflite::MicroInterpreter &interpreter) {
    // Create a filtered list of non empty input tensors
    vector<TfLiteTensor *> inputTensors;
    for (size_t i = 0; i < interpreter.inputs_size(); ++i) {
        TfLiteTensor *tensor = interpreter.input(i);

        if (tensor != nullptr && tensor->bytes > 0) {
            inputTensors.push_back(tensor);
        }
    }

    if (job.input.size() != inputTensors.size()) {
        LOG_ERR("Number of input buffers does not match: input=%zu, network=%zu",
                job.input.size(),
                inputTensors.size());
        return true;
    }

    // Copy input data from job to TFLu arena
    for (size_t i = 0; i < inputTensors.size(); ++i) {
        DataPtr &input       = job.input[i];
        TfLiteTensor *tensor = inputTensors[i];

        if (input.size != tensor->bytes) {
            LOG_ERR("Job input size does not match network input size: job=%s, index=%zu, input=%zu, network=%u",
                    job.name.c_str(),
                    i,
                    input.size,
                    tensor->bytes);
            return true;
        }

        copy(input.begin(), input.end(), tensor->data.uint8);
    }

    return false;
}

bool InferenceProcess::copyOfm(InferenceJob &job, tflite::MicroInterpreter &interpreter) {
    // Skip copy if output is empty
    if (job.output.empty()) {
        return false;
    }

    if (interpreter.outputs_size() != job.output.size()) {
        LOG_ERR("Output size mismatch: job=%zu, network=%u", job.output.size(), interpreter.outputs_size());
        return true;
    }

    for (unsigned i = 0; i < interpreter.outputs_size(); ++i) {
        DataPtr &output      = job.output[i];
        TfLiteTensor *tensor = interpreter.output(i);

        if (tensor == nullptr) {
            return true;
        }
        if (tensor->bytes > output.size) {
            LOG_ERR("Tensor size mismatch: tensor=%u, expected=%u", tensor->bytes, output.size);
            return true;
        }

        copy(tensor->data.uint8, tensor->data.uint8 + tensor->bytes, output.begin());
    }

    return false;
}

bool InferenceProcess::compareOfm(InferenceJob &job, tflite::MicroInterpreter &interpreter) {
    // Skip verification if expected output is empty
    if (job.expectedOutput.empty()) {
        return false;
    }

    if (job.expectedOutput.size() != interpreter.outputs_size()) {
        LOG_ERR("Expected number of output tensors mismatch: job=%s, expected=%zu, network=%zu",
                job.name.c_str(),
                job.expectedOutput.size(),
                interpreter.outputs_size());
        return true;
    }

    for (unsigned int i = 0; i < interpreter.outputs_size(); i++) {
        const DataPtr &expected    = job.expectedOutput[i];
        const TfLiteTensor *output = interpreter.output(i);

        if (output == nullptr) {
            return true;
        }
        if (expected.size != output->bytes) {
            LOG_ERR("(expected=%u, network=%u) Expected output tensor size mismatch: job=%s, index=%u",
                    expected.size,
                    output->bytes,
                    job.name.c_str(),
                    i);
            return true;
        }

#ifdef BES_MODIFICATION
        const unsigned char *exp = (unsigned char*)expected.begin();
#else
        const char *exp = expected.begin();
#endif
        for (unsigned int j = 0; j < output->bytes; ++j) {
            if (output->data.uint8[j] != exp[j]) {
                LOG_ERR("Expected output tensor data mismatch: job=%s, index=%u, offset=%u, "
                        "expected=%02x, network=%02x\n",
                        job.name.c_str(),
                        i,
                        j,
                        exp[j],
                        output->data.uint8[j]);
                return true;
            }
        }
    }

    return false;
}

void InferenceProcess::printJob(InferenceJob &job, tflite::MicroInterpreter &interpreter) {
    LOG("arena_used_bytes : %zu\n", interpreter.arena_used_bytes());

    // Print all of the output data, or the first NUM_BYTES_TO_PRINT bytes,
    // whichever comes first as well as the output shape.
    LOG("num_of_outputs: %u\n", interpreter.outputs_size());
    LOG("output_begin\n");
    LOG("[\n");

    for (unsigned int i = 0; i < interpreter.outputs_size(); i++) {
        printOutputTensor(interpreter.output(i), job.numBytesToPrint);

        if (i != interpreter.outputs_size() - 1) {
            LOG(",\n");
        }
    }

    LOG("]\n");
    LOG("output_end\n");
}

void InferenceProcess::printOutputTensor(TfLiteTensor *output, size_t bytesToPrint) {
    constexpr auto crc           = Crc();
    const uint32_t crc32         = crc.crc32(output->data.data, output->bytes);
    const size_t numBytesToPrint = min(output->bytes, bytesToPrint);
    int dims_size                = output->dims->size;

    LOG("{\n");
    LOG("\"dims\": [%d,", dims_size);

    for (int i = 0; i < output->dims->size - 1; ++i) {
        LOG("%d,", output->dims->data[i]);
    }

    LOG("%d],\n", output->dims->data[dims_size - 1]);
    LOG("\"data_address\": \"%08" PRIx32 "\",\n", (uint32_t)output->data.data);
    LOG("\"data_bytes\": %d,\n", output->bytes);

    if (numBytesToPrint) {
        LOG("\"crc32\": \"%08" PRIx32 "\",\n", crc32);
        LOG("\"data\":\"");
        printBase64(output->data.uint8, numBytesToPrint);
        LOG("\"\n");
    } else {
        LOG("\"crc32\": \"%08" PRIx32 "\"\n", crc32);
    }

    LOG("}");
}

void InferenceProcess::tfluDebugLog(const char *s) {
    LOG("%s", s);
}

} // namespace InferenceProcess
