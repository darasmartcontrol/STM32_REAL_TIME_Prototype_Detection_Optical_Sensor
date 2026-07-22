#ifndef IR_V1_H
#define IR_V1_H

#include "main.h"
#include <stdint.h>

#include <stdbool.h>  //For bool
#define BUFFER_SIZE 50 // Adjust based on expected max pulses

// Public function prototypes
void IR_Init(void);
uint32_t IR_GetIRData(void); // New function to get decoded data
uint8_t IR_GetCommand(void); // New function to get command byte
#define MAX_PULSES 34 // For 34 data bits

extern volatile bool newIRDataFlag;

extern volatile bool longHoldLow;       // final flag for command 16
extern volatile bool longHoldHigh;      // final flag for command 80
extern volatile bool checkHoldFlag;
extern volatile uint16_t holdCounter;     // counts timer ticks (10us each)

#endif /* IR_V1_H */
