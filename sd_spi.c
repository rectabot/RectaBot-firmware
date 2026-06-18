/*
  sd_spi.c - dedicated SPI support for the microSD card (SPI1)

  Part of grblHAL driver for RP2350 / RectaBot v1.0

  Mirrors spi.c but operates on the SD card's own SPI bus (SD_SPI_PORT) so the
  SD card and the W5500 Ethernet controller (on the generic SPI_PORT, spi.c)
  can be used at the same time on two physically separate buses.

  grblHAL is free software: you can redistribute it and/or modify
  it under the terms of the GNU General Public License as published by
  the Free Software Foundation, either version 3 of the License, or
  (at your option) any later version.

  grblHAL is distributed in the hope that it will be useful,
  but WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
  GNU General Public License for more details.

  You should have received a copy of the GNU General Public License
  along with grblHAL. If not, see <http://www.gnu.org/licenses/>.
*/

#include "driver.h"

#if SDCARD_ENABLE && defined(SD_SPI_PORT)

#include "sd_spi.h"

#include "hardware/dma.h"
#include "hardware/spi.h"
#include "pico/stdlib.h"

#define SDSPIport(p) SDSPIportI(p)
#define SDSPIportI(p) spi ## p
#define SDSPIdreqRX(p) SDSPIdreqrxI(p)
#define SDSPIdreqrxI(p) DREQ_SPI ## p ## _RX
#define SDSPIdreqTX(p) SDSPIdreqtxI(p)
#define SDSPIdreqtxI(p) DREQ_SPI ## p ## _TX

#define SDSPIPORT SDSPIport(SD_SPI_PORT)
#define SDSPIDMARX SDSPIdreqRX(SD_SPI_PORT)
#define SDSPIDMATX SDSPIdreqTX(SD_SPI_PORT)

#define SD_SPI_CLK 8000000

typedef struct
{
    int channel;
    dma_channel_config config;
    io_rw_32 *port;
    uint8_t dummy;
} sd_spi_dma_t;

static sd_spi_dma_t dma_tx;
static sd_spi_dma_t dma_rx;

void sd_spi_start (void)
{
    static const periph_pin_t sck = {
        .function = Output_SPICLK,
        .group = PinGroup_SPI,
        .pin = SD_SPI_SCK_PIN,
        .mode = { .mask = PINMODE_OUTPUT }
    };

    static const periph_pin_t sdo = {
        .function = Input_MISO,
        .group = PinGroup_SPI,
        .pin = SD_SPI_MISO_PIN,
        .mode = { .mask = PINMODE_NONE }
    };

    static const periph_pin_t sdi = {
        .function = Output_MOSI,
        .group = PinGroup_SPI,
        .pin = SD_SPI_MOSI_PIN,
        .mode = { .mask = PINMODE_NONE }
    };

    static bool init = false;

    if(!init) {

        spi_init(SDSPIPORT, SD_SPI_CLK);
        gpio_set_function(SD_SPI_SCK_PIN, GPIO_FUNC_SPI);
        gpio_set_function(SD_SPI_MISO_PIN, GPIO_FUNC_SPI);
        gpio_set_function(SD_SPI_MOSI_PIN, GPIO_FUNC_SPI);

        hal.periph_port.register_pin(&sck);
        hal.periph_port.register_pin(&sdi);
        hal.periph_port.register_pin(&sdo);

        dma_rx.port = &spi_get_hw(SDSPIPORT)->dr;
        dma_rx.channel = dma_claim_unused_channel(true);
        dma_rx.config = dma_channel_get_default_config(dma_rx.channel);
        channel_config_set_transfer_data_size(&dma_rx.config, DMA_SIZE_8);
        channel_config_set_dreq(&dma_rx.config, SDSPIDMARX);
        channel_config_set_read_increment(&dma_rx.config, false);

        dma_tx.dummy = 0xFF;
        dma_tx.port = &spi_get_hw(SDSPIPORT)->dr;
        dma_tx.channel = dma_claim_unused_channel(true);
        dma_tx.config = dma_channel_get_default_config(dma_tx.channel);
        channel_config_set_transfer_data_size(&dma_tx.config, DMA_SIZE_8);
        channel_config_set_dreq(&dma_tx.config, SDSPIDMATX);
        channel_config_set_write_increment(&dma_tx.config, false);

        init = true;
    }
}

void sd_spi_set_speed (uint32_t freq_hz)
{
    static uint32_t spi_freq = SD_SPI_CLK;

    if(freq_hz && freq_hz != spi_freq)
        spi_set_baudrate(SDSPIPORT, (spi_freq = freq_hz));
}

uint8_t sd_spi_get_byte (void)
{
    uint8_t byte;

    spi_read_blocking(SDSPIPORT, 0xFF, &byte, 1);

    return byte;
}

void sd_spi_put_byte (uint8_t byte)
{
    spi_write_blocking(SDSPIPORT, &byte, 1);
}

void sd_spi_write (uint8_t *data, uint16_t len)
{
    if(len <= 2)
        spi_write_blocking(SDSPIPORT, data, len);
    else {
        channel_config_set_read_increment(&dma_tx.config, true);
        dma_channel_configure(dma_tx.channel, &dma_tx.config, dma_tx.port, data, len, false);

        channel_config_set_write_increment(&dma_rx.config, false);
        dma_channel_configure(dma_rx.channel, &dma_rx.config, &dma_rx.dummy, dma_rx.port, len, false);

        dma_start_channel_mask((1 << dma_tx.channel) | (1 << dma_rx.channel));
        dma_channel_wait_for_finish_blocking(dma_rx.channel);
    }
}

void sd_spi_read (uint8_t *data, uint16_t len)
{
    if(len <= 2) {
        spi_read_blocking(SDSPIPORT, 0xFF, data, len);
    } else {
        channel_config_set_read_increment(&dma_tx.config, false);
        dma_channel_configure(dma_tx.channel, &dma_tx.config, dma_tx.port, &dma_tx.dummy, len, false);

        channel_config_set_write_increment(&dma_rx.config, true);
        dma_channel_configure(dma_rx.channel, &dma_rx.config, data, dma_rx.port, len, false);

        dma_start_channel_mask((1 << dma_tx.channel) | (1 << dma_rx.channel));
        dma_channel_wait_for_finish_blocking(dma_rx.channel);
    }
}

#endif // SDCARD_ENABLE && defined(SD_SPI_PORT)
