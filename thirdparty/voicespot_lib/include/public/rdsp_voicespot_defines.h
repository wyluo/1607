#ifndef RDSP_VOICESPOT_DEFINES_H
#define RDSP_VOICESPOT_DEFINES_H

// Public defines for RDSP VoiceSpot
#include "public/rdsp_model_defines.h"

// Define error codes
#define RDSP_VOICESPOT_OK							RDSP_MODEL_OK							// No errors detected
#define RDSP_VOICESPOT_MALLOC_FAIL					RDSP_MODEL_MALLOC_FAIL					// Memory allocation failed
#define RDSP_VOICESPOT_INVALID_POINTER		 		RDSP_MODEL_INVALID_POINTER				// An invalid pointer detected
#define RDSP_VOICESPOT_UNSUPPORTED_DATA_TYPE 		RDSP_MODEL_UNSUPPORTED_DATA_TYPE		// Unsupported data type requested
#define RDSP_VOICESPOT_INVALID_HANDLE        		RDSP_MODEL_INVALID_HANDLE				// An invalid handle detected
#define RDSP_VOICESPOT_NO_FREE_HANDLE       		RDSP_MODEL_NO_FREE_HANDLE				// There are no free handles available
#define RDSP_VOICESPOT_OPEN_FAILED			 		RDSP_MODEL_OPEN_FAILED					// Opening of the model failed
#define RDSP_VOICESPOT_NOT_OPEN				 		RDSP_MODEL_NOT_OPEN						// The model instance is not open
#define RDSP_VOICESPOT_NO_TRIGGER_FOUND		 		RDSP_MODEL_NO_TRIGGER_FOUND				// No valid trigger found for timing estimation
#define RDSP_VOICESPOT_UNABLE_TO_CLOSE_MASTER 		RDSP_MODEL_UNABLE_TO_CLOSE_MASTER		// Master can not be closed before all slaves have been closed
#define RDSP_VOICESPOT_UNABLE_TO_OPEN_AS_SLAVE 		RDSP_MODEL_UNABLE_TO_OPEN_AS_SLAVE		// Slave model is not compatible with master
#define RDSP_VOICESPOT_BLOB_NOT_VECTOR_ALIGNED 		RDSP_MODEL_BLOB_NOT_VECTOR_ALIGNED		// The model blob is not aligned to the vector boundaries, typically 16 bytes
#define RDSP_VOICESPOT_LICENSE_EXPIRED              RDSP_MODEL_LICENSE_EXPIRED              // The SW license has experienced, please renew
#define RDSP_VOICESPOT_INVALID_ID                   RDSP_MODEL_INVALID_ID       	 		// An invalid ID was used
#define RDSP_VOICESPOT_PARAMETER_NOT_AVAILABLE      RDSP_MODEL_PARAMETER_NOT_AVAILABLE  	// The parameter is not available in the current state

// Define parameter IDs
#define RDSP_VOICESPOT_PARAMETER_CLASS_OFFSET       RDSP_MODEL_PARAMETER_CLASS_OFFSET       // Parameter code for class offset
#define RDSP_VOICESPOT_PARAMETER_ADAPT_THRES        0x100 + 0                               // Parameter code for adaptive threshold functionality
#define RDSP_VOICESPOT_PARAMETER_ADAPT_SENS         0x100 + 1                               // Parameter code for adaptive sensitivity functionality

#endif // RDSP_VOICESPOT_DEFINES_H
