/*
 * Led_colors.h
 *
 *  Created on: July 7, 2025
 *      Author: CentraL
 */

#ifndef INC_LED_COLORS_H_
#define INC_LED_COLORS_H_

#include <stdbool.h>
#define NUM_ledStates 8 // 0: led off, 1:flaw, 2:detect, 3:outCircuit,
//4: calibration, 5: calibrationEnd,6: updateThresh, 7:MacoPushOver

typedef struct  {
	int red, green, blue;
} ledColors;

extern ledColors ledColor[NUM_ledStates]; // Declaration
// Function prototypes
void setup_param( ledColors *ledColor, int Red, int Green, int Blue); //   red, green, blue
void fadeNeopixels(void);
#endif  /* INC_LED_COLORS_H_ */
