/*********************************************************************
*       File    : SEGGER_SYSVIEW_Conf.c                             *
*       Purpose : SEGGER SystemView Configuration                   *
**********************************************************************
*/

#include "SEGGER_SYSVIEW.h"
#include "stm32l4xx.h"  

#define SYSVIEW_CPU_FREQ         (SystemCoreClock)
#define SYSVIEW_TIMESTAMP_FREQ   (SystemCoreClock)
#define SYSVIEW_APP_NAME         "FreeRTOS App"
#define SYSVIEW_DEVICE_NAME      "STM32"

static void _cbSendSystemDesc(void) {
  SEGGER_SYSVIEW_SendSysDesc("N=" SYSVIEW_APP_NAME ",D=" SYSVIEW_DEVICE_NAME);
  SEGGER_SYSVIEW_SendSysDesc("I#15=SysTick");
}

void SEGGER_SYSVIEW_Conf(void) {
  SEGGER_SYSVIEW_Init(SYSVIEW_TIMESTAMP_FREQ, SYSVIEW_CPU_FREQ,
                      NULL, _cbSendSystemDesc);
}
