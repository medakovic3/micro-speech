/*
 * audio_provider.cc
 *
 *  Created on: Sep 13, 2025
 *      Author: kiakukiaku
 */

#include "audio_provider.h"
#include "stm32l4xx_hal.h"
#include "micro_model_settings.h"

namespace {

constexpr int kAudioCaptureBufferSize = kAudioSampleFrequency * 0.5;  // 500ms

// Circular buffer for continuous audio capture
int16_t g_audio_capture_buffer[kAudioCaptureBufferSize];

// Output buffer for requested audio slice
int16_t g_audio_output_buffer[kMaxAudioSampleSize];

// Current write position in samples
volatile int32_t g_latest_audio_timestamp = 0;

// DFSDM handle
extern DFSDM_Filter_HandleTypeDef hdfsdm1_filter0;

// DMA buffer for DFSDM (ping-pong buffer)
constexpr int kDmaBufferSize = 1024;
int16_t g_dma_buffer[kDmaBufferSize];

}  // namespace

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
