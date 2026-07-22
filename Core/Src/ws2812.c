// Peripheral usage

#include "main.h"
#include "ws2812.h"
// Debug variables - Minimal set
volatile uint32_t dbg_MOE = 0;        // Main Output Enable
volatile uint32_t dbg_CC1E = 0;       // CH1 Output Enable
volatile uint32_t dbg_CC1NE = 0;      // CH1N Output Enable
volatile uint32_t dbg_AOE = 0;        // Auto Output Enable
volatile uint32_t dbg_TimerRun = 0;   // Timer Running
volatile uint32_t dbg_DMA_EN = 0;     // DMA Enabled
volatile uint32_t dbg_DMA_Remain = 0; // DMA remaining transfers
volatile uint32_t dbg_CCR1 = 0;       // Compare value
volatile uint32_t dbg_CNT = 0;        // Counter value
volatile uint32_t dbg_TransferCount = 0; // DMA transfer counter
extern TIM_HandleTypeDef htim8;
extern DMA_HandleTypeDef hdma_tim8_ch1;

//
#define PWM_HI (2)
#define PWM_LO (1)

// LED color buffer
uint8_t rgb_arr[3 * NUM_SENSOR];

// Define the buffers timers
uint16_t wr_buf[WR_BUF_LEN];

static inline uint8_t scale8(uint8_t x, uint8_t scale) {
	return ((uint16_t) x * scale) >> 8;
}

// Set a single color (RGB) to index
void led_set_RGB(uint8_t index, uint8_t r, uint8_t g, uint8_t b) {
	rgb_arr[3 * index] = scale8(g, 0xB0);	// g;
	rgb_arr[3 * index + 1] = r;
	rgb_arr[3 * index + 2] = scale8(b, 0xF0); // b;
}
void flush() {
	for (int i = 0; i < 3 * NUM_SENSOR; i++)
		rgb_arr[i] = 0;
	for (int i = 0; i < WR_BUF_LEN; i++)
		wr_buf[i] = 0;
}
// Set all colors to RGB
void led_set_all_RGB(uint8_t r, uint8_t g, uint8_t b) {
	for (uint_fast8_t i = 0; i < NUM_SENSOR; ++i)
		led_set_RGB(i, r, g, b);
}
void fillBuffer(uint8_t index) {
	uint8_t g = rgb_arr[index * 3];
	uint8_t r = rgb_arr[index * 3 + 1];
	uint8_t b = rgb_arr[index * 3 + 2];

	// Green (bits 0-23: 8 bits G, 8 R, 8 B)

	for (uint8_t i = 0; i < 8; i++) {
		wr_buf[index * 24 + i] = ((g << i) & 0x80) ? PWM_HI : PWM_LO;
	}
	// Red
	for (uint8_t i = 0; i < 8; i++) {
		wr_buf[index * 24 + 8 + i] = ((r << i) & 0x80) ? PWM_HI : PWM_LO;
	}
	// Blue
	for (uint8_t i = 0; i < 8; i++) {
		wr_buf[index * 24 + 16 + i] = ((b << i) & 0x80) ? PWM_HI : PWM_LO;
	}
}

void fillBufferAll() {

	for (uint8_t index = 0; index < NUM_SENSOR; index ++) {
		uint8_t g = rgb_arr[index * 3];
		uint8_t r = rgb_arr[index * 3 + 1];
		uint8_t b = rgb_arr[index * 3 + 2];

		// Green (bits 0-23: 8 bits G, 8 R, 8 B)

		for (uint8_t i = 0; i < 8; i++) {
			wr_buf[index * 24 + i] = ((g << i) & 0x80) ? PWM_HI : PWM_LO;
		}
		// Red
		for (uint8_t i = 0; i < 8; i++) {
			wr_buf[index * 24 + 8 + i] = ((r << i) & 0x80) ? PWM_HI : PWM_LO;
		}
		// Blue
		for (uint8_t i = 0; i < 8; i++) {
			wr_buf[index * 24 + 16 + i] = ((b << i) & 0x80) ? PWM_HI : PWM_LO;
		}
	}

}

void update_dbg(void) {
    dbg_MOE = (TIM8->BDTR & TIM_BDTR_MOE) ? 1 : 0;
    dbg_CC1E = (TIM8->CCER & TIM_CCER_CC1E) ? 1 : 0;
    dbg_CC1NE = (TIM8->CCER & TIM_CCER_CC1NE) ? 1 : 0;
    dbg_AOE = (TIM8->BDTR & TIM_BDTR_AOE) ? 1 : 0;
    dbg_TimerRun = (TIM8->CR1 & TIM_CR1_CEN) ? 1 : 0;
    dbg_DMA_EN = (DMA1_Channel2->CCR & DMA_CCR_EN) ? 1 : 0;
    dbg_DMA_Remain = DMA1_Channel2->CNDTR;
    dbg_CCR1 = TIM8->CCR1;
    dbg_CNT = TIM8->CNT;
}
void led_render() {

	if (hdma_tim8_ch1.State != HAL_DMA_STATE_READY)
		return;

    __HAL_TIM_MOE_ENABLE(&htim8);
//    HAL_TIMEx_PWMN_Start(&htim8, TIM_CHANNEL_1);
    TIM8->BDTR |= TIM_BDTR_MOE;
    HAL_TIMEx_PWMN_Start_DMA(&htim8, TIM_CHANNEL_1, (uint32_t*) wr_buf,
	WR_BUF_LEN);
	 update_dbg();
}

void HAL_TIM_PWM_PulseFinishedCallback(TIM_HandleTypeDef *htim) {
	HAL_TIMEx_PWMN_Stop_DMA(&htim8, TIM_CHANNEL_1);
}

// Function to create the rainbow effect
void rainbow(uint8_t wait) {
	uint16_t j;
	uint8_t r;
	uint8_t g;
	uint8_t b;
	uint8_t WheelPos;

	for (j = 0; j < 256; j++) { // Cycle through all colors
		// Remove 'i' from the phase shift
		WheelPos = j & 255;
		if (WheelPos < 85) {
			r = WheelPos * 3;
			g = 255 - WheelPos * 3;
			b = 0;
		} else if (WheelPos < 170) {
			WheelPos -= 85;
			r = 255 - WheelPos * 3;
			g = 0;
			b = WheelPos * 3;
		} else {
			WheelPos -= 170;
			r = 0;
			g = WheelPos * 3;
			b = 255 - WheelPos * 3;
		}
		for (uint16_t i = 0; i < NUM_SENSOR; i++) {
			// Update LEDs
			led_set_RGB(i, r, g, b);
		}
		fillBufferAll();
		led_render();
		HAL_Delay(wait);
	}
}

