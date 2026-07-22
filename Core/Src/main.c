/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * @file           : main.c
 * @brief          : Main program body
 ******************************************************************************
 * @attention
 *
 * Copyright (c) 2026 STMicroelectronics.
 * All rights reserved.
 *
 * This software is licensed under terms that can be found in the LICENSE file
 * in the root directory of this software component.
 * If no LICENSE file comes with this software, it is provided AS-IS.
 *
 ******************************************************************************
 */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "adc.h"
#include "dma.h"
#include "usart.h"
#include "tim.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

#include <stdbool.h>  //For bool
#include "Sensor_states.h"
#include "Led_states.h"
#include "ir_decoder.h"
#include "ws2812.h"
#include "Led_colors.h"
#include <stdio.h> // For sprintf
#include <stdint.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
uint16_t t0, dt, max_dt;
volatile uint16_t count;
volatile uint16_t cnt;

volatile uint16_t diff[2];
volatile uint16_t sumDiff[2];
volatile uint8_t irStep;
volatile uint8_t maco_state;
volatile uint16_t adc2_data[2];
volatile uint8_t command = 100; // Global variable
volatile bool newIRDataFlag = 0;
volatile bool FlagLEDState = 0;  // Flag to trigger 600 ms task
volatile bool flagFadeLed = 0;    // Flag to trigger 5 ms task
volatile bool FlagBlinkLed = 0;
volatile uint16_t countBlinkLed;
volatile uint32_t countLEDState;
volatile bool outCircuit = 0;  // once is set to 1, the sensor output is low
volatile uint8_t state; // 0: led off, 1: flaw, 2: detect, 3:outcircuit
//4:calibration, 5:calibrationEnd,  6: updateThresh

volatile uint8_t brightness = 0;
volatile bool increasing = 1;
volatile uint8_t tim2_int = 5; //tim2 interval which is 5 ms
volatile uint8_t tim1_int = 15; //us
volatile int16_t detect_int = 210; //(default in us) :: 120 :: 30
volatile uint16_t maco_done_int = 1000; //default is 400ms but can be 700ms or 1s
// remote controls detect_int between 3 values 30, 120 and 210
//detect_int=210 <--> maco_done_int= 1s
//detect_int=120 <--> maco_done_int= 700ms
//detect_int=30 <--> maco_done_int= 400ms

volatile uint8_t blinkInt = 200; //5ms is fade timer (tim2) we need 200ms blinking

uint16_t LEDStateInt = 600; // check state interval (msec)
bool Blink = 1;
volatile bool longHoldLow = 0;
volatile bool longHoldHigh = 0;
volatile bool checkHoldFlag = 0;
volatile uint16_t holdCounter = 0;     // counts timer ticks (10us each)
uint32_t currentTime, lastTime;
bool wait;
volatile bool ledFlip = 0;
volatile uint8_t count5ms;

volatile bool calibration;
volatile bool calibrationEnd;
volatile bool updateThresh;
volatile bool update_detect_int;

volatile uint16_t userThresh = 20;
volatile uint8_t ind = 0;
bool once = 1;
bool all_off = 1;
char uartBuffer[200]; // Buffer for UART messages
volatile uint16_t countADC, countNodetect, countFlaw;
bool flag_adc;
bool start;
volatile uint8_t d0, d1;
bool check_maco_state;
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

void neoRegOn() {
	if (HAL_GPIO_ReadPin(NEO_REG_GPIO_Port, NEO_REG_Pin) == GPIO_PIN_RESET) //if on
		HAL_GPIO_WritePin(NEO_REG_GPIO_Port, NEO_REG_Pin, GPIO_PIN_SET); // make off
}
void neoRegOff() {
	if (HAL_GPIO_ReadPin(NEO_REG_GPIO_Port, NEO_REG_Pin) == GPIO_PIN_SET) //if off
		HAL_GPIO_WritePin(NEO_REG_GPIO_Port, NEO_REG_Pin, GPIO_PIN_RESET); // make on
}

