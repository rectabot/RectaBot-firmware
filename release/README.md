# RectaBot v1.0 — grblHAL Firmware Release

**Spremno za flash na RP2350B kad ploče stignu.**

---

## 📦 Šta je u ovom folderu

| Fajl | Svrha |
|---|---|
| `README.md` | Ova dokumentacija |
| `BUILD.md` | Kako kompajlovati firmware iz source-a |
| `CONFIG.md` | Sample `$$` konfiguracija za 5-osu RectaBot |
| `FLASH.md` | Procedura za flashovanje firmware-a |
| `grblHAL_RectaBot_v1.0.uf2` | **TBD** — pre-built firmware (treba kompajlovati) |

---

## 🚀 Quick Path za bring-up dan

1. **Pre nego što ploča stigne:** Pročitaj [BUILD.md](BUILD.md) i kompajluj firmware (~1h)
2. **Kad ploča stigne:** Pratiš [FLASH.md](FLASH.md) (~15 min)
3. **Posle flash-a:** Pratiš [CONFIG.md](CONFIG.md) (~20 min)

---

## ⚙️ Build konfiguracija (verifikovana)

| Parametar | Vrednost | Gde se postavlja |
|---|---|---|
| **PICO_BOARD** | `pico2` (za RP2350) | `CMakeLists.txt` line 29 |
| **BOARD_MY_MACHINE** | enabled | `my_machine.h` line 37 |
| **ADD_ETHERNET** | `ON` (W5500) | CMake build flag |
| **ADD_SDCARD** | `ON` (microSD) | `my_machine.h` line 67 (SDCARD_ENABLE 2) |
| **N_AXIS** | 5 (X/Y/Z/A/B) | grbl/config.h |
| **Y_GANGED + Y_AUTO_SQUARE** | enabled | `my_machine.h` line 121-122 |
| **WIZCHIP** | 5500 | `my_machine.h` line 62 |

---

## ✅ Verifikovano

- ✅ `my_machine_map.h` konzistentno sa [Pinout.md](../../Docs/Pinout.md)
- ✅ STEP/DIR/EN pinovi su konsekutivni (PIO requirement)
- ✅ INVERT_MASK ($2=31, $3=31, $4=1) potreban za 74HC14D Schmitt inverter
- ✅ SPI0 (W5500) i SPI1 (microSD) odvojeni
- ✅ B-osa kao Y2 tandem za auto-square

---

## ⚠️ Što treba uraditi PRE flash-a

1. **Kompajluj firmware** — vidi [BUILD.md](BUILD.md)
2. **Konfiguriši `my_machine.h`** za sve enabled opcije:
   - `ETHERNET_ENABLE` → uncomment + W5500
   - `SDCARD_ENABLE` → 2 (sa YModem upload)
3. **Konfiguriši `CMakeLists.txt`**:
   - `option(ADD_ETHERNET ... ON)` → promeni OFF u ON
4. **Build → `grblHAL.uf2`** u `build/` folderu
5. **Rename u** `grblHAL_RectaBot_v1.0.uf2`
6. **Premesti u** ovaj `release/` folder

---

## 📊 Build verifikacija

Pre nego što flash-uješ, proveri da li firmware sadrži ispravne pinove:

```
$pins
```

Trebaš videti listu kao:
```
[PIN:X_LIMIT:GP33]
[PIN:Y_LIMIT:GP34]
[PIN:Z_LIMIT:GP35]
...
```

Ako se neka linija ne slaže sa Pinout.md → build je pogrešno konfigurisan.

---

*Vidi takođe: [../README.md](../README.md) (Firmware folder) i [../my_machine_map.h](../boards/my_machine_map.h)*
