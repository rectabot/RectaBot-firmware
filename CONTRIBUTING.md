# Contributing to RectaBot-firmware

This is a fork of grblHAL/RP2040 with a board map for the RectaBot v1.0 hardware. Contributions to the RectaBot-specific parts are welcome here. Contributions to upstream grblHAL should go to https://github.com/grblHAL.

## What belongs in this repository

- ✅ RectaBot v1.0 board map fixes / improvements
- ✅ Future RectaBot revision board maps (v1.1, v2.0)
- ✅ Build configuration for RP2350B target
- ✅ Bug fixes specific to RectaBot integration
- ✅ Documentation for RectaBot-specific build steps and flashing

## What belongs upstream (grblHAL)

- ❌ Core motion planner changes — open PRs at https://github.com/grblHAL/core
- ❌ RP2040/RP2350 driver core changes — open PRs at https://github.com/grblHAL/RP2040
- ❌ Plugin improvements (sdcard, networking, keypad) — open PRs at the individual plugin repos
- ❌ Changes to other board maps that aren't RectaBot

Generally: if your change isn't tied to the RectaBot board map or build, it probably belongs upstream. We track upstream releases.

## How to contribute

### Bug reports

Open an issue with:
- Hardware revision (v1.0)
- Firmware build / commit hash
- grblHAL `$I` and `$$` output
- Steps to reproduce
- Expected vs actual behavior

### Pull requests

1. Fork this repository
2. Create a branch: `git checkout -b fix/board-map-comment`
3. Make your change against the RectaBot board map or RectaBot-specific files
4. Build cleanly with the Pico SDK
5. Open a PR with a clear description

## Licensing of your contribution

By submitting a pull request, you agree that your contribution will be licensed under **GPL-3.0**, matching the rest of this repository (as required by the upstream grblHAL license).

You retain copyright to your contribution; you grant the project the right to distribute it under GPL-3.0.

## Code of conduct

See [CODE_OF_CONDUCT.md](CODE_OF_CONDUCT.md). Short version: be respectful, focus on the work.

## Security disclosures

See [SECURITY.md](SECURITY.md). For grblHAL upstream issues, report to https://github.com/grblHAL.

## Questions

Open a GitHub Discussion or email **hello@rectabot.org**.
