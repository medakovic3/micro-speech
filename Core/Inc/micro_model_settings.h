/*
 * micro_model_settings.h
 *
 *  Created on: Sep 13, 2025
 *      Author: kiakukiaku
 */

#ifndef INC_MICRO_MODEL_SETTINGS_H_
#define INC_MICRO_MODEL_SETTINGS_H_

// The size of the input time series data we pass to the FFT to produce the
// frequency information. This has to be a power of two, and since we're dealing
// with 30ms of 16KHz inputs, which means 480 samples, this is the next value.
constexpr int kMaxAudioSampleSize = 512;
constexpr int kAudioSampleFrequency = 16000;

// All of these values are derived from the values used during model training,
// if the model changes,these constants must be updated
constexpr int kFeatureSliceSize = 40;
constexpr int kFeatureSliceCount = 49;
constexpr int kFeatureElementCount = (kFeatureSliceSize * kFeatureSliceCount);
constexpr int kFeatureSliceStrideMs = 20;
constexpr int kFeatureSliceDurationMs = 30;

constexpr int kCategoryCount = 4;
constexpr int kSilenceIndex = 0;
constexpr int kUnknownIndex = 1;
extern const char* kCategoryLabels[kCategoryCount];

#endif /* INC_MICRO_MODEL_SETTINGS_H_ */
