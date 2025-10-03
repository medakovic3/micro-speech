/*
 * audio_provider.cc
 *
 *  Created on: Sep 13, 2025
 *      Author: kiakukiaku
 */

#include "audio_provider.h"
#include "stm32l4xx_hal.h"

void HAL_DFSDM_FilterRegConvHalfCpltCallback(DFSDM_Filter_HandleTypeDef *hdfsdm_filter)
{
	// TODO
    // First half of buffer ready
    // Convert raw DFSDM 32-bit samples to int16_t PCM here
}

void HAL_DFSDM_FilterRegConvCpltCallback(DFSDM_Filter_HandleTypeDef *hdfsdm_filter)
{
	// TODO
    // Second half of buffer ready
    // Same as above
}

TfLiteStatus GetAudioSamples(int start_ms, int duration_ms, int* audio_samples_size, int16_t** audio_samples)
{
	// TODO
	return kTfLiteOk;
}

int32_t LatestAudioTimestamp()
{
	// TODO
	return 0;
}
