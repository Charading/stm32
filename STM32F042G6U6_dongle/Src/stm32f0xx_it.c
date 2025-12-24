/**
  * STM32F042 Interrupt Service Routines
  */

#include "stm32f0xx_hal.h"
#include "stm32f0xx_it.h"

/* External variables */
extern PCD_HandleTypeDef hpcd_USB_FS;

/**
  * This function handles Non maskable interrupt.
  */
void NMI_Handler(void)
{
  while (1)
  {
  }
}

/**
  * This function handles Hard fault interrupt.
  */
void HardFault_Handler(void)
{
  while (1)
  {
  }
}

/**
  * This function handles System service call via SWI instruction.
  */
void SVC_Handler(void)
{
}

/**
  * This function handles Pendable request for system service.
  */
void PendSV_Handler(void)
{
}

/**
  * This function handles System tick timer.
  */
void SysTick_Handler(void)
{
  HAL_IncTick();
}

/**
  * This function handles USB global interrupt.
  */
void USB_IRQHandler(void)
{
  HAL_PCD_IRQHandler(&hpcd_USB_FS);
}
