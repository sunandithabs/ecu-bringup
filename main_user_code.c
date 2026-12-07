/* STM32L496ZG firmware test. Paste into the USER CODE blocks of main.c.
 * TIM6 1s tick, I2C1 = OLED, EXTI button on PC13. */
#include <string.h>
#include "ssd1306.h"

#define FEAT_1 1  /* scroll */
#define FEAT_2 1  /* button state machine */
#define FEAT_3 1  /* invert every 1s */

typedef enum { ST_HELLO, ST_WELCOME } state_t;

extern TIM_HandleTypeDef htim6;

static state_t state = ST_HELLO;
static volatile uint8_t f_tick, f_btn;
static char text[24] = "Hello";
static int16_t x;
static uint8_t inverted;

static void draw(void)
{
	ssd1306_Fill(Black);
	ssd1306_SetCursor(x, 24);
	ssd1306_WriteString(text, Font_11x18, White);
	ssd1306_UpdateScreen();
}

static void app_init(void)
{
	ssd1306_Init();
	draw();
	HAL_TIM_Base_Start_IT(&htim6);
}

static void app_loop(void)
{
#if FEAT_2
	if (f_btn) {
		f_btn = 0;
		state = (state == ST_HELLO) ? ST_WELCOME : ST_HELLO;
		strcpy(text, state == ST_HELLO ? "Hello" : "Welcome");
		x = 0;
		draw();
	}
#endif
	if (f_tick) {
		f_tick = 0;
#if FEAT_1
		x += 8;
		if (x > 128)
			x = -(int)strlen(text) * 12;
		draw();
#endif
#if FEAT_3
		inverted ^= 1;
		ssd1306_Cmd(inverted ? 0xA7 : 0xA6);
#endif
	}
}

void HAL_GPIO_EXTI_Callback(uint16_t pin)
{
	if (pin == GPIO_PIN_13)
		f_btn = 1;
}

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *h)
{
	if (h == &htim6)
		f_tick = 1;
}
