/*
 * feature_provider.cc
 *
 *  Created on: Oct 4, 2025
 *      Author: kiakukiaku
 */

#include "feature_provider.h"

#include "tensorflow/lite/micro/micro_log.h"
#include "micro_model_settings.h"
#include "micro_features_generator.h"
#include "audio_provider.h"
#include "stm32l4xx_hal.h"

FeatureProvider::FeatureProvider(int feature_size, uint8_t* feature_data)
    : feature_size_(feature_size),
      feature_data_(feature_data),
      is_first_run_(true)
{
  // Initialize the feature data to default values.
  for (int n = 0; n < feature_size_; ++n)
  {
    feature_data_[n] = 0;
  }
}

FeatureProvider::~FeatureProvider() {}

TfLiteStatus FeatureProvider::PopulateFeatureData(int32_t last_time_in_ms,
								int32_t time_in_ms, int* how_many_new_slices)
{
  if (feature_size_ != kFeatureElementCount)
  {
    MicroPrintf("Requested feature_data_ size %d doesn't match %d",
                           	   	   feature_size_, kFeatureElementCount);
    return kTfLiteError;
  }

  // Quantize the time into steps as long as each window stride, so we can
  // figure out which audio data we need to fetch.
  const int last_step = (last_time_in_ms / kFeatureSliceStrideMs);
  const int current_step = (time_in_ms / kFeatureSliceStrideMs);

  int slices_needed = current_step - last_step;
  // If this is the first call, make sure we don't use any cached information.
  if (is_first_run_)
  {
	is_first_run_ = false;
    TfLiteStatus init_status = InitializeMicroFeatures();

    if (init_status != kTfLiteOk)
    {
      return init_status;
    }

    slices_needed = kFeatureSliceCount;
  }

  if (slices_needed > kFeatureSliceCount)
  {
    slices_needed = kFeatureSliceCount;
  }

  *how_many_new_slices = slices_needed;

  const int slices_to_keep = kFeatureSliceCount - slices_needed;
  const int slices_to_drop = kFeatureSliceCount - slices_to_keep;
  // If we can avoid recalculating some slices, just move the existing data
  // up in the spectrogram, to perform something like this:
  // last time = 80ms          current time = 120ms
  // +-----------+             +-----------+
  // | data@20ms |         --> | data@60ms |
  // +-----------+       --    +-----------+
  // | data@40ms |     --  --> | data@80ms |
  // +-----------+   --  --    +-----------+
  // | data@60ms | --  --      |  <empty>  |
  // +-----------+   --        +-----------+
  // | data@80ms | --          |  <empty>  |
  // +-----------+             +-----------+
  if (slices_to_keep > 0)
  {
    for (int dest_slice = 0; dest_slice < slices_to_keep; ++dest_slice)
    {
      uint8_t* dest_slice_data = feature_data_ + (dest_slice * kFeatureSliceSize);
      const int src_slice = dest_slice + slices_to_drop;
      const uint8_t* src_slice_data = feature_data_ + (src_slice * kFeatureSliceSize);

      for (int i = 0; i < kFeatureSliceSize; ++i)
      {
        dest_slice_data[i] = src_slice_data[i];
      }
    }
  }
  // Any slices that need to be filled in with feature data have their
  // appropriate audio data pulled, and features calculated for that slice.
  int start = HAL_GetTick();
  MicroPrintf("Start: %d", start);
  if (slices_needed > 0)
  {
    for (int new_slice = slices_to_keep; new_slice < kFeatureSliceCount; ++new_slice)
    {
      const int new_step = (current_step - kFeatureSliceCount + 1) + new_slice;
      const int32_t slice_start_ms = (new_step * kFeatureSliceStrideMs);
      int16_t* audio_samples = nullptr;
      int audio_samples_size = 0;

      // TODO: Fix bug that leads to non-zero slice_start_ms
      GetAudioSamples((slice_start_ms > 0 ? slice_start_ms : 0),
                      kFeatureSliceDurationMs, &audio_samples_size,
                      &audio_samples);

      if (audio_samples_size < kMaxAudioSampleSize)
      {
        MicroPrintf("Audio data size %d too small, want %d",
                               audio_samples_size, kMaxAudioSampleSize);
        return kTfLiteError;
      }

      uint8_t* new_slice_data = feature_data_ + (new_slice * kFeatureSliceSize);
      TfLiteStatus generate_status = GenerateMicroFeatures(audio_samples, audio_samples_size,
    		  	  	  	  	  	  	  	  	  	  	  	  	  kFeatureSliceSize, new_slice_data);

      if (generate_status != kTfLiteOk)
      {
        return generate_status;
      }
    }
  }
  int end = HAL_GetTick();
  MicroPrintf("Start: %d", end);
  return kTfLiteOk;
}
