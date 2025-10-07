/*
 * main_functions.h
 *
 *  Created on: Oct 7, 2025
 *      Author: kiakukiaku
 */

#ifndef INC_MAIN_FUNCTIONS_H_
#define INC_MAIN_FUNCTIONS_H_

#ifdef __cplusplus
extern "C" {
#endif

// Initializes all data needed
void setup();

// Runs one iteration of data gathering and inference. This should be called
// repeatedly from the application code.
void loop();

#ifdef __cplusplus
}
#endif

#endif /* INC_MAIN_FUNCTIONS_H_ */
