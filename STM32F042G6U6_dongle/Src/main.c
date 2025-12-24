/**
 ******************************************************************************
 * @file           : main.c
 * @brief          : Wireless NRF24L01 Receiver for STM32F042G6U6
 ******************************************************************************
 * Receives wireless data via NRF24L01 and outputs debug info via UART
 * 
 * Pin Configuration:
 * - PA4: NSS/CS
 * - PA5: SCK
 * - PA6: MISO
 * - PA7: MOSI
 * - PB0: CE
 * - PB1: IRQ
 ******************************************************************************
 */

#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include "stm32f0xx_hal.h"
#include "nrf24l01.h"
#include "nrf_driver.h"
#include "usbd_core.h"
#include "usbd_def.h"
#include "usbd_desc.h"
#include "usbd_hid_keyboard.h"

/* Handles */
SPI_HandleTypeDef hspi1;
// UART_HandleTypeDef huart1;  // Disabled to save space
USBD_HandleTypeDef hUsbDeviceFS;

/* Test packet command bytes */
#define CMD_TEST_BUTTON  0xAA
#define CMD_LED_ON       0xBB
#define CMD_LED_OFF      0xCC

/* HID report structure (matches what TX sends) */
typedef struct {
    uint8_t modifier;
    uint8_t reserved;
    uint8_t keycodes[6];
} keyboard_report_t;

/* Function Prototypes */
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_SPI1_Init(void);
// static void MX_USART1_UART_Init(void);  // Disabled to save space
void Error_Handler(void);
// int _write(int file, char *ptr, int len);  // Disabled to save space

