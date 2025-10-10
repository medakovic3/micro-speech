/*
 * audio_uart_streaming.h
 *
 *  Created on: Oct 10, 2025
 *      Author: kiakukiaku
 */

#ifndef INC_AUDIO_UART_STREAMING_H_
#define INC_AUDIO_UART_STREAMING_H_

#ifdef __cplusplus
extern "C" {
#endif

void StartAudioStreaming(void);
void StopAudioStreaming(void);
void ProcessAudioStreaming(void);

#ifdef __cplusplus
}
#endif

#endif /* INC_AUDIO_UART_STREAMING_H_ */
