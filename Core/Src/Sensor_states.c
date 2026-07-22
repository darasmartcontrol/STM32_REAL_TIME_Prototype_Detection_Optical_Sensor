/*
 * sensor_states.c
 *
 *  Created on: July 7, 2025
 *      Author: CentraL
 */

#include <stdbool.h>
#include <Sensor_states.h>
#include "stm32g4xx.h"
#include <stdbool.h>  //For bool
const int res = 12; // Global constant
//bool stblReadOnce = 1;
sensorStates sensor[NUM_SENSOR] = { 0 }; // Definition

//decide dirt and compute threshold after calibration
//600ms
//void sensor_state(sensorStates *sensor) {
//	sensor->dirt = 0;
//
//	if (calibrationEnd && sensor->updateThreshOnce) {
//		if (sensor->threshold < 5)
//			sensor->dirt = 1;
//		if (sensor->threshold / 3 >= 5 && sensor->threshold / 3 <= 100)
//			sensor->thresh = sensor->threshold / 3;
//		else if (sensor->threshold / 3 > 100)
//			sensor->thresh = 100;
//		sensor->threshold = 0;
//		sensor->updateThreshOnce = 0;
//	}
//
//}
//every 80us
void update_var(sensorStates *sensor) {
	sensor->n++;
	if (sensor->n > 0)
		sensor->diff += abs(sensor->read_sens - sensor->stblRead) / sensor->n;
	sensor->sumDiff = sensor->diff;
}
//compute threshold while calibration and reset welford parameters every 640us
void reset_var(sensorStates *sensor, uint8_t numSen) {
	__disable_irq();
	if (calibration) {
		sensor->stblRead = sensor->read_sens;
		if (numSen == 1) {
			calibration = 0;
			calibrationEnd = 1;
		}
	}
	if (sensor->sumDiff > sensor->thresh)
		sensor->detect = 1;
	else
		sensor->detect = 0;
	sensor->diff = 0;
	sensor->n = 0;
	__enable_irq();
}
