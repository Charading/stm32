/**
  * NRF24L01 High-Level Driver for STM32F042
  * Provides simplified API for wireless communication
  */

#ifndef NRF24L01_H
#define NRF24L01_H

#include <stdint.h>
#include <stdbool.h>

#define NRF_PAYLOAD_SIZE 8  // 8 bytes payload

/* Function Prototypes */
void nrf24_init(void);
void nrf24_init_tx(void);
void nrf24_init_rx(void);
uint8_t nrf24_get_status(void);
bool nrf24_available(void);
void nrf24_read(uint8_t* data, uint8_t len);
bool nrf24_send(uint8_t* data, uint8_t len);

#endif /* NRF24L01_H */
