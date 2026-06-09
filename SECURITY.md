# Security and Safety Policy

This is the grblHAL firmware fork for the RectaBot v1.0 controller. A security or safety issue here can mean uncommanded motion, spindle activation, or loss of E-Stop response. Please report responsibly.

## What counts as a security/safety issue

- Uncommanded motion or spindle activation during MCU reset, alarm, or fault
- Loss of E-Stop response or delayed E-Stop handling
- Buffer overflows or memory corruption that could cause undefined behavior during a job
- Network stack issues (Ethernet) that could be exploited remotely
- Issues that bypass the input isolation barrier in firmware logic

## How to report

**Email:** `security@rectabot.org`

Include:
- A clear description of the issue
- Steps to reproduce
- Firmware build / commit hash
- grblHAL `$I` output
- Hardware revision (v1.0)
- Your assessment of severity

Please **DO NOT** open a public GitHub issue for safety-critical issues until we have agreed on disclosure.

## What to expect

- **Acknowledgment:** within 7 days
- **Initial assessment:** within 14 days
- **Fix or mitigation:** depends on severity
- **Public disclosure:** coordinated with you; credit given unless you prefer otherwise

## Scope

This policy covers RectaBot-specific board map, build configuration, and integration code in this repository.

## Out of scope

- Issues in upstream grblHAL core, RP2040 driver, or plugins — report to https://github.com/grblHAL
- Issues in the Pico SDK — report to https://github.com/raspberrypi/pico-sdk
- Issues in the WIZnet ioLibrary — report to https://github.com/Wiznet/ioLibrary_Driver
- Hardware safety issues with the RectaBot board itself — report at https://github.com/rectabot/RectaBot/security

---

For non-security contact, see `CONTRIBUTING.md` or email **hello@rectabot.org**.
