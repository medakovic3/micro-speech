/*
 * audio_provider.h
 *
 *  Created on: Sep 13, 2025
 *      Author: kiakukiaku
 */

#ifndef INC_AUDIO_PROVIDER_H_
#define INC_AUDIO_PROVIDER_H_

#include "tensorflow/lite/c/common.h"

TfLiteStatus GetAudioSamples(int start_ms, int duration_ms, int* audio_samples_size, int16_t** audio_samples);
int32_t LatestAudioTimestamp(void);

#ifdef __cplusplus
extern "C" {
#endif

void InitAudioCapture(void);

#ifdef __cplusplus
}
#endif

#endif /* INC_AUDIO_PROVIDER_H_ */
