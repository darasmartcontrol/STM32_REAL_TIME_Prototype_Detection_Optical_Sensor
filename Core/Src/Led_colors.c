/*
 * Led_colors.c
 *
 *  Created on: July 7, 2025
 *      Author: CentraL
 */

#include "Led_colors.h"
#include <stdbool.h>
#include "ws2812.h"

ledColors ledColor[NUM_ledStates] = { 0 };

void setup_param(ledColors *ledColor, int Red, int Green, int Blue) {
	ledColor->red = Red;
	ledColor->green = Green;
	ledColor->blue = Blue;
}

//void fadeNeopixels(void) {
//	int n = 0;
//	for (int i = 0; i < 512; i++) {
//		uint8_t brightness;
//		if (i >= 256) {
//			brightness = i - n - 1;
//			n += 2;
//		} else {
//			brightness = i;
//		}
//
//		// Scale RGB values based on brightness (0-255)
//		uint8_t red = (200 * brightness) / 255;    // Scale red
//		uint8_t green = (200 * brightness) / 255; // Scale green
//		uint8_t blue = 0;   // Scale blue
//
//		// Set brightness for strip1 (LEDs 0 and 1)
//		for (uint8_t strip_id = 0; strip_id < num_led; strip_id++) {
//			led_set_RGB(strip_id, red, green, blue);  // LED 0
//			fillBuffer(strip_id);
//			led_render(strip_id); // Update Neopixels
//		}
//		// Add delay to control fade speed (e.g., 5 ms per step)
//		HAL_Delay(5); // Adjust as needed
//	}
//}
