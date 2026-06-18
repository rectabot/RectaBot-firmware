/*
  sd_spi.h - dedicated SPI support for the microSD card (SPI1)

  Part of grblHAL driver for RP2350 / RectaBot v1.0

  The RectaBot hardware uses two separate SPI buses:
    - SPI0 (spi.c)    : W5500 Ethernet
    - SPI1 (sd_spi.c) : microSD card

  This keeps the SD card on its own physical bus (SD_SPI_PORT) so it can be
  used together with networking, which stays on the generic SPI_PORT (spi.c).
*/

#pragma once

#include <stdint.h>

void sd_spi_start (void);
void sd_spi_set_speed (uint32_t freq_hz);
uint8_t sd_spi_get_byte (void);
void sd_spi_put_byte (uint8_t byte);
void sd_spi_write (uint8_t *data, uint16_t len);
void sd_spi_read (uint8_t *data, uint16_t len);
