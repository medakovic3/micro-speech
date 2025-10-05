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
TfLiteTensor* model_input = nullptr;

// An area of memory to use for input, output, and intermediate arrays.
constexpr int kTensorArenaSize = 10 * 1024;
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

	static tflite::MicroMutableOpResolver<20> micro_op_resolver;

	// Signal library operators
	micro_op_resolver.AddWindow();
	micro_op_resolver.AddFftAutoScale();
	micro_op_resolver.AddRfft();
	micro_op_resolver.AddEnergy();
	micro_op_resolver.AddFilterBank();
	micro_op_resolver.AddFilterBankSquareRoot();
	micro_op_resolver.AddFilterBankSpectralSubtraction();
	micro_op_resolver.AddPCAN();
	micro_op_resolver.AddFilterBankLog();

	// Standard TFLite operators
	micro_op_resolver.AddReshape();
	micro_op_resolver.AddCast();
	micro_op_resolver.AddStridedSlice();
	micro_op_resolver.AddConcatenation();
	micro_op_resolver.AddAdd();
	micro_op_resolver.AddMul();
	micro_op_resolver.AddDiv();
	micro_op_resolver.AddQuantize();
	micro_op_resolver.AddMinimum();
	micro_op_resolver.AddMaximum();
	micro_op_resolver.AddCast();

	// Build an interpreter to run the model with.
	static tflite::MicroInterpreter static_interpreter(
	      model, micro_op_resolver, tensor_arena, kTensorArenaSize);
	interpreter = &static_interpreter;

	// Allocate memory from the tensor_arena for the model's tensors.
	TfLiteStatus allocate_status = interpreter->AllocateTensors();
	if (allocate_status != kTfLiteOk)
	{
		MicroPrintf("AllocateTensors() failed for audio preprocessor");
		return kTfLiteError;
	}

	// Get information about the memory area to use for the model's input.
	model_input = interpreter->input(0);

	if (model_input->type != kTfLiteInt16)
	{
		MicroPrintf("Bad input tensor parameters in audio preprocessor model");
		return kTfLiteError;
	}

	return kTfLiteOk;
}

TfLiteStatus GenerateMicroFeatures(const int16_t* input, int input_size,
                                   int output_size, uint8_t* output)
{
	for (int i = 0; i < input_size; ++i)
	{
		model_input->data.i16[i] = input[i];
	}

	interpreter->Invoke();

	TfLiteTensor* model_output = interpreter->output(0);

	if (model_output->type != kTfLiteInt8)
	{
		MicroPrintf("Bad output tensor parameters in audio preprocessor model");
		return kTfLiteError;
	}

	for (int i = 0; i < output_size; ++i)
	{
		output[i] = model_output->data.int8[i];
	}

	return kTfLiteOk;
}