void LEDRegOff() {
	if (HAL_GPIO_ReadPin(REG_LED_GPIO_Port, REG_LED_Pin) == GPIO_PIN_RESET) //if on
		HAL_GPIO_WritePin(REG_LED_GPIO_Port, REG_LED_Pin, GPIO_PIN_SET); // make off
	ledFlip = 1;
}
void LEDRegOn() {
	if (HAL_GPIO_ReadPin(REG_LED_GPIO_Port, REG_LED_Pin) == GPIO_PIN_SET) //if off
		HAL_GPIO_WritePin(REG_LED_GPIO_Port, REG_LED_Pin, GPIO_PIN_RESET); // make on
	ledFlip = 1;
}

//read adcs 15us triggered by tim1
void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *hadc) {

	dt = TIM16->CNT - t0;
	t0 = TIM16->CNT;
	if (start) {
		cnt++;
		for (int i = 0; i < NUM_SENSOR; i++) {
			sensor[i].read_sens = adc2_data[i];
			update_var(&sensor[i]);
		}
		if (cnt > detect_int / tim1_int) { //  210us/15us :: 120/15 :: 30/15
			cnt = 0;
			for (int i = 0; i < NUM_SENSOR; i++)
				reset_var(&sensor[i], i);
			d0 = sensor[0].detect;
			d1 = sensor[1].detect;
			if (!outCircuit)
				flag_adc = 1;
		}
	}
}
//state machin 210us, 120us, 30us
void adc_switch_machin(void) {

//	t0 = TIM16->CNT;
	flag_adc = 0;
	if (check_maco_state) {
		if (d0 == 0 && d1 == 0)
			maco_state = 0;
		else if (d0 == 1 && d1 == 0)
			maco_state = 1;
		else if (d0 == 1 && d1 == 1)
			maco_state = 2;
		else
			maco_state = 3;
		check_maco_state = 0;
	}
	switch (maco_state) {
	case 0:
		if (d0 == 1 && d1 == 0) {
			maco_state = 1;
			GPIOA->BSRR = GPIO_PIN_9;
		} else if (d0 == 1 && d1 == 1)
			maco_state = 4;
		break;
	case 1:
		countFlaw++;
		if (d0 == 1 && d1 == 1) {
			maco_state = 2;
			GPIOA->BSRR = GPIO_PIN_10;
			countFlaw = 0;
		} else if (countFlaw > maco_done_int * 1000 / (detect_int)) { //maco_done_int 400ms, 700ms, 1s
			maco_state = 4;
			countFlaw = 0;
		}
		break;
	case 2:
		countFlaw++;
		if (d0 == 0 && d1 == 0) {
			maco_state = 3;
			GPIOA->BSRR = (uint32_t) GPIO_PIN_9 << 16;
			GPIOA->BSRR = (uint32_t) GPIO_PIN_10 << 16;
			countFlaw = 0;
		} else if (countFlaw > 8000 * 1000 / (detect_int)) { //8s
			maco_state = 4;
			countFlaw = 0;
		}
		break;
	case 3: //Automatic calibration
		if (d0 != 0 || d1 != 0)
			countNodetect = 0;
		else
			countNodetect++;

		countADC++;
		if (countADC > 1000 * 1000 / (detect_int)) { //1s
			maco_state = 4;
			countADC = 0;
			countNodetect = 0;
		} else if (countNodetect > 200 * 1000 / (detect_int)) { //200ms
			maco_state = 0;
			for (int i = 0; i < NUM_SENSOR; i++)
				sensor[i].stblRead = sensor[i].read_sens;
			calibrationEnd = 1;
			countADC = 0;
			countNodetect = 0;
		}
		break;
	case 4: //flaw
		for (int i = 0; i < NUM_SENSOR; i++)
			sensor[i].flaw = 1;
		if (d0 == 0 && d1 == 0) {
			GPIOA->BSRR = (uint32_t) GPIO_PIN_9 << 16;
			GPIOA->BSRR = (uint32_t) GPIO_PIN_10 << 16;
			for (int i = 0; i < NUM_SENSOR; i++)
				sensor[i].flaw = 0;
			maco_state = 3;
		}
		break;
	}
//	dt = TIM16->CNT - t0;
//	max_dt = max_dt > dt ? max_dt : dt;

}
//tim2 , neopixels 5ms,check state 600ms
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim) {
	if (htim->Instance == TIM2) {
		countLEDState++;
		countBlinkLed++;
		flagFadeLed = 1;
		if (countLEDState > LEDStateInt / tim2_int) { // counts to create 600ms
			countLEDState = 0;
			FlagLEDState = 1;
		}
		if (countBlinkLed > blinkInt / tim2_int) {  //create 200ms for blink
			FlagBlinkLed = 1;
			countBlinkLed = 0;
		}

		if (checkHoldFlag) {
			holdCounter += 5;   // count milliseconds

			//IR: Key released condition → no repeat pulses for too long
			if (holdCounter > 150) {   // 150 ms = no repeat received
				longHoldLow = 0;
				longHoldHigh = 0;
				checkHoldFlag = 0;
				holdCounter = 0;
			}
		}
	}
}

