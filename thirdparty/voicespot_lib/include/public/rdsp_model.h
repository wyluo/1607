#ifndef RDSP_MODEL_H
#define RDSP_MODEL_H

// External API header for RDSP Model

#ifdef __cplusplus
extern "C" {
#endif

#ifdef K32
#include "rdsp_k32_types.h"
#else
#include <stdint.h>
#endif

#ifdef K32
#include "rdsp_model_internal.h"
#include "rdsp_vt_model.h"
#include "rdsp_vt_utils.h"
#include "rdsp_model.h"
#endif
    
#include "rdsp_model_defines.h"
    
typedef struct rdsp_model_ver_struct {
    int32_t major;
    int32_t minor;
    int32_t patch;
    uint32_t build;
}rdsp_model_version;

// Forward declaration of rdsp_model_control
typedef struct rdsp_model_control_struct rdsp_model_control;

// Get version of the model library
extern int32_t rdspModel_GetLibVersion(rdsp_model_control* model_control, rdsp_model_version* model_version);

// Get version of the model library used to create model specified by model_handle + model string
extern int32_t rdspModel_GetModelInfo(rdsp_model_control* model_control, int32_t model_handle, rdsp_model_version* model_version, char** model_string, char*** class_string, int32_t *num_inputs, int32_t *num_outputs);

// Set internal parameter
extern int32_t rdspModel_SetParameter(rdsp_model_control* model_control, int32_t model_handle, int32_t parameter_id, uint8_t* parameter_value);

// Create model control
extern int32_t rdspModel_CreateControl(rdsp_model_control** model_control, int32_t data_type);

// Release model control and all model instances
extern int32_t rdspModel_ReleaseControl(rdsp_model_control* model_control);

// Create model instance and return model handle
extern int32_t rdspModel_CreateInstance(rdsp_model_control* model_control, int32_t* model_handle);

// Create model slave instance and return model handle
extern int32_t rdspModel_CreateSlaveInstance(rdsp_model_control* model_control, int32_t* model_handle, int32_t model_handle_master);

// Release model instance
extern int32_t rdspModel_ReleaseInstance(rdsp_model_control* model_control, int32_t model_handle);

// Open a model instance
extern int32_t rdspModel_OpenInstance(rdsp_model_control* model_control, int32_t model_handle, uint32_t model_blob_size, uint8_t* model_blob, int32_t additional_framebuffer_duration);

// Close a model instance
extern int32_t rdspModel_CloseInstance(rdsp_model_control* model_control, int32_t model_handle);

// Process a frame of audio data in "frame_data" using a model instance. Returns the number of scores written into "scores"
extern int32_t rdspModel_Process(rdsp_model_control* model_control, int32_t model_handle, int32_t processing_level, uint8_t** frame_data, int32_t input_format, int32_t* num_scores, int32_t* scores);

// Process a block of data stored in the internal frame buffer using a voicespot instance. Returns the number of scores "num_scores" available in "scores"
extern int32_t rdspModel_ProcessBuffered(rdsp_model_control* model_control, int32_t model_handle, int32_t processing_level, int32_t* num_scores, int32_t* scores);

// Estimate start of trigger and return offset in frames from latest processed input frame
// score_index:         Class index of the trigger for which the timing estimate should be performed
// score_threshold:     Threshold to apply for timing estimation
// timing_accuracy:     Temporal resolution of the timing estimate, in frames
// start_offset:        Offset back in time for the location of the start of the trigger, in frames
extern int32_t rdspModel_EstimateStart(rdsp_model_control* model_control, int32_t model_handle, int32_t score_index, int32_t score_threshold, int32_t timing_accuracy, int32_t* start_offset);

// Reset processing of a model instance
extern int32_t rdspModel_ResetProcessing(rdsp_model_control* model_control, int32_t model_handle);

// Get pointer to memory location
extern int32_t rdspModel_GetPointer(rdsp_model_control* model_control, int32_t model_handle, int32_t pointer_id, uint8_t** pointer);

#ifdef __cplusplus
}
#endif
#endif // RDSP_MODEL_H
