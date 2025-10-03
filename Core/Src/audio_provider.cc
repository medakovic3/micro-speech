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
int32_t g_dma_buffer[kDmaBufferSize];

}  // namespace

void HAL_DFSDM_FilterRegConvHalfCpltCallback(DFSDM_Filter_HandleTypeDef *hdfsdm_filter)
{
	// Process first half of DMA buffer
	const int half_size = kDmaBufferSize / 2;

	for (int i = 0; i < half_size; i++) {
		int capture_index = (g_latest_audio_timestamp + i) % kAudioCaptureBufferSize;
		g_audio_capture_buffer[capture_index] = (int16_t)(g_dma_buffer[i]);
	}

	g_latest_audio_timestamp += half_size;
}

void HAL_DFSDM_FilterRegConvCpltCallback(DFSDM_Filter_HandleTypeDef *hdfsdm_filter)
{
    // Process second half of DMA buffer
    const int half_size = kDmaBufferSize / 2;

    for (int i = 0; i < half_size; i++) {
        int capture_index = (g_latest_audio_timestamp + i) % kAudioCaptureBufferSize;
        g_audio_capture_buffer[capture_index] = (int16_t)(g_dma_buffer[half_size + i]);
    }

    g_latest_audio_timestamp += half_size;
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