//decision function 600ms
void LEDState(void) {
	for (uint8_t i = 0; i < NUM_SENSOR; i++)
		Define_ledState(&ledState[i], i);

}

//200ms timer
void BlinkLed(void) {
	Blink = !Blink;
	FlagBlinkLed = 0;
}

//5ms timer
void FadeLed(void) {
//---------------
//decide neopixels behaviour
	if (ledFlip) {
		if (count5ms >= 10) {
			ledFlip = 0;
			count5ms = 0;
		} else
			count5ms++;
	}

	all_off = 1;
	for (int i = 0; i < NUM_SENSOR; i++)
		all_off = all_off && (ledState[i].State == 0);

	flush();
	if (all_off) {
		for (uint8_t i = 0; i < NUM_SENSOR; i++)
			neoRegOff();
	} else {

		neoRegOn();

		if (increasing) {
			brightness += 2;
			if (brightness >= 250)
				increasing = 0; // start decreasing

		} else {
			brightness -= 2;
			if (brightness == 0)
				increasing = 1; // start increasing
		}
		//0:off, 1:flaw, 2: detect, 3: outcircuit,
		//4:calibration, 5:calibrationEnd,  6: updateThresh
		for (uint8_t i = 0; i < NUM_SENSOR; i++) {
			state = ledState[i].State;
			if (state == 0 || state == 2 || state == 3 || state == 4
					|| state == 6 || state == 7) {
				if (state == 6) {
					ind = 255
							- (255 - 10) * (sensor[i].thresh - 10) / (100 - 10);
					led_set_RGB(i, ind * ledColor[state].red / 255,
							ind * ledColor[state].green / 255,
							ind * ledColor[state].blue / 255);
				} else if (state == 7) {
					ind = 10
							+ (255 - 10) * (maco_done_int - 400) / (1000 - 400);
					led_set_RGB(i, ind * ledColor[state].red / 255,
							ind * ledColor[state].green / 255,
							ind * ledColor[state].blue / 255);
				} else if (state == 2 && !Blink)
					led_set_RGB(i, 0, 0, 0);
				else
					led_set_RGB(i, ledColor[state].red, ledColor[state].green,
							ledColor[state].blue);

			} else if ((state == 1 || state == 5)) {
				if (state == 5) {
					count++;
					if (once == 1) {
						brightness = 0;
						increasing = 1;
						once = 0;
						count = 0;
					} else if (count > 500) {
						ledState[i].State = 0;
						calibrationEnd = 0;
						once = 1;
					}

				}
				led_set_RGB(i, brightness * ledColor[state].red / 255,
						brightness * ledColor[state].green / 255,
						brightness * ledColor[state].blue / 255);

			}
		}
	}
	fillBufferAll();
	led_render();

	flagFadeLed = 0;
}

