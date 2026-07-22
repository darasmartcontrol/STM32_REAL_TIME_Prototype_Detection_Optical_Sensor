/*
 * Led_states.c
 *
 *  Created on: July 7, 2025
 *      Author: CentraL
 */

#include <Sensor_states.h>
#include "main.h"
#include "led_states.h"
ledStates ledState[NUM_SENSOR] = { 0 };

void Define_ledState(ledStates *ledState, int CH) {
	ledState->StatePre = ledState->State;
	if (updateThresh)
		ledState->State = 6;
	else if (update_detect_int)
		ledState->State = 7;
	else if (calibration)
		ledState->State = 4;
	else if (calibrationEnd)
		ledState->State = 5;
	else if (outCircuit == 1)
		ledState->State = 3;
	else if (sensor[CH].flaw == 1)
		ledState->State = 1;
	else if (sensor[CH].detect==1)
		ledState->State = 2;
	else
		ledState->State = 0;


} //0:off, 1:flaw,  2: detect, 3: outcircuit,
//4:calibration, 5:calibrationEnd,  6: updateThresh