/* Main Program */
int main(void)
{
    /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
    HAL_Init();

    /* Configure the system clock to 48 MHz */
    SystemClock_Config();

    /* Initialize all configured peripherals */
    MX_GPIO_Init();
    MX_SPI1_Init();
    // MX_USART1_UART_Init();  // Disabled to save space

    /* Reset USB peripheral before init */
    __HAL_RCC_USB_FORCE_RESET();
    HAL_Delay(10);
    __HAL_RCC_USB_RELEASE_RESET();
    HAL_Delay(50);

    /* Initialize USB Device Library */
    if (USBD_Init(&hUsbDeviceFS, &FS_Desc, DEVICE_FS) != USBD_OK)
    {
        Error_Handler();
    }
    
    /* Add USB HID Class */
    if (USBD_RegisterClass(&hUsbDeviceFS, &USBD_HID_Keyboard) != USBD_OK)
    {
        Error_Handler();
    }
    
    /* Start USB Device */
    if (USBD_Start(&hUsbDeviceFS) != USBD_OK)
    {
        Error_Handler();
    }
    
    /* Additional delay for USB enumeration */
    HAL_Delay(100);

    /* Startup blink to confirm code is running */
    for (int i = 0; i < 3; i++) {
        HAL_GPIO_WritePin(GPIOB, GPIO_PIN_1, GPIO_PIN_SET);
        HAL_Delay(100);
        HAL_GPIO_WritePin(GPIOB, GPIO_PIN_1, GPIO_PIN_RESET);
        HAL_Delay(100);
    }
    
    /* SPI TEST: Try to read NRF24 CONFIG register (default = 0x08) */
    HAL_Delay(200);
    
    /* Manual SPI test - toggle CSN and send command */
    uint8_t tx_cmd = 0x00;  /* Read CONFIG register */
    uint8_t rx_status = 0;
    uint8_t rx_data = 0;
    uint8_t tx_dummy = 0xFF;
    
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_RESET);  /* CSN LOW */
    HAL_Delay(1);
    HAL_SPI_TransmitReceive(&hspi1, &tx_cmd, &rx_status, 1, HAL_MAX_DELAY);
    HAL_SPI_TransmitReceive(&hspi1, &tx_dummy, &rx_data, 1, HAL_MAX_DELAY);
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_SET);    /* CSN HIGH */
    
    /* Check SPI result - if broken, show error and halt */
    if (rx_status == 0xFF && rx_data == 0xFF) {
        /* All 0xFF - MISO floating high, no module */
        while (1) {
            HAL_GPIO_TogglePin(GPIOB, GPIO_PIN_1);
            HAL_Delay(50);
        }
    } else if (rx_status == 0x00 && rx_data == 0x00) {
        /* All 0x00 - MISO stuck low */
        while (1) {
            HAL_GPIO_TogglePin(GPIOB, GPIO_PIN_1);
            HAL_Delay(200);
        }
    }
    /* SPI working - continue to main loop */
    
    /* Initialize NRF24L01 */
    nrf24_init();

    /* Start in RX mode */
    nrf24_init_rx();

    /* Main loop variables */
    keyboard_report_t last_report = {0};
    uint32_t rx_count = 0;
    (void)rx_count;  /* Suppress unused warning */

    while (1)
    {
        /* Check for received data */
        if (nrf24_available()) {
            /* Blink PB1 LED */
            HAL_GPIO_WritePin(GPIOB, GPIO_PIN_1, GPIO_PIN_SET);
            
            uint8_t payload[NRF_PAYLOAD_SIZE];
            nrf24_read(payload, NRF_PAYLOAD_SIZE);

            rx_count++;
            
            /* Turn off LED after short delay */
            HAL_Delay(20);
            HAL_GPIO_WritePin(GPIOB, GPIO_PIN_1, GPIO_PIN_RESET);

            /* Process received data */
            /* Check if it's a test command (0xAA, 0xBB, 0xCC) */
            if (payload[0] == CMD_TEST_BUTTON) {
                /* TX button was pressed - ignore on receiver */
            } else if (payload[0] == CMD_LED_ON || payload[0] == CMD_LED_OFF) {
                /* Command from other device - ignore on receiver */
            } else {
                /* Regular keyboard report - validate and send */
                keyboard_report_t report;
                report.modifier = payload[0];
                report.reserved = payload[1];
                memcpy(report.keycodes, &payload[2], 6);
                
                /* Validate keycodes - boot keyboard max is 0x65 */
                /* Invalid keycodes indicate garbage/noise data */
                bool valid = true;
                for (int i = 0; i < 6; i++) {
                    if (report.keycodes[i] > 0x65 && report.keycodes[i] != 0x00) {
                        valid = false;
                        break;
                    }
                }
                
                /* Only process if valid and different from last report */
                if (valid && memcmp(&report, &last_report, sizeof(report)) != 0) {
                    /* Send HID report (key press or release) */
                    if (hUsbDeviceFS.dev_state == USBD_STATE_CONFIGURED) {
                        (void)USBD_HID_Keyboard_SendReport(&hUsbDeviceFS, (uint8_t*)&report, sizeof(report));
                    }
                    
                    last_report = report;
                }
                /* If same as last report or invalid, silently ignore */
            }
        }

        HAL_Delay(1);
    }
}

/**
  * System Clock Configuration to 48 MHz
  */
void SystemClock_Config(void)
{
    RCC_OscInitTypeDef RCC_OscInitStruct = {0};
    RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};
    RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};
    RCC_CRSInitTypeDef RCC_CRSInitStruct = {0};

    /** Initializes the RCC Oscillators according to the specified parameters
    * in the RCC_OscInitTypeDef structure.
    */
    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI48;
    RCC_OscInitStruct.HSI48State = RCC_HSI48_ON;
    RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
    if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
    {
        Error_Handler();
    }

    /** Initializes the CPU, AHB and APB buses clocks
    */
    RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                                |RCC_CLOCKTYPE_PCLK1;
    RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI48;
    RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
    RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;

    if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_1) != HAL_OK)
    {
        Error_Handler();
    }

    /** Select HSI48 as USB clock source */
    PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_USB;
    PeriphClkInit.UsbClockSelection = RCC_USBCLKSOURCE_HSI48;
    if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
    {
        Error_Handler();
    }

    /** Enable Clock Recovery System for USB */
    __HAL_RCC_CRS_CLK_ENABLE();
    
    RCC_CRSInitStruct.Prescaler = RCC_CRS_SYNC_DIV1;
    RCC_CRSInitStruct.Source = RCC_CRS_SYNC_SOURCE_USB;
    RCC_CRSInitStruct.Polarity = RCC_CRS_SYNC_POLARITY_RISING;
    RCC_CRSInitStruct.ReloadValue = __HAL_RCC_CRS_RELOADVALUE_CALCULATE(48000000, 1000);
    RCC_CRSInitStruct.ErrorLimitValue = RCC_CRS_ERRORLIMIT_DEFAULT;
    RCC_CRSInitStruct.HSI48CalibrationValue = RCC_CRS_HSI48CALIBRATION_DEFAULT;

    HAL_RCCEx_CRSConfig(&RCC_CRSInitStruct);
}

