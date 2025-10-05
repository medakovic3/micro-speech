/*
 * feature_provider_test.cc
 *
 *  Created on: Oct 5, 2025
 *      Author: kiakukiaku
 */

#include "feature_provider.h"
#include "micro_model_settings.h"
#include "audio_provider.h"
#include "tensorflow/lite/micro/micro_log.h"

namespace
{
bool is_first_time = true;
FeatureProvider* feature_provider = nullptr;
uint8_t feature_data[kFeatureElementCount];
int32_t previous_time = 0;
} // namespace

void feature_provider_init(void)
{
	static FeatureProvider static_feature_provider(kFeatureElementCount, feature_data);
	feature_provider = &static_feature_provider;
	previous_time = 0;
}

extern "C"
{

void feature_provider_test(void)
{
	if (is_first_time)
	{
		feature_provider_init();
		is_first_time = false;
	}

	// Fetch the spectrogram for the current time.
	const int32_t current_time = LatestAudioTimestamp();

	int how_many_new_slices = 0;
	MicroPrintf("START PopulateFeatureData");
	TfLiteStatus feature_status = feature_provider->PopulateFeatureData(
	  previous_time, current_time, &how_many_new_slices);
	MicroPrintf("END PopulateFeatureData");
	if (feature_status != kTfLiteOk)
	{
		MicroPrintf("Feature generation failed");
		return;
	}
	previous_time = current_time;
	static int32_t last_print_time = 0;

//	if (current_time - last_print_time > 1000)
//	{
//		MicroPrintf("\nSpectrogram at %dms (last at %dms)", current_time, last_print_time);
//		last_print_time = current_time;
//
//		char row_buffer[512];
//
//		for (int i = 0; i < kFeatureSliceCount; ++i)
//		{
//			int offset = 0;
//			offset += MicroSnprintf(row_buffer + offset, sizeof(row_buffer) - offset, "[%2d] ", i);
//
//			for (int j = 0; j < kFeatureSliceSize; ++j)
//			{
//		        int index = i * kFeatureSliceSize + j;
//		        offset += MicroSnprintf(row_buffer + offset, sizeof(row_buffer) - offset,
//		                               	   	   	   	   	   	   	   	   "%4d", feature_data[index]);
//
//			}
//			MicroPrintf("%s", row_buffer);
//		}
//	}
//	else {
//		MicroPrintf("Waiting for 1000ms to pass");
//	}
}

} // extern "C"

