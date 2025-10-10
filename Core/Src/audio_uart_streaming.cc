/*
 * audio_uart_streaming.cc
 *
 *  Created on: Oct 10, 2025
 *      Author: kiakukiaku
 */

#include "audio_uart_streaming.h"

#include "audio_provider.h"
#include "stm32l4xx_hal.h"
#include "micro_model_settings.h"

namespace {

// UART streaming state
constexpr int kStreamChunkSamples = 480; // Samples per transmission
constexpr int kStreamChunkMs = (kStreamChunkSamples * 1000) / kAudioSampleFrequency;

int16_t g_uart_buffer_a[kStreamChunkSamples];
int16_t g_uart_buffer_b[kStreamChunkSamples];
volatile bool g_using_buffer_a = true;
volatile bool g_uart_tx_busy = false;

int32_t g_last_sent_timestamp_ms = 0;
bool g_streaming_active = false;

} // namespace

extern "C" UART_HandleTypeDef huart2; // Adjust to your UART handle

extern "C" {

void HAL_UART_TxCpltCallback(UART_HandleTypeDef *huart) {
    if (huart == &huart2) {
        g_using_buffer_a = !g_using_buffer_a;
        g_uart_tx_busy = false;
    }
}

void StartAudioStreaming(void) {
	InitAudioCapture();

	huart2.Init.BaudRate = 921600;
	if (HAL_UART_Init(&huart2) != HAL_OK)
	{
		return;
	}

    g_last_sent_timestamp_ms = LatestAudioTimestamp();
    g_streaming_active = true;
    g_uart_tx_busy = false;
}

void StopAudioStreaming(void) {
    g_streaming_active = false;
}

void ProcessAudioStreaming(void) {
    if (!g_streaming_active || g_uart_tx_busy) {
        return;
    }

    int32_t current_timestamp_ms = LatestAudioTimestamp();
    int32_t available_ms = current_timestamp_ms - g_last_sent_timestamp_ms;

    // Check if we have enough data to send
    if (available_ms < kStreamChunkMs) {
        return; // Not enough new data yet
    }

    // Select ping-pong buffer
    int16_t* tx_buffer = g_using_buffer_a ? g_uart_buffer_a : g_uart_buffer_b;

    // Get audio samples using the existing function
    int audio_samples_size;
    int16_t* audio_samples;
    TfLiteStatus status = GetAudioSamples(
        g_last_sent_timestamp_ms,
        kStreamChunkMs,
        &audio_samples_size,
        &audio_samples
    );

    if (status != kTfLiteOk || audio_samples_size != kStreamChunkSamples) {
        return; // Error getting samples
    }

    // Copy to UART buffer
    for (int i = 0; i < audio_samples_size; i++) {
        tx_buffer[i] = audio_samples[i];
    }

    // Update timestamp before transmission
    g_last_sent_timestamp_ms += kStreamChunkMs;

    // Start DMA transmission
    g_uart_tx_busy = true;
    HAL_UART_Transmit_DMA(&huart2, (uint8_t*)tx_buffer, audio_samples_size * sizeof(int16_t));
}

} // extern "C"


