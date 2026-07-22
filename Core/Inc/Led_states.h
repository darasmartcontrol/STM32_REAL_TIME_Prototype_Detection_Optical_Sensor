
/*
 * led_states.h
 *
 *  Created on: Aug 17, 2025
 *      Author: CentraL
 */

#ifndef INC_LED_STATES_H_
#define INC_LED_STATES_H_

#include "main.h"
#include <stdbool.h>  //For bool
#include <Sensor_states.h>

typedef struct  {
	volatile uint8_t State;// 0: led off, 1:flaw, 2:detect, 3:outCircuit,
	//4: calibration,5:calibrationEnd, 6:updateThresh
	volatile uint8_t StatePre;
} ledStates;

extern ledStates ledState[]; // Declaration
void Define_ledState(ledStates *ledState,  int CH);
extern volatile bool calibration;
extern volatile bool calibrationEnd;
extern volatile bool outCircuit;
extern volatile bool updateThresh;
extern volatile bool update_detect_int;
#endif /* INC_LED_STATES_H_ */
