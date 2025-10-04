/*
 * micro_features_generator.h
 *
 *  Created on: Oct 4, 2025
 *      Author: kiakukiaku
 */

#ifndef INC_MICRO_FEATURES_GENERATOR_H_
#define INC_MICRO_FEATURES_GENERATOR_H_

#include "tensorflow/lite/c/common.h"

// Sets up any resources needed for the feature generation pipeline.
TfLiteStatus InitializeMicroFeatures();

// Converts audio sample data into a more compact form that's appropriate for
// feeding into a neural network.
TfLiteStatus GenerateMicroFeatures(const int16_t* input, int input_size,
                                   int output_size, uint8_t* output,
                                   size_t* num_samples_read);

#endif /* INC_MICRO_FEATURES_GENERATOR_H_ */