/**
  * SPI1 Initialization Function
  */
static void MX_SPI1_Init(void)
{
    /* SPI1 parameter configuration*/
    hspi1.Instance = SPI1;
    hspi1.Init.Mode = SPI_MODE_MASTER;
    hspi1.Init.Direction = SPI_DIRECTION_2LINES;
    hspi1.Init.DataSize = SPI_DATASIZE_8BIT;
    hspi1.Init.CLKPolarity = SPI_POLARITY_LOW;
    hspi1.Init.CLKPhase = SPI_PHASE_1EDGE;
    hspi1.Init.NSS = SPI_NSS_SOFT;
    hspi1.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_64;  // 48MHz/64 = 750kHz (match Pico ~1MHz)
    hspi1.Init.FirstBit = SPI_FIRSTBIT_MSB;
    hspi1.Init.TIMode = SPI_TIMODE_DISABLE;
    hspi1.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
    hspi1.Init.CRCPolynomial = 7;
    hspi1.Init.CRCLength = SPI_CRC_LENGTH_DATASIZE;
    hspi1.Init.NSSPMode = SPI_NSS_PULSE_DISABLE;
    if (HAL_SPI_Init(&hspi1) != HAL_OK)
    {
        Error_Handler();
    }
}

/*
 * USART1 Initialization Function - Disabled to save space
 */
/*
static void MX_USART1_UART_Init(void)
{
    huart1.Instance = USART1;
    huart1.Init.BaudRate = 115200;
    huart1.Init.WordLength = UART_WORDLENGTH_8B;
    huart1.Init.StopBits = UART_STOPBITS_1;
    huart1.Init.Parity = UART_PARITY_NONE;
    huart1.Init.Mode = UART_MODE_TX_RX;
    huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
    huart1.Init.OverSampling = UART_OVERSAMPLING_16;
    huart1.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
    huart1.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
    if (HAL_UART_Init(&huart1) != HAL_OK)
    {
        Error_Handler();
    }
}
*/

/**
  * GPIO Initialization Function
  */
static void MX_GPIO_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    
    /* GPIO Ports Clock Enable */
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();
    
    /* Configure NRF24L01 CSN pin (PA4) as output, start HIGH */
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_4, GPIO_PIN_SET);
    GPIO_InitStruct.Pin = GPIO_PIN_4;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
    
    /* Configure NRF24L01 CE pin (PB0) as output, start LOW */
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_RESET);
    GPIO_InitStruct.Pin = GPIO_PIN_0;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
    
    /* Configure PB1 as debug LED output */
    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_1, GPIO_PIN_RESET);
    GPIO_InitStruct.Pin = GPIO_PIN_1;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
}

/**
  * Error Handler
  */
void Error_Handler(void)
{
    __disable_irq();
    while (1)
    {
    }
}

/*
 * Retarget printf to UART - Disabled to save space
 */
/*
int _write(int file, char *ptr, int len)
{
    HAL_UART_Transmit(&huart1, (uint8_t*)ptr, len, HAL_MAX_DELAY);
    return len;
}
*/

#ifdef  USE_FULL_ASSERT
/**
  * Reports the name of the source file and the source line number
  * where the assert_param error has occurred.
  */
void assert_failed(uint8_t *file, uint32_t line)
{
    /* User can add his own implementation to report the file name and line number,
       ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
}
#endif /* USE_FULL_ASSERT */
