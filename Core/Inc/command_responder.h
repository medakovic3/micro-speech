/*
 * command_responder.h
 *
 *  Created on: Oct 7, 2025
 *      Author: kiakukiaku
 */

// Provides an interface to take an action based on an audio command.

#ifndef INC_COMMAND_RESPONDER_H_
#define INC_COMMAND_RESPONDER_H_

#include "tensorflow/lite/c/common.h"

// Called every time the results of an audio recognition run are available. The
// human-readable name of any recognized command is in the `found_command`
// argument, `score` has the numerical confidence, and `is_new_command` is set
// if the previous command was different to this one.
void RespondToCommand(int32_t current_time, const char* found_command,
                      	  	  	  	  	  	  float score, bool is_new_command);

#endif /* INC_COMMAND_RESPONDER_H_ */
