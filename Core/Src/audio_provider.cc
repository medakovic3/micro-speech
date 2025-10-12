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

// High-pass filter state (DC removal)
struct HPFilterState {
  int32_t Z;
  int32_t oldOut;
  int32_t oldIn;
};

HPFilterState g_hp_filter = {0, 0, 0};

// Volume setting (default 64 = unity gain, max 127)
constexpr int32_t kVolume = 64;

}  // namespace

// DFSDM handle - declared externally in main.c
extern "C" DFSDM_Filter_HandleTypeDef hdfsdm1_filter0;

enum WhichHalf
{
	FirstHalf,
	SecondHalf
};

// Saturation function - clamp to 16-bit signed range
inline int16_t saturate(int32_t val) {
  if (val > 32767) return 32767;
  if (val < -32768) return -32768;
  return (int16_t)val;
}

void CaptureAudio(WhichHalf half) {
  // Calculate which half of the DMA buffer to process
  const int half_size = kDmaBufferSize / 2;
  int start_index = half == FirstHalf ? 0 : half_size;

  // Process each sample in this half of the buffer
  for (int i = 0; i < half_size; i++) {
    int capture_index = (g_latest_audio_timestamp + i) % kAudioCaptureBufferSize;

    // Step 1: Get raw sample from DMA buffer and scale to 16-bit range
    //         Also apply volume control
    // Formula: (raw_sample / 256) * volume / 128
    //   - Division by 256 (>>8): scales 24-bit DFSDM output to ~16-bit range
    //   - Multiply by volume: gain control (64 = unity, 128 = 2x gain)
    //   - Division by 128 (>>7): normalizes volume range
    g_hp_filter.Z = ((g_dma_buffer[start_index + i] / 256) * kVolume) / 128;

    // Step 2: Apply first-order IIR high-pass filter for DC removal
    // Transfer function: H(z) = (1 - z^-1) / (1 - 0.984*z^-1)
    // Difference equation: y[n] = 0.984 * (y[n-1] + x[n] - x[n-1])
    // Where:
    //   - 0xFC/256 = 252/256 ≈ 0.984 (filter coefficient, pole location)
    //   - oldOut = y[n-1] (previous output)
    //   - Z = x[n] (current input)
    //   - oldIn = x[n-1] (previous input)
    // This removes DC bias and frequencies below ~5-10 Hz
    g_hp_filter.oldOut = (0xFC * (g_hp_filter.oldOut + g_hp_filter.Z - g_hp_filter.oldIn)) / 256;

    // Step 3: Update filter state for next sample
    g_hp_filter.oldIn = g_hp_filter.Z;

    // Step 4: Saturate to valid 16-bit signed range and store
    // This prevents overflow artifacts from the filter
    g_audio_capture_buffer[capture_index] = saturate(g_hp_filter.oldOut);
  }

  g_latest_audio_timestamp += half_size;
}

// Wrap all exported functions in extern "C"
extern "C" {

void HAL_DFSDM_FilterRegConvHalfCpltCallback(DFSDM_Filter_HandleTypeDef *hdfsdm_filter)
{
	CaptureAudio(FirstHalf);
}

void HAL_DFSDM_FilterRegConvCpltCallback(DFSDM_Filter_HandleTypeDef *hdfsdm_filter)
{
    CaptureAudio(SecondHalf);
}

void InitAudioCapture(void)
{
	// Initialize filter state
	g_hp_filter.Z = 0;
	g_hp_filter.oldOut = 0;
	g_hp_filter.oldIn = 0;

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
