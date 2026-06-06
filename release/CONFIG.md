# RectaBot v1.0 — grblHAL Configuration

**Sample `$$` parametri za 5-axis RectaBot sa DM556 driver-ima.**

Procena: **15-20 min** prvi put, **5 min** za naredne ploče.

---

## ⚠️ KRITIČNI parametri za RectaBot v1.0

**Ovi parametri MORAJU biti postavljeni — inače motori NE rade ispravno.**

### INVERT_MASK ($2, $3, $4)

74HC14D je **Schmitt INVERTER**. Sve STEP/DIR/EN signali su invertovani na izlazu:

```
$2=31      ; STEP_INVERT_MASK = 31 = 0b11111 (X|Y|Z|A|B)
$3=31      ; DIRECTION_INVERT_MASK = 31 (X|Y|Z|A|B)
$4=1       ; STEPPER_ENABLE_INVERT_MASK = 1
```

**Bez ovog setting-a:**
- Motori se ne kreću (STEP signal je obrnut)
- ili rade u pogrešnom smeru
- ili idle-disable ne radi

### Coolant Invert

Coolant signali idu takođe kroz 74HC14D:

```
$5=63      ; LIMIT_INVERT (X|Y|Z|A|B + probe)
           ; Možda treba prilagoditi posle test-a sa pravim opto kolima
```

---

## 📋 Kompletna sample konfiguracija

**Copy-paste u serial monitor (po jedan red, čekaj `ok`):**

```
; ==========================================
; RectaBot v1.0 — base configuration
; Compatible with DM556 driver-ima
; ==========================================

; --- Step / direction / enable ---
$0=10           ; Step pulse, microseconds (DM556 zahteva min 2.5µs)
$1=25           ; Step idle delay, ms (drži motor lock 25ms posle move-a)
$2=31           ; STEP INVERT (KRITIČNO za 74HC14D)
$3=31           ; DIR INVERT (KRITIČNO za 74HC14D)
$4=1            ; ENABLE INVERT (KRITIČNO za 74HC14D)

; --- Limit & probe ---
$5=0            ; LIMIT INVERT (NPN opto = aktivan LOW → 0 znači active LOW)
$6=0            ; PROBE INVERT
$7=2            ; CONTROL INVERT (ESTOP NC normal = invert)

; --- Reporting ---
$10=895         ; Status report mask: MPos + Buf + RX + Limits + Pins + WCO + Override
$11=0.010       ; Junction deviation, mm (smoothness vs accuracy trade-off)
$12=0.002       ; Arc tolerance, mm
$13=0           ; Report inches (0 = mm)
$14=0           ; INVERT CONTROL pins (ako su PNP umesto NPN opto)

; --- Limits & homing ---
$20=0           ; Soft limits OFF (uključi posle home-a)
$21=1           ; Hard limits ON
$22=1           ; Homing cycle ON
$23=3           ; Homing direction invert mask (X-, Y-, Z+ = 3 = 0b011)
$24=25.000      ; Homing locate feed, mm/min
$25=500.000     ; Homing search seek, mm/min
$26=250         ; Homing debounce, ms
$27=1.000       ; Homing pull-off, mm

; --- Spindle ---
$30=24000       ; Max spindle RPM (za 24,000 RPM VFD)
$31=0           ; Min spindle RPM
$32=0           ; Laser mode (0 = spindle, 1 = laser)
$33=5000        ; Spindle PWM freq (Hz, 1-50000)
$34=0.0         ; Spindle PWM off value (%)
$35=0.0         ; Spindle PWM min value (%)
$36=100.0       ; Spindle PWM max value (%)
$37=0           ; Stepper deenergize mask

; --- X axis (npr. ball screw 5mm pitch, 8 microsteps) ---
; Steps per mm = (steps_per_rev × microsteps) / lead_screw_pitch
; Primer: (200 × 8) / 5 = 320 steps/mm
$100=320.000    ; X steps/mm
$110=2000.000   ; X max rate, mm/min
$120=200.000    ; X acceleration, mm/sec²
$130=300.000    ; X max travel, mm

; --- Y axis (sa B kao Y2 tandem auto-square) ---
$101=320.000    ; Y steps/mm
$111=2000.000   ; Y max rate, mm/min
$121=200.000    ; Y acceleration, mm/sec²
$131=200.000    ; Y max travel, mm

; --- Z axis ---
$102=400.000    ; Z steps/mm (ball screw 4mm pitch)
$112=1000.000   ; Z max rate, mm/min (sporo, gravity)
$122=150.000    ; Z acceleration
$132=100.000    ; Z max travel

; --- A axis (rotation, 360°) ---
$103=88.888     ; A steps/° (200×8 / 18°/rev gearbox)
$113=3600.000   ; A max rate, °/min
$123=500.000    ; A acceleration, °/sec²
$133=360.000    ; A max travel, ° (full rotation)

; --- B axis (Y2 tandem - mirrored Y) ---
$104=320.000    ; B = same as Y
$114=2000.000
$124=200.000
$134=200.000

; --- Network (ako ima Ethernet) ---
$70=0           ; Telnet enable
$71=23          ; Telnet port
$72=80          ; HTTP port
$73=81          ; Websocket port
$74=0           ; FTP enable
```

---

## 🧮 Steps/mm kalkulacija za tvoj setup

| Component | Formula |
|---|---|
| Stepper motor | 1.8° = **200 steps/rev** (standardno) |
| DM556 microstep | konfigurisati DIP switches (1, 2, 4, 8, 16, 32) |
| Ball screw pitch | npr. 5mm, 10mm pitch |