static uint32_t Find_Next_Free_Address(void) {
	uint32_t addr = FLASH_USER_START_ADDR;
	uint32_t end = FLASH_USER_START_ADDR + FLASH_PAGE_SIZE;

	while (addr + 16 <= end) {
		uint64_t marker = *(volatile uint64_t*) (addr + 8);
		if (marker != FLASH_MARKER)
			return addr;

		addr += 16;
	}
	return 0; // page full
}

void Flash_Save_Values(uint16_t val1, uint16_t val2) {
	uint32_t addr = Find_Next_Free_Address();

	if (addr == 0) {
		// page full → erase
		FLASH_EraseInitTypeDef eraseInit;
		uint32_t pageError;

		HAL_FLASH_Unlock();

		eraseInit.TypeErase = FLASH_TYPEERASE_PAGES;
		eraseInit.Page = (FLASH_USER_START_ADDR - FLASH_BASE) / FLASH_PAGE_SIZE;
		eraseInit.NbPages = 1;

		HAL_FLASHEx_Erase(&eraseInit, &pageError);

		addr = FLASH_USER_START_ADDR;
	} else {
		HAL_FLASH_Unlock();
	}

// pack data (upper 32 bits MUST be 1)
	uint64_t data = 0xFFFFFFFF00000000ULL | ((uint64_t) val2 << 16) | val1;

// write data
	HAL_FLASH_Program(FLASH_TYPEPROGRAM_DOUBLEWORD, addr, data);

// write marker
	HAL_FLASH_Program(FLASH_TYPEPROGRAM_DOUBLEWORD, addr + 8, FLASH_MARKER);

	HAL_FLASH_Lock();
}

void Flash_Read_Values(uint16_t *val1, uint16_t *val2) {
	uint32_t addr = FLASH_USER_START_ADDR;
	uint32_t end = FLASH_USER_START_ADDR + FLASH_PAGE_SIZE;

	uint64_t last_data = 0xFFFFFFFFFFFFFFFFULL;
	uint8_t found = 0;

	while (addr + 16 <= end) {
		uint64_t marker = *(volatile uint64_t*) (addr + 8);
		if (marker != FLASH_MARKER)
			break;

		last_data = *(volatile uint64_t*) addr;
		found = 1;
		addr += 16;
	}

	if (!found) {
		// flash empty → defaults
		*val1 = 10;
		*val2 = 210;
		return;
	}

	*val1 = (uint16_t) (last_data & 0xFFFF);
	*val2 = (uint16_t) ((last_data >> 16) & 0xFFFF);
}

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/**
 * @brief  The application entry point.
 * @retval int
 */
