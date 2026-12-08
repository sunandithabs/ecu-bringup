/* AI assistance: Claude (Anthropic) helped draft this code. */
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "ssd1306.h"
#define FEAT_1 1
#define FEAT_2 1
#define FEAT_3 1
#define FEAT_4 1
#define FEAT_5 1
#define FEAT_6 1
#define FEAT_7 1
#define FEAT_8 1
typedef enum {ST_HELLO,ST_WELCOME} state_t;
typedef struct { uint16_t adc; char u1[16]; float f; } AppData_t;
extern TIM_HandleTypeDef htim2,htim6,htim7;
extern UART_HandleTypeDef huart1,huart2;
extern ADC_HandleTypeDef hadc1;
extern DAC_HandleTypeDef hdac1;
extern I2C_HandleTypeDef hi2c2;
extern SPI_HandleTypeDef hspi1;
extern IWDG_HandleTypeDef hiwdg;
static state_t state=ST_HELLO;
static volatile uint8_t f_tick,f_btn,f_rx2,f_in7;
static volatile uint8_t fault;
static char text[24]="Hello";
static int16_t x;
static uint8_t inverted;
static AppData_t data;
static uint16_t adc_buf[1];
static uint16_t dac_buf[4];
static uint8_t rx1[16],rx2[32];
static char line2[32];
static char tx7[8],tx8[8];
static uint8_t lvl7;
static void draw(void)
{
	ssd1306_Fill(Black);
	ssd1306_SetCursor(x,24);
	ssd1306_WriteString(text,Font_11x18,White);
	ssd1306_UpdateScreen();
}
static void app_init(void)
{
	ssd1306_Init();
	draw();
	HAL_TIM_Base_Start_IT(&htim6);
	HAL_TIM_Base_Start(&htim2);
#if FEAT_5
	HAL_ADC_Start_DMA(&hadc1,(uint32_t*)adc_buf,1);
	HAL_DAC_Start_DMA(&hdac1,DAC_CHANNEL_1,(uint32_t*)dac_buf,4,DAC_ALIGN_12B_R);
#endif
#if FEAT_4 || FEAT_8
	HAL_UARTEx_ReceiveToIdle_DMA(&huart2,rx2,sizeof rx2-1);
	__HAL_DMA_DISABLE_IT(huart2.hdmarx,DMA_IT_HT);
#endif
#if FEAT_6
	HAL_UARTEx_ReceiveToIdle_DMA(&huart1,rx1,sizeof rx1-1);
	__HAL_DMA_DISABLE_IT(huart1.hdmarx,DMA_IT_HT);
#endif
#if FEAT_8
	HAL_TIM_Base_Start_IT(&htim7);
#endif
}
static void app_loop(void)
{
	if(!fault) HAL_IWDG_Refresh(&hiwdg);
#if FEAT_2
	if(f_btn){
		f_btn=0;
		state=(state==ST_HELLO)?ST_WELCOME:ST_HELLO;
		strcpy(text,state==ST_HELLO?"Hello":"Welcome");
		x=0;
		draw();
	}
#endif
	if(f_tick){
		f_tick=0;
#if FEAT_1
		x+=8;
		if(x>128)
			x=-(int)strlen(text)*12;
		draw();
#endif
#if FEAT_3
		inverted^=1;
		ssd1306_Cmd(inverted?0xA7:0xA6);
#endif
	}
#if FEAT_4 || FEAT_8
	if(f_rx2){
		f_rx2=0;
		char *p=line2;
		p[strcspn(p,"\r\n")]=0;
		if(p[0]=='F'&&!p[1]){
			fault=1;
		}
#if FEAT_8
		else if(p[0]=='#'){
			float ms=strtof(p+1,NULL);
			if(ms<1.0f) ms=1.0f;
			if(ms>100.0f) ms=100.0f;
			data.f=ms;
			__HAL_TIM_SET_AUTORELOAD(&htim7,(uint32_t)(ms*10.0f)-1);
			__HAL_TIM_SET_COUNTER(&htim7,0);
		}
#endif
#if FEAT_4
		else if(p[0]){
			strncpy(text,p,sizeof text-1);
			text[sizeof text-1]=0;
			x=0;
			draw();
		}
#endif
	}
#endif
#if FEAT_7
	if(f_in7){
		f_in7=0;
		int n=snprintf(tx7,sizeof tx7,"%03X",data.adc);
		if(lvl7)
			HAL_I2C_Master_Transmit_IT(&hi2c2,0x7C,(uint8_t*)tx7,n);
		else
			HAL_SPI_Transmit_IT(&hspi1,(uint8_t*)tx7,n);
	}
#endif
}
void HAL_GPIO_EXTI_Callback(uint16_t pin)
{
	if(pin==GPIO_PIN_13)
		f_btn=1;
#if FEAT_7
	if(pin==GPIO_PIN_0){
		lvl7=(HAL_GPIO_ReadPin(GPIOB,GPIO_PIN_0)==GPIO_PIN_SET);
		f_in7=1;
	}
#endif
}
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef*h)
{
	if(h==&htim6)
		f_tick=1;
#if FEAT_8
	if(h==&htim7 && huart2.gState==HAL_UART_STATE_READY){
		int n=snprintf(tx8,sizeof tx8,"%03X\r\n",data.adc);
		HAL_UART_Transmit_IT(&huart2,(uint8_t*)tx8,n);
	}
#endif
}
#if FEAT_5
void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef*h)
{
	if(h==&hadc1){
		data.adc=adc_buf[0];
		uint32_t v=data.adc+1241;
		if(v>4095) v=4095;
		for(int i=0;i<4;i++) dac_buf[i]=(uint16_t)v;
	}
}
#endif
#if FEAT_4 || FEAT_6 || FEAT_8
void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef*h,uint16_t n)
{
	if(h==&huart2){
		if(n>sizeof rx2-1) n=sizeof rx2-1;
		memcpy(line2,rx2,n); line2[n]=0;
		f_rx2=1;
		HAL_UARTEx_ReceiveToIdle_DMA(&huart2,rx2,sizeof rx2-1);
		__HAL_DMA_DISABLE_IT(huart2.hdmarx,DMA_IT_HT);
	}
#if FEAT_6
	else if(h==&huart1){
		if(n>sizeof data.u1-1) n=sizeof data.u1-1;
		memcpy(data.u1,rx1,n); data.u1[n]=0;
		HAL_UARTEx_ReceiveToIdle_DMA(&huart1,rx1,sizeof rx1-1);
		__HAL_DMA_DISABLE_IT(huart1.hdmarx,DMA_IT_HT);
	}
#endif
}
#endif
