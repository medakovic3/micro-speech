/*
 * micro_features_generator.cc
 *
 *  Created on: Oct 4, 2025
 *      Author: kiakukiaku
 */

#include "micro_features_generator.h"

#include "audio_preprocessor_int8_model.h"
#include "tensorflow/lite/micro/micro_interpreter.h"
#include "tensorflow/lite/micro/micro_log.h"
#include "tensorflow/lite/micro/micro_mutable_op_resolver.h"
#include "tensorflow/lite/schema/schema_generated.h"

namespace {
const tflite::Model* model = nullptr;
tflite::MicroInterpreter* interpreter = nullptr;
TfLiteTensor* input = nullptr;

// An area of memory to use for input, output, and intermediate arrays.
constexpr int kTensorArenaSize = 20 * 1024;
alignas(16) static uint8_t tensor_arena[kTensorArenaSize];
}

TfLiteStatus InitializeMicroFeatures()
{
	model = tflite::GetModel(g_audio_preprocessor_int8_model);
	if (model->version() != TFLITE_SCHEMA_VERSION)
	{
		MicroPrintf(
				"Model provided is schema version %d not equal "
				"to supported version %d.",
				model->version(), TFLITE_SCHEMA_VERSION);
		return kTfLiteError;
	}

	static tflite::MicroMutableOpResolver<20> preprocessor_resolver;

	// Signal library operators
	preprocessor_resolver.AddWindow();
	preprocessor_resolver.AddFftAutoScale();
	preprocessor_resolver.AddRfft();
	preprocessor_resolver.AddEnergy();
	preprocessor_resolver.AddFilterBank();
	preprocessor_resolver.AddFilterBankSquareRoot();
	preprocessor_resolver.AddFilterBankSpectralSubtraction();
	preprocessor_resolver.AddPCAN();
	preprocessor_resolver.AddFilterBankLog();

	// Standard TFLite operators
	preprocessor_resolver.AddReshape();
	preprocessor_resolver.AddCast();
	preprocessor_resolver.AddStridedSlice();
	preprocessor_resolver.AddConcatenation();
	preprocessor_resolver.AddAdd();
	preprocessor_resolver.AddMul();
	preprocessor_resolver.AddDiv();
	preprocessor_resolver.AddQuantize();

	return kTfLiteOk;
}