int main(void) {

	/* USER CODE BEGIN 1 */

	/* USER CODE END 1 */

	/* MCU Configuration--------------------------------------------------------*/

	/* Reset of all peripherals, Initializes the Flash interface and the Systick. */
	HAL_Init();

	/* USER CODE BEGIN Init */

	/* USER CODE END Init */

	/* Configure the system clock */
	SystemClock_Config();

	/* USER CODE BEGIN SysInit */

	/* USER CODE END SysInit */

	/* Initialize all configured peripherals */
	MX_GPIO_Init();
	MX_DMA_Init();
	MX_ADC2_Init();
	MX_TIM4_Init();
	MX_TIM8_Init();
	MX_LPUART1_UART_Init();
	MX_TIM1_Init();
	MX_TIM2_Init();
	MX_TIM16_Init();
	/* USER CODE BEGIN 2 */
	HAL_TIM_Base_Start_IT(&htim2);

	IR_Init();
// Calibrate ADCs
	HAL_ADCEx_Calibration_Start(&hadc2, ADC_SINGLE_ENDED);
//
//	Start ADCs in independent mode
	HAL_ADC_Start_DMA(&hadc2, (uint32_t*) adc2_data, 2);
	HAL_TIM_Base_Start(&htim1);
	HAL_TIM_Base_Start(&htim16);

	setup_param(&ledColor[0], 0, 0, 0); //led off
	setup_param(&ledColor[1], 250, 0, 0); //flaw
	setup_param(&ledColor[2], 0, 230, 80); //detect
	setup_param(&ledColor[3], 0, 250, 0); //outcircuit
	setup_param(&ledColor[4], 200, 200, 0); //calibration
	setup_param(&ledColor[5], 200, 200, 0); //calibrationEnd
	setup_param(&ledColor[6], 235, 68, 7); //updateThresh
	setup_param(&ledColor[7], 160, 50, 160); //updateMacoPushOver

	HAL_Delay(3000);
	LEDRegOn();
	neoRegOn();
//Start Alarm
	rainbow(10);

	neoRegOff();

	flush();
//---------------------------
	start = 1;
	HAL_Delay(1000);
	for (int i = 0; i < NUM_SENSOR; i++) {
		sensor[i].stblRead = sensor[i].read_sens;
		sensor[i].diff = 0;
		sensor[i].sumDiff = 0;
		sensor[i].thresh = 10;
	}
	Flash_Read_Values(&sensor[0].thresh, &detect_int);
	sensor[1].thresh = sensor[0].thresh;

	if (detect_int == 30)
		maco_done_int = 400;
	else if (detect_int == 120)
		maco_done_int = 700;
	else if (detect_int == 210)
		maco_done_int = 1000;

	/* USER CODE END 2 */

	/* Infinite loop */
	/* USER CODE BEGIN WHILE */
	while (1) {
		/* USER CODE END WHILE */

		/* USER CODE BEGIN 3 */

//		sprintf(uartBuffer, "%d  \r\n", sensor[1].read_sens);
//		sprintf(uartBuffer, "%.2f  %.2f\r\n", sensor[0].variance,
//				sensor[1].variance);
//		sprintf(uartBuffer, "%ld %ld \r\n", adc2_data[0], adc2_data[1]);
//		HAL_UART_Transmit(&hlpuart1, (uint8_t*) uartBuffer, strlen(uartBuffer),
//				100);
//			HAL_GPIO_WritePin(OUT1_GPIO_Port, OUT1_Pin, GPIO_PIN_SET);
//		else
//			HAL_GPIO_WritePin(OUT1_GPIO_Port, OUT1_Pin, GPIO_PIN_RESET);
//		if (sensor[1].detect == 1)
//			HAL_GPIO_WritePin(OUT2_GPIO_Port, OUT1_Pin, GPIO_PIN_SET);
//		else
//			HAL_GPIO_WritePin(OUT2_GPIO_Port, OUT1_Pin, GPIO_PIN_RESET);
		if (flag_adc)
			adc_switch_machin();

		if (FlagLEDState)
			LEDState(); // Execute 600 ms task

		if (flagFadeLed)  //5ms
			FadeLed();

		if (FlagBlinkLed)  //200ms
			BlinkLed();

		currentTime = HAL_GetTick();
		if ((longHoldLow || longHoldHigh) && wait == 0) {
			lastTime = currentTime;
			wait = 1;
		}
		if ((longHoldLow || longHoldHigh) && wait == 1) {
			if (currentTime - lastTime > 20) { //when we hold low or high, the change speed is 20ms
				wait = 0;
			}
		}

//		   	IR Manage
		if (newIRDataFlag == 1) {
			IR_Reset(); // Clear detection flag
			newIRDataFlag = 0;

			// we have 2 kinds of remote
			//	0--> 72(Left_up)  64-->120(Right_up)  160-->64(Up)  16-->32(Left)  176-->16(Down)  80-->96(Right)
			if (command == 120 && !calibration && !updateThresh
					&& !update_detect_int && !calibrationEnd) {
				outCircuit = !outCircuit;
				if (outCircuit) {
					HAL_GPIO_WritePin(OUT1_GPIO_Port, OUT1_Pin, GPIO_PIN_RESET);
					HAL_GPIO_WritePin(OUT2_GPIO_Port, OUT2_Pin, GPIO_PIN_RESET);
				} else {
					check_maco_state = 1;
					cnt = 0;
				}
				command = 100; // Prevent re-triggering
			} else if (command == 72 && !outCircuit && !updateThresh
					&& !update_detect_int && !calibrationEnd) {
				calibration = !calibration;
				if (!calibration)
					calibrationEnd = 1;
				command = 100;
			} else if (command == 16 && !outCircuit && !calibration
					&& !update_detect_int && !calibrationEnd) {
				updateThresh = !updateThresh;
				if (!updateThresh)
					Flash_Save_Values(sensor[0].thresh, maco_done_int);
				command = 100;
			} else if (updateThresh && (command == 96 )) {
				for (int i = 0; i < NUM_SENSOR; i++) {
					sensor[i].thresh -= 10;
					if (sensor[i].thresh < 10)
						sensor[i].thresh = 100;
				}
				command = 100;
			} else if (updateThresh && (command == 32 )) {
				for (int i = 0; i < NUM_SENSOR; i++) {
					sensor[i].thresh += 10;
					if (sensor[i].thresh > 100)
						sensor[i].thresh = 10;
				}
				command = 100;
			} else if (command == 64 && !outCircuit && !calibration
					&& !updateThresh && !calibrationEnd) { // update maco_done_int
				update_detect_int = !update_detect_int;
				if (!update_detect_int)
					Flash_Save_Values(sensor[0].thresh, detect_int);
				command = 100;
			} else if (update_detect_int
					&& (command == 96 )) {
				detect_int += 90;
				if (detect_int > 210)
					detect_int = 30;
				maco_done_int += 300;
				if (maco_done_int > 1000)
					maco_done_int = 400;
				command = 100;
			} else if (update_detect_int
					&& (command == 32 )) {
				detect_int -= 90;
				if (detect_int < 30)
					detect_int = 210;
				maco_done_int -= 300;
				if (maco_done_int < 400)
					maco_done_int = 1000;
				command = 100;
			}
		}

	}
	/* USER CODE END 3 */
}

