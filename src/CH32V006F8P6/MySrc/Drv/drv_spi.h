/**
 * @file drv_spi.h
 * @author Chimipupu(https://github.com/Chimipupu)
 * @brief CH32V006 SPIドライバ
 * @version 0.1
 * @date 2026-07-05
 * @copyright Copyright (c) 2026 Chimipupu All Rights Reserved.
 */
#if 0
#ifndef DRV_SPI_H
#define DRV_SPI_H

#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdbool.h>

#include <ch32v00x.h>

// -----------------------------------------------------------
// [コンパイルスイッチ]
#define SPI_HOST_MODE     0
#define SPI_SLAVE_MODE    1

#define SPI_MODE   SPI_HOST_MODE
//#define SPI_MODE   SPI_SLAVE_MODE

// I2Cクロック
#define SPI_CLOCK_100_KHZ             100000  // I2C SCLクロック = 100KHz
#define SPI_CLOCK_400_KHZ             400000  // I2C SCLクロック = 400KHz
#define SPI_CLOCK_1_MHZ               1000000 // I2C SCLクロック = 1MHz

// -----------------------------------------------------------
// [Define]

// -----------------------------------------------------------
typedef enum {
    SPI_RET_BUSY = 0,   // Busy
    SPI_RET_EXEC,       // 処理中
    SPI_RET_END,        // 処理完了
    SPI_RET_ERR = 0xFF, // エラー
} drv_spi_ret;

// -----------------------------------------------------------
// [API]

#if (SPI_MODE == SPI_SLAVE_MODE)
void drc_spi_Init(uint32_t bound, uint16_t address);
#else
void drc_spi_Init(uint32_t bound);
#endif

drv_spi_ret drv_spi_write(int8_t *p_write_buf, uint8_t data_len);
drv_spi_ret drv_spi_read(uint8_t *p_read_buf, uint8_t data_len);
// -----------------------------------------------------------

#endif // DRV_SPI_H
#endif