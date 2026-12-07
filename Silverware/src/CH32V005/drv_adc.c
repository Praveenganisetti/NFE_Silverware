#include "project.h"
#include "drv_adc.h"
#include "util.h"
#include "defines.h"

#ifndef DISABLE_LVC

static uint16_t adcval;
float vref_cal;

void adc_init(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;
	ADC_InitTypeDef ADC_InitStructure;

	RCC_PB2PeriphClockCmd(RCC_PB2Periph_GPIOA | RCC_PB2Periph_ADC1, ENABLE);
	RCC_ADCCLKConfig(RCC_PCLK2_Div6);

	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AIN;
	GPIO_InitStructure.GPIO_Pin = BATTERYPIN;
	GPIO_Init(BATTERYPORT, &GPIO_InitStructure);

	ADC_DeInit(ADC1);
	ADC_InitStructure.ADC_Mode = ADC_Mode_Independent;
	ADC_InitStructure.ADC_ScanConvMode = DISABLE;
	ADC_InitStructure.ADC_ContinuousConvMode = DISABLE;
	ADC_InitStructure.ADC_ExternalTrigConv = ADC_ExternalTrigConv_None;
	ADC_InitStructure.ADC_DataAlign = ADC_DataAlign_Right;
	ADC_InitStructure.ADC_NbrOfChannel = 1;
	ADC_Init(ADC1, &ADC_InitStructure);

	// Battery monitoring is a slow single-shot read. The CH32 "ADC clock mode"
	// (ADCCLK = PCLK2 via RCC_ADC_CLK_MODE) and the over-1M sample mode are for
	// high-speed sampling and are not used here. Keep the prescaled ADCCLK
	// (PCLK2/6 = 8MHz) and the longest sample time for the high-Z divider.
	ADC_Sample_ModeConfig(ADC1, ADC_Sample_NoOver_1M_Mode);

	ADC_Cmd(ADC1, ENABLE);
	ADC_BufferCmd(ADC1, DISABLE);

	vref_cal = 1.0f;
}

// CH32V005 ADC is 12-bit
#ifndef ADC_RESOLUTION
#define ADC_RESOLUTION 4096
#endif

#ifndef ADC_SCALEFACTOR
#define ADC_SCALEFACTOR ((float)ADC_REF_VOLTAGE/ADC_RESOLUTION)*((float)VOLTAGE_DIVIDER_R1 + (float)VOLTAGE_DIVIDER_R2)*(1/(float)VOLTAGE_DIVIDER_R2)
#endif

float adc_read(int channel)
{
	switch (channel)
	{
		case 0:
			ADC_RegularChannelConfig(ADC1, BATTERY_ADC_CHANNEL, 1, ADC_SampleTime_CyclesMode7);
			ADC_SoftwareStartConvCmd(ADC1, ENABLE);
			while (!ADC_GetFlagStatus(ADC1, ADC_FLAG_EOC)) {}
			adcval = ADC_GetConversionValue(ADC1);
#ifdef USE_TWO_POINT_VOLTAGE_CORRECTION
#define ACTUAL_BATTERY_VOLTAGE_RANGE (ACTUAL_BATTERY_VOLTAGE_HI - ACTUAL_BATTERY_VOLTAGE_LO)
#define REPORTED_TELEMETRY_VOLTAGE_RANGE (REPORTED_TELEMETRY_VOLTAGE_HI - REPORTED_TELEMETRY_VOLTAGE_LO)
			return ((((float)adcval * (float)ADC_SCALEFACTOR) - (float)REPORTED_TELEMETRY_VOLTAGE_LO) * ((float)ACTUAL_BATTERY_VOLTAGE_RANGE / (float)REPORTED_TELEMETRY_VOLTAGE_RANGE)) + (float)ACTUAL_BATTERY_VOLTAGE_LO;
#else
			return (float)adcval * ((float)(ADC_SCALEFACTOR * (ACTUAL_BATTERY_VOLTAGE / REPORTED_TELEMETRY_VOLTAGE)));
#endif
		case 1:
			return 1.0f;
		default:
			return 0;
	}
}

#else
void adc_init(void) {}
float adc_read(int channel)
{
	switch (channel) {
		case 0: return 4.20f;
		case 1: return 1.0f;
		default: return 0;
	}
}
#endif
