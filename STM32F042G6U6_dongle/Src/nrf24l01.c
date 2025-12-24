/**
  * NRF24L01 High-Level Driver for STM32F042
  * Provides simplified API for wireless communication
  * 
  * MUST MATCH taki_mina keyboard TX configuration:
  * - No auto-ack
  * - 1 Mbps
  * - Channel 76
  * - Address: "KEY01"
  * - 8-byte payload
  */

#include "nrf24l01.h"
#include "nrf_driver.h"
#include "stm32f0xx_hal.h"
#include <string.h>

/* NRF24L01 Commands */
#define NRF_CMD_R_RX_PAYLOAD    0x61
#define NRF_CMD_W_TX_PAYLOAD    0xA0
#define NRF_CMD_FLUSH_TX        0xE1
#define NRF_CMD_FLUSH_RX        0xE2
#define NRF_CMD_NOP             0xFF

/* Status Register Bits */
#define NRF_STATUS_RX_DR        0x40
#define NRF_STATUS_TX_DS        0x20
#define NRF_STATUS_MAX_RT       0x10
#define NRF_STATUS_RX_P_NO      0x0E
#define NRF_STATUS_TX_FULL      0x01

/* Config Register Bits */
#define NRF_CONFIG_MASK_RX_DR   0x40
#define NRF_CONFIG_MASK_TX_DS   0x20
#define NRF_CONFIG_MASK_MAX_RT  0x10
#define NRF_CONFIG_EN_CRC       0x08
#define NRF_CONFIG_CRCO         0x04
#define NRF_CONFIG_PWR_UP       0x02
#define NRF_CONFIG_PRIM_RX      0x01

/* Shared address - MUST match keyboard TX */
static const uint8_t NRF_ADDRESS[5] = {'K', 'E', 'Y', '0', '1'};

extern SPI_HandleTypeDef hspi1;

/**
  * Initialize NRF24L01 module
  */
void nrf24_init(void) {
    // Small delay for NRF24 to power up
    HAL_Delay(100);
    
    // Flush FIFOs first
    nrf_cmd(NRF_CMD_FLUSH_TX, &nrf_status);
    nrf_cmd(NRF_CMD_FLUSH_RX, &nrf_status);
    
    // Clear all status flags
    uint8_t status_clear = 0x70;
    nrf_wr_cmd(REG_WR_CMD | REG_STATUS, &nrf_status, &status_clear, 1);
    
    // Disable auto-acknowledgement (MUST match TX)
    uint8_t en_aa = 0x00;
    nrf_wr_cmd(REG_WR_CMD | REG_EN_AA, &nrf_status, &en_aa, 1);
    
    // Disable retransmit (no auto-ack means no retransmit)
    uint8_t setup_retr = 0x00;
    nrf_wr_cmd(REG_WR_CMD | REG_SETUP_RETR, &nrf_status, &setup_retr, 1);
    
    // Enable RX addresses for pipe 0
    uint8_t en_rxaddr = 0x01;
    nrf_wr_cmd(REG_WR_CMD | REG_EN_RXADDR, &nrf_status, &en_rxaddr, 1);
    
    // Set address width to 5 bytes
    uint8_t setup_aw = 0x03;
    nrf_wr_cmd(REG_WR_CMD | REG_SETUP_AW, &nrf_status, &setup_aw, 1);
    
    // Set RF channel (MUST match TX)
    uint8_t rf_ch = 76;
    nrf_wr_cmd(REG_WR_CMD | REG_RF_CH, &nrf_status, &rf_ch, 1);
    
    // Set RF setup: 1Mbps, 0dBm (MUST match TX: 0x06)
    uint8_t rf_setup = 0x06;
    nrf_wr_cmd(REG_WR_CMD | REG_RF_SETUP, &nrf_status, &rf_setup, 1);
    
    // Set RX address pipe 0 (MUST match TX)
    nrf_wr_cmd(REG_WR_CMD | REG_RX_ADDR_P0, &nrf_status, (uint8_t*)NRF_ADDRESS, 5);
    
    // Set TX address (for any TX operations)
    nrf_wr_cmd(REG_WR_CMD | REG_TX_ADDR, &nrf_status, (uint8_t*)NRF_ADDRESS, 5);
    
    // Set payload width for pipe 0
    uint8_t rx_pw_p0 = NRF_PAYLOAD_SIZE;
    nrf_wr_cmd(REG_WR_CMD | REG_RX_PW_P0, &nrf_status, &rx_pw_p0, 1);
}

/**
  * Configure as transmitter
  */
void nrf24_init_tx(void) {
    nrf_ce(false);
    
    // Flush FIFOs
    nrf_cmd(NRF_CMD_FLUSH_TX, &nrf_status);
    nrf_cmd(NRF_CMD_FLUSH_RX, &nrf_status);
    
    // Clear status flags
    uint8_t status_clear = 0x70;
    nrf_wr_cmd(REG_WR_CMD | REG_STATUS, &nrf_status, &status_clear, 1);
    
    // Power up, TX mode, CRC enabled (matches keyboard: 0x0E)
    uint8_t config = 0x0E;
    nrf_wr_cmd(REG_WR_CMD | REG_CONFIG, &nrf_status, &config, 1);
    
    HAL_Delay(5);  // Power up delay
}

/**
  * Configure as receiver
  * Sets ALL registers (don't rely on nrf24_init)
  */