### Formula:
```
steps_per_mm = (steps_per_rev × microsteps) / pitch
```

### Primeri:

| Setup | Steps/mm |
|---|---|
| NEMA17 (200) + DM556 (8 µstep) + 5mm pitch | **320** |
| NEMA17 (200) + DM556 (16 µstep) + 5mm pitch | **640** |
| NEMA17 (200) + DM556 (8 µstep) + 10mm pitch | **160** |
| NEMA17 (200) + DM556 (4 µstep) + 5mm pitch | **160** |

### Za belt-driven (GT2):
```
steps_per_mm = (steps_per_rev × microsteps) / (belt_pitch × pulley_teeth)
            = (200 × 8) / (2 × 20)
            = 40 steps/mm  (GT2 belt + 20T pulley + 8 microstep)
```

---

## 🏠 Homing konfiguracija ($22-$27)

### Default ($23=3) — pretpostavlja:

| Osa | Homing smer | Sensor pozicija |
|---|---|---|
| X | **negativni** (home na X_MIN) | levo |
| Y | **negativni** (home na Y_MIN) | front |
| Z | **pozitivni** (home na Z_MAX) | gore |
| A | n/a (continuous rotation) |  |
| B | **negativni** (home na B_MIN, Y2 tandem) | front |

### Ako ti senzor pozicije ne odgovaraju:

```
$23=mask
```

Mask bits: X(1) + Y(2) + Z(4) + A(8) + B(16)
- 0 = home na MAX (+)
- 1 = home na MIN (-)

Primeri:
- `$23=0` → sve ose home na MAX
- `$23=3` → X,Y na MIN, Z na MAX
- `$23=31` → sve ose home na MIN

### Auto-Square Y i B:

Pošto su Y i B tandem (oba sa svojim limit switch-em), homing će **automatski poravnati** ako su limit switch-evi pravilno kalibrisani.

**Procedura:**
1. `$H` → home cycle
2. Y i B se kreću dok njihovi limits ne aktiviraju
3. Ako je jedan već na limit-u, drugi nastavlja dok ne aktivira svoj
4. Result: gantry savršeno poravnat

---

## 🌐 Ethernet konfiguracija (ako koristiš)

```
$70=1                     ; Telnet ON
$71=23                    ; Telnet port (standard)
$72=80                    ; HTTP port
$73=81                    ; Websocket port

; DHCP vs Static
$300=rectabot             ; Hostname
$301=0                    ; 0 = DHCP, 1 = static, 2 = AutoIP
; Ako static ($301=1):
$302=192.168.1.100        ; IP
$303=192.168.1.1          ; Gateway
$304=255.255.255.0        ; Netmask
```

Posle restart-a (RP2350B reboot):
- Connect na `telnet rectabot.local` (mDNS, ako enabled)
- Ili `telnet 192.168.1.100` (DHCP IP, vidi router)

---

## 🎮 Test prvi axis (X)

### 1. Verify motor radi:

```
$J=G91 X1 F100        ; Jog +1mm @ 100mm/min
```

Motor se kreće 1mm desno (ili levo, zavisi od $3=31 invert).

Ako ne radi:
- **0 puls** → $2=31 nije postavljen (STEP_INVERT)
- **Konstantan ton** → $4 nije postavljen (EN inverted)
- **Pogrešan smer** → flip $3=15 (ili `$3=31` → `$3=23` za X smer)

### 2. Verify steps/mm:

```
$J=G91 X100 F500      ; Jog 100mm
```

**Measure stvarni pomeraj sa lenjirom.**

Ako stigne **102mm** umesto 100mm:
```
new_steps_per_mm = old × (100 / 102) = 320 × 0.98 = 313.7
$100=313.7
```

### 3. Verify max speed:

```
$J=G91 X100 F3000     ; Jog brzo
```

Ako motor "skip-uje":
- Smanji `$110` (max rate)
- Ili smanji `$120` (acceleration)
- Ili povećaj `$0` (step pulse width) — možda DM556 trebao više vremena

---

## 💾 Save konfiguraciju u backup

Posle što konfigurišeš, **backup** sve postavke:

```
$$ > rectabot_v1_config.txt
```

Ovaj fajl možeš da:
- Pošalješ na drugoj ploči (`$$<paste>` u serial)
- Čuvaš u repo (`Firmware/release/sample_config.txt`)
- Šaring sa kolegama (ako prodaješ ploče)

---

## 🆘 Troubleshooting

### Motor se ne kreće
- $2=31 i $4=1 postavljeni? (KRITIČNO za 74HC14D)
- DM556 DIP switches odgovaraju steps/mm formuli?
- DM556 ENABLE jumper na "always ON" ili softver kontrolisan?

### Motor radi ali skip-uje na velikoj brzini
- Smanji `$110` (max rate)
- Smanji `$120` (acceleration)
- Možda DM556 current setting suviše nizak — pogledaj DM556 SW5-7
- DM556 micro-step suviše visok (256) → koristi 8 ili 16

### Homing ne radi
- $21=1, $22=1 postavljeni?
- Limit switch-evi aktivni? Testiraj sa `?` komandom — vidi Limit Pins state
- $23 direction mask ispravan?
- Optokapler invert: probaj $5=0 ↔ $5=63

### Spindle ne reaguje
- VFD u BFA modu (analog) konfigurisan?
- $30 (max RPM) odgovara VFD config?
- VFD_EN pin na DM556 ENABLE active LOW? (open-drain 2N7002)

---

*Sledeći korak: Vidi [Quick_Start_Guide.md](../../Docs/Quick_Start_Guide.md) za prvi G-code test.*
