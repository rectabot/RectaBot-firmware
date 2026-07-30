/*

  flash.c - driver code for RP2040 ARM processor

  Part of grblHAL

  Copyright (c) 2021-2022 Terje Io

  This code reads/writes the whole RAM-based emulated EPROM contents from/to flash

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

/*
	IMPORTANT! If both cores are in use synchronization has to be added since flash cannot be read during programming
	
	See 4.1.8. hardware_flash in the SDK documentation.
*/

#include <string.h>

#include "hardware/flash.h"
#include "hardware/regs/addressmap.h"

#include "driver.h"

#define FLASH_TARGET_OFFSET (2016 * 1024) // Last 32K

static const uint8_t *flash_target = (const uint8_t *)(XIP_BASE + FLASH_TARGET_OFFSET);    // Last page start adress

bool memcpy_from_flash (uint8_t *dest)
{
    memcpy(dest, flash_target, hal.nvs.size);

    return true;
}

bool memcpy_to_flash (uint8_t *source)
{
    if (!memcmp(source, flash_target, hal.nvs.size))
        return true;
 
    __disable_irq();
    flash_range_erase(FLASH_TARGET_OFFSET, FLASH_SECTOR_SIZE); // 4K
    flash_range_program(FLASH_TARGET_OFFSET, source, FLASH_PAGE_SIZE * (hal.nvs.size / FLASH_PAGE_SIZE + (hal.nvs.size % FLASH_PAGE_SIZE ? 1 :0)));
    __enable_irq();
 
    return !memcmp(source, flash_target, hal.nvs.size);
}

// Drop the settings sector to 0xFF without reading it first.
//
// memcpy_to_flash() cannot do this job: it writes back a buffer the core built
// from settings it managed to parse. When the stored image is itself what broke
// the board there is nothing to parse and nothing to write back — which is why
// reflashing never fixed it. Copying a .uf2 rewrites the program area and leaves
// this sector standing, so every reflash inherited the same poison.
//
// An erased sector fails read_global_settings()'s checksum, and that is a path
// the core already handles on its own: it restores defaults and reports
// Status_SettingReadFail. So this needs no cooperation from anything above it.
bool flash_erase_nvs (void)
{
    __disable_irq();
    flash_range_erase(FLASH_TARGET_OFFSET, FLASH_SECTOR_SIZE); // 4K
    __enable_irq();

    return *flash_target == 0xFF;
}