void nrf24_init_rx(void) {
    nrf_ce(false);
    
    // Flush FIFOs
    nrf_cmd(NRF_CMD_FLUSH_TX, &nrf_status);
    nrf_cmd(NRF_CMD_FLUSH_RX, &nrf_status);
    
    // Clear status flags
    uint8_t val = 0x70;
    nrf_wr_cmd(REG_WR_CMD | REG_STATUS, &nrf_status, &val, 1);
    
    // Disable auto-ack (MUST match TX)
    val = 0x00;
    nrf_wr_cmd(REG_WR_CMD | REG_EN_AA, &nrf_status, &val, 1);
    
    // Set RF channel (MUST match TX)
    val = 76;
    nrf_wr_cmd(REG_WR_CMD | REG_RF_CH, &nrf_status, &val, 1);
    
    // Set 5-byte address width
    val = 0x03;
    nrf_wr_cmd(REG_WR_CMD | REG_SETUP_AW, &nrf_status, &val, 1);
    
    // Set RX address pipe 0 (MUST match TX)
    nrf_wr_cmd(REG_WR_CMD | REG_RX_ADDR_P0, &nrf_status, (uint8_t*)NRF_ADDRESS, 5);
    
    // Set payload width
    val = NRF_PAYLOAD_SIZE;
    nrf_wr_cmd(REG_WR_CMD | REG_RX_PW_P0, &nrf_status, &val, 1);
    
    // Enable RX pipe 0
    val = 0x01;
    nrf_wr_cmd(REG_WR_CMD | REG_EN_RXADDR, &nrf_status, &val, 1);
    
    // RF setup: 1Mbps, 0dBm (MUST match TX: 0x06)
    val = 0x06;
    nrf_wr_cmd(REG_WR_CMD | REG_RF_SETUP, &nrf_status, &val, 1);
    
    // Power up, RX mode, CRC enabled (0x0F)
    val = 0x0F;
    nrf_wr_cmd(REG_WR_CMD | REG_CONFIG, &nrf_status, &val, 1);
    
    HAL_Delay(5);  // Power up delay
    
    // Start listening
    nrf_ce(true);
}

/**
  * Get status register
  */
uint8_t nrf24_get_status(void) {
    uint8_t status;
    nrf_cmd(NRF_CMD_NOP, &status);
    return status;
}

/**
  * Check if data is available to read
  * ONLY check RX_DR flag - matches keyboard driver exactly
  */
bool nrf24_available(void) {
    uint8_t status = nrf24_get_status();
    
    // 0xFF means SPI read failed or module not connected (MISO floating high)
    if (status == 0xFF) {
        return false;
    }
    
    // ONLY check RX_DR flag (bit 6) - actual data received interrupt
    // Do NOT check FIFO as it can give false positives
    if (status & NRF_STATUS_RX_DR) {
        return true;
    }
    
    return false;
}

/**
  * Read received data
  */
void nrf24_read(uint8_t* data, uint8_t len) {
    uint8_t tx_dummy[32];
    memset(tx_dummy, 0xFF, sizeof(tx_dummy));
    
    nrf_csn(false);
    
    uint8_t cmd = NRF_CMD_R_RX_PAYLOAD;
    HAL_SPI_TransmitReceive(&hspi1, &cmd, &nrf_status, 1, HAL_MAX_DELAY);
    
    /* Must transmit dummy bytes to generate clock for reading */
    HAL_SPI_TransmitReceive(&hspi1, tx_dummy, data, len, HAL_MAX_DELAY);
    
    nrf_csn(true);
    
    // Clear RX_DR flag
    uint8_t status_clear = NRF_STATUS_RX_DR;
    nrf_wr_cmd(REG_WR_CMD | REG_STATUS, &nrf_status, &status_clear, 1);
}

/**
  * Send data (blocking)
  * Returns true if sent successfully, false if failed
  */
bool nrf24_send(uint8_t* data, uint8_t len) {
    nrf_ce(false);
    
    // Write payload to TX FIFO
    nrf_csn(false);
    uint8_t cmd = NRF_CMD_W_TX_PAYLOAD;
    HAL_SPI_TransmitReceive(&hspi1, &cmd, &nrf_status, 1, HAL_MAX_DELAY);
    HAL_SPI_Transmit(&hspi1, data, len, HAL_MAX_DELAY);
    nrf_csn(true);
    
    // Pulse CE to start transmission
    nrf_ce(true);
    HAL_Delay(1);  // Minimum 10us pulse
    nrf_ce(false);
    
    // Wait for transmission to complete (max 4ms with retries)
    uint32_t timeout = HAL_GetTick() + 10;
    uint8_t status;
    while (HAL_GetTick() < timeout) {
        status = nrf24_get_status();
        
        if (status & NRF_STATUS_TX_DS) {
            // Success - clear flag
            uint8_t status_clear = NRF_STATUS_TX_DS;
            nrf_wr_cmd(REG_WR_CMD | REG_STATUS, &nrf_status, &status_clear, 1);
            nrf_cmd(NRF_CMD_FLUSH_TX, &nrf_status);
            return true;
        }
        
        if (status & NRF_STATUS_MAX_RT) {
            // Failed - clear flag and flush
            uint8_t status_clear = NRF_STATUS_MAX_RT;
            nrf_wr_cmd(REG_WR_CMD | REG_STATUS, &nrf_status, &status_clear, 1);
            nrf_cmd(NRF_CMD_FLUSH_TX, &nrf_status);
            return false;
        }
        
        HAL_Delay(1);
    }
    
    // Timeout - flush and return false
    nrf_cmd(NRF_CMD_FLUSH_TX, &nrf_status);
    return false;
}
