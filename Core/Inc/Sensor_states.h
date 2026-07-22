/*
 * yarn_states.h
 *
 *  Created on: July 7, 2025
 *      Author: CentraL
 */
#ifndef INC_SENSOR_STATES_H_
#define INC_SENSOR_STATES_H_

#define NUM_SENSOR 2
#include <stdint.h>
#include <stdbool.h>
extern volatile bool outCircuit;
extern volatile bool calibrationEnd;
extern volatile bool calibration;

typedef struct {
	volatile bool detect;
	volatile bool flaw;
	volatile uint16_t read_sens, stblRead,diff, sumDiff, n;
	volatile uint16_t  thresh;
    volatile uint16_t threshold;
//    float variance;
}sensorStates;

extern sensorStates sensor[NUM_SENSOR]; // Declaration
extern volatile bool calib;
// Function prototypes


void sensor_state(sensorStates *sensor);
void reset_var(sensorStates *sensor,uint8_t numSen);
void update_var(sensorStates *sensor);
#endif /* INC_SENSOR_STATES_H_ */
