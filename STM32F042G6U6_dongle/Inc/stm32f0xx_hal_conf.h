/**
  * STM32F0xx HAL Configuration File
  */

#ifndef __STM32F0xx_HAL_CONF_H
#define __STM32F0xx_HAL_CONF_H

#ifdef __cplusplus
 extern "C" {
#endif

/* Module Selection - Only enable what we need to save flash space */
#define HAL_MODULE_ENABLED
#define HAL_CORTEX_MODULE_ENABLED
#define HAL_DMA_MODULE_ENABLED          /* Required by SPI HAL driver structure */
#define HAL_FLASH_MODULE_ENABLED        /* Required by RCC and HAL core */
#define HAL_GPIO_MODULE_ENABLED
/* #define HAL_PWR_MODULE_ENABLED */    /* Disabled to save space */
#define HAL_RCC_MODULE_ENABLED
#define HAL_RCCEx_MODULE_ENABLED        /* Required for CRS */
#define HAL_SPI_MODULE_ENABLED
/* #define HAL_UART_MODULE_ENABLED */     /* Disabled to save space - comment out if debug needed */
#define HAL_PCD_MODULE_ENABLED          /* USB Device peripheral */

/* Oscillator Values */
#if !defined  (HSE_VALUE) 
  #define HSE_VALUE    8000000U  /*!< Value of the External oscillator in Hz */
#endif

#if !defined  (HSE_STARTUP_TIMEOUT)
  #define HSE_STARTUP_TIMEOUT    100U   /*!< Time out for HSE start up, in ms */
#endif

#if !defined  (HSI_VALUE)
  #define HSI_VALUE    8000000U  /*!< Value of the Internal oscillator in Hz*/
#endif

#if !defined  (HSI48_VALUE) 
  #define HSI48_VALUE  48000000U /*!< Value of the Internal High Speed oscillator for USB in Hz*/
#endif

#if !defined  (LSI_VALUE) 
 #define LSI_VALUE  40000U      /*!< LSI Typical Value in Hz*/
#endif

#if !defined  (LSE_VALUE)
 #define LSE_VALUE  32768U      /*!< Value of the External Low Speed oscillator in Hz */
#endif

#if !defined  (LSE_STARTUP_TIMEOUT)
  #define LSE_STARTUP_TIMEOUT    5000U   /*!< Time out for LSE start up, in ms */
#endif

/* System Configuration */
#define  VDD_VALUE                    3300U /*!< Value of VDD in mv */
#define  TICK_INT_PRIORITY            0U    /*!< tick interrupt priority */
#define  USE_RTOS                     0U
#define  PREFETCH_ENABLE              1U

/* SPI Peripheral */
#define USE_SPI_CRC                     0U

/* Assert Selection */
#ifdef  USE_FULL_ASSERT
  #define assert_param(expr) ((expr) ? (void)0U : assert_failed((uint8_t *)__FILE__, __LINE__))
  void assert_failed(uint8_t* file, uint32_t line);
#else
  #define assert_param(expr) ((void)0U)
#endif

/* HAL Includes */
#ifdef HAL_RCC_MODULE_ENABLED
  #include "stm32f0xx_hal_rcc.h"
#endif

#ifdef HAL_GPIO_MODULE_ENABLED
  #include "stm32f0xx_hal_gpio.h"
#endif

#ifdef HAL_DMA_MODULE_ENABLED
  #include "stm32f0xx_hal_dma.h"
#endif

#ifdef HAL_CORTEX_MODULE_ENABLED
  #include "stm32f0xx_hal_cortex.h"
#endif

#ifdef HAL_FLASH_MODULE_ENABLED
  #include "stm32f0xx_hal_flash.h"
#endif

/*
#ifdef HAL_PWR_MODULE_ENABLED
  #include "stm32f0xx_hal_pwr.h"
#endif

#ifdef HAL_UART_MODULE_ENABLED
  #include "stm32f0xx_hal_uart.h"
#endif
*/

#ifdef HAL_SPI_MODULE_ENABLED
  #include "stm32f0xx_hal_spi.h"
#endif

#ifdef HAL_PCD_MODULE_ENABLED
  #include "stm32f0xx_hal_pcd.h"
#endif

#ifdef __cplusplus
}
#endif

#endif /* __STM32F0xx_HAL_CONF_H */