/**
 * @brief System Clock Configuration
 * @retval None
 */
void SystemClock_Config(void) {
	RCC_OscInitTypeDef RCC_OscInitStruct = { 0 };
	RCC_ClkInitTypeDef RCC_ClkInitStruct = { 0 };

	/** Configure the main internal regulator output voltage
	 */
	HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1_BOOST);

	/** Initializes the RCC Oscillators according to the specified parameters
	 * in the RCC_OscInitTypeDef structure.
	 */
	RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
	RCC_OscInitStruct.HSIState = RCC_HSI_ON;
	RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
	RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
	RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
	RCC_OscInitStruct.PLL.PLLM = RCC_PLLM_DIV4;
	RCC_OscInitStruct.PLL.PLLN = 85;
	RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
	RCC_OscInitStruct.PLL.PLLQ = RCC_PLLQ_DIV2;
	RCC_OscInitStruct.PLL.PLLR = RCC_PLLR_DIV2;
	if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK) {
		Error_Handler();
	}

	/** Initializes the CPU, AHB and APB buses clocks
	 */
	RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK
			| RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
	RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
	RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
	RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
	RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

	if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_4) != HAL_OK) {
		Error_Handler();
	}
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
 * @brief  This function is executed in case of error occurrence.
 * @retval None
 */
void Error_Handler(void) {
	/* USER CODE BEGIN Error_Handler_Debug */
	/* User can add his own implementation to report the HAL error return state */
	__disable_irq();
	while (1) {
	}
	/* USER CODE END Error_Handler_Debug */
}

#ifdef  USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
