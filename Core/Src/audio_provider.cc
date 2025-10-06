/*
 * audio_provider.cc
 *
 *  Created on: Sep 13, 2025
 *      Author: kiakukiaku
 */

#include "audio_provider.h"
#include "stm32l4xx_hal.h"
#include "micro_model_settings.h"
#include "tensorflow/lite/micro/micro_log.h"

namespace {

constexpr int kAudioCaptureBufferSize = kAudioSampleFrequency * 0.5;  // 500ms

// Circular buffer for continuous audio capture
int16_t g_audio_capture_buffer[kAudioCaptureBufferSize];

// Output buffer for requested audio slice
int16_t g_audio_output_buffer[kMaxAudioSampleSize];

// Current write position in samples
volatile int32_t g_latest_audio_timestamp = 0;

// DMA buffer for DFSDM (ping-pong buffer)
constexpr int kDmaBufferSize = 1024;
int32_t g_dma_buffer[kDmaBufferSize];

}  // namespace

// DFSDM handle - declared externally in main.c
extern "C" DFSDM_Filter_HandleTypeDef hdfsdm1_filter0;

int16_t clamp(int32_t val, int32_t min, int32_t max)
{
	if (val < min) return min;
	else if (val > max) return max;
	return (int16_t)val;
}

// Wrap all exported functions in extern "C"
extern "C" {

void HAL_DFSDM_FilterRegConvHalfCpltCallback(DFSDM_Filter_HandleTypeDef *hdfsdm_filter)
{
	// Process first half of DMA buffer
	const int half_size = kDmaBufferSize / 2;
	const int16_t DC_OFFSET = 0;

	for (int i = 0; i < half_size; i++) {
		int capture_index = (g_latest_audio_timestamp + i) % kAudioCaptureBufferSize;
		g_audio_capture_buffer[capture_index] = clamp(g_dma_buffer[i] >> 8, -32768, 32767) + DC_OFFSET;
		//if (capture_index % 1000 == 0) MicroPrintf("%d", g_audio_capture_buffer[capture_index]);
	}

	g_latest_audio_timestamp += half_size;
}

void HAL_DFSDM_FilterRegConvCpltCallback(DFSDM_Filter_HandleTypeDef *hdfsdm_filter)
{
    // Process second half of DMA buffer
    const int half_size = kDmaBufferSize / 2;
    const int16_t DC_OFFSET = 0;

    for (int i = 0; i < half_size; i++) {
        int capture_index = (g_latest_audio_timestamp + i) % kAudioCaptureBufferSize;
        g_audio_capture_buffer[capture_index] = clamp(g_dma_buffer[half_size + i] >> 8, -32768, 32767) + DC_OFFSET;
        //if (capture_index % 1000 == 0) MicroPrintf("%d", g_audio_capture_buffer[capture_index]);
    }

    g_latest_audio_timestamp += half_size;
}

void InitAudioCapture(void)
{
    // Start continuous DMA recording
	HAL_DFSDM_FilterRegularStart_DMA(&hdfsdm1_filter0, g_dma_buffer, kDmaBufferSize);
}

} // extern "C"

TfLiteStatus GetAudioSamples(int start_ms, int duration_ms, int* audio_samples_size, int16_t** audio_samples)
{
    const int start_sample = start_ms * (kAudioSampleFrequency / 1000);
    const int duration_samples = duration_ms * (kAudioSampleFrequency / 1000);

    if (duration_samples > kMaxAudioSampleSize) {
        return kTfLiteError;  // Requested too much data
    }

    // Copy from circular buffer to output buffer
    for (int i = 0; i < duration_samples; i++) {
        int capture_index = (start_sample + i) % kAudioCaptureBufferSize;
        g_audio_output_buffer[i] = g_audio_capture_buffer[capture_index];
    }

    *audio_samples_size = duration_samples;
    *audio_samples = g_audio_output_buffer;
	return kTfLiteOk;
}

int32_t LatestAudioTimestamp(void)
{
    // Convert sample count to milliseconds
    return g_latest_audio_timestamp / (kAudioSampleFrequency / 1000);
}
