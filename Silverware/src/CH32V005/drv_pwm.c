#include "project.h"
#include "drv_pwm.h"
#include "defines.h"

#ifdef USE_PWM_DRIVER

#ifndef SYS_CLOCK_FREQ_HZ
#define SYS_CLOCK_FREQ_HZ 48000000
#endif

#define PWMTOP ((SYS_CLOCK_FREQ_HZ / PWMFREQ) - 1)

#if (PWMTOP < 1000) || (PWMTOP > 65535)
#error PWMFREQ out of range for CH32V005 TIM1
#endif

#ifndef DISABLE_PWM_PINS

void pwm_init(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;
	TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;
	TIM_OCInitTypeDef TIM_OCInitStructure;

	RCC_PB2PeriphClockCmd(RCC_PB2Periph_TIM1 | RCC_PB2Periph_GPIOA | RCC_PB2Periph_GPIOC | RCC_PB2Periph_GPIOD, ENABLE);

	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_30MHz;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;

#ifdef PWM_PA1
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_1;
	GPIO_Init(GPIOA, &GPIO_InitStructure);
#endif
#ifdef PWM_PD2
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_2;
	GPIO_Init(GPIOD, &GPIO_InitStructure);
#endif
#ifdef PWM_PC3
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_3;
	GPIO_Init(GPIOC, &GPIO_InitStructure);
#endif
#ifdef PWM_PC4
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_4;
	GPIO_Init(GPIOC, &GPIO_InitStructure);
#endif

	TIM_TimeBaseStructInit(&TIM_TimeBaseStructure);
	TIM_TimeBaseStructure.TIM_Period = PWMTOP;
	TIM_TimeBaseStructure.TIM_Prescaler = 0;
	TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1;
	TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;
	TIM_TimeBaseStructure.TIM_RepetitionCounter = 0;
	TIM_TimeBaseInit(TIM1, &TIM_TimeBaseStructure);

	TIM_OCStructInit(&TIM_OCInitStructure);
	TIM_OCInitStructure.TIM_OCMode = TIM_OCMode_PWM1;
	TIM_OCInitStructure.TIM_OutputState = TIM_OutputState_Enable;
	TIM_OCInitStructure.TIM_OCPolarity = TIM_OCPolarity_High;
	TIM_OCInitStructure.TIM_Pulse = 0;

#ifdef PWM_PD2
	TIM_OC1Init(TIM1, &TIM_OCInitStructure);
	TIM_OC1PreloadConfig(TIM1, TIM_OCPreload_Enable);
#endif
#ifdef PWM_PA1
	TIM_OC2Init(TIM1, &TIM_OCInitStructure);
	TIM_OC2PreloadConfig(TIM1, TIM_OCPreload_Enable);
#endif
#ifdef PWM_PC3
	TIM_OC3Init(TIM1, &TIM_OCInitStructure);
	TIM_OC3PreloadConfig(TIM1, TIM_OCPreload_Enable);
#endif
#ifdef PWM_PC4
	TIM_OC4Init(TIM1, &TIM_OCInitStructure);
	TIM_OC4PreloadConfig(TIM1, TIM_OCPreload_Enable);
#endif

	TIM_ARRPreloadConfig(TIM1, ENABLE);
	TIM_CtrlPWMOutputs(TIM1, ENABLE);
	TIM_Cmd(TIM1, ENABLE);
}

extern int failsafe;
unsigned long motorbeeptime = 0;
int beepon = 0;
#include "drv_time.h"

#ifndef MOTOR_BEEPS_TIMEOUT
#define MOTOR_BEEPS_TIMEOUT 30e6
#endif

#define MOTOR_BEEPS_PWM_ON 0.2
#define MOTOR_BEEPS_PWM_OFF 0.0

void motorbeep(void)
{
	if (failsafe)
	{
		unsigned long time = gettime();
		if (!motorbeeptime)
			motorbeeptime = time;
		else if (time - motorbeeptime > MOTOR_BEEPS_TIMEOUT)
		{
			if (!beepon && (time % 2000000 < 125000))
			{
				for (int i = 0; i <= 3; i++)
				{
					pwm_set(i, MOTOR_BEEPS_PWM_ON);
					beepon = 1;
				}
			}
			else
			{
				for (int i = 0; i <= 3; i++)
				{
					pwm_set(i, MOTOR_BEEPS_PWM_OFF);
					beepon = 0;
				}
			}
		}
	}
	else
		motorbeeptime = 0;
}

void pwm_set(uint8_t number, float pwmf)
{
	int pwm = (int)(pwmf * PWMTOP);

	if (pwm < 0) pwm = 0;
	if (pwm > PWMTOP) pwm = PWMTOP;

	switch (number)
	{
		case 0:
#ifdef MOTOR0_PIN_PD2
			TIM1->CH1CVR = (uint16_t)pwm;
#endif
#ifdef MOTOR0_PIN_PA1
			TIM1->CH2CVR = (uint16_t)pwm;
#endif
#ifdef MOTOR0_PIN_PC3
			TIM1->CH3CVR = (uint16_t)pwm;
#endif
#ifdef MOTOR0_PIN_PC4
			TIM1->CH4CVR = (uint16_t)pwm;
#endif
			break;
		case 1:
#ifdef MOTOR1_PIN_PD2
			TIM1->CH1CVR = (uint16_t)pwm;
#endif
#ifdef MOTOR1_PIN_PA1
			TIM1->CH2CVR = (uint16_t)pwm;
#endif
#ifdef MOTOR1_PIN_PC3
			TIM1->CH3CVR = (uint16_t)pwm;
#endif
#ifdef MOTOR1_PIN_PC4
			TIM1->CH4CVR = (uint16_t)pwm;
#endif
			break;
		case 2:
#ifdef MOTOR2_PIN_PD2
			TIM1->CH1CVR = (uint16_t)pwm;
#endif
#ifdef MOTOR2_PIN_PA1
			TIM1->CH2CVR = (uint16_t)pwm;
#endif
#ifdef MOTOR2_PIN_PC3
			TIM1->CH3CVR = (uint16_t)pwm;
#endif
#ifdef MOTOR2_PIN_PC4
			TIM1->CH4CVR = (uint16_t)pwm;
#endif
			break;
		case 3:
#ifdef MOTOR3_PIN_PD2
			TIM1->CH1CVR = (uint16_t)pwm;
#endif
#ifdef MOTOR3_PIN_PA1
			TIM1->CH2CVR = (uint16_t)pwm;
#endif
#ifdef MOTOR3_PIN_PC3
			TIM1->CH3CVR = (uint16_t)pwm;
#endif
#ifdef MOTOR3_PIN_PC4
			TIM1->CH4CVR = (uint16_t)pwm;
#endif
			break;
		default:
			break;
	}
}

#else
void pwm_init(void) {}
void pwm_set(uint8_t number, float pwm) { (void)number; (void)pwm; }
#endif

#endif
