# StackChan CoreS3 Firmware Research / 스택찬 펌웨어 연구

[한국어 상세 보고서](docs/KO.md) | [English technical report](docs/EN.md) | [AI agent guide](AGENTS.md) | [Machine-readable results](research.json)

Independent research on M5Stack CoreS3-class StackChan (ESP32-S3), focused on recovery from a boot-loop and mounting a 64 GB FAT32 microSD card. Observed on hardware on **2026-12-17 (KST)**.

| Version | Role | Verified outcome |
|---|---|---|
| PH07.103 | Latest safe baseline (local designation) | PMIC initialization recovered; one observed boot, PSRAM, app-ready and management connection |
| PH07.104D | SD research candidate, not promoted to safe baseline | FAT32 mount + close; 12 sector reads, zero errors, zero mismatches |
| PH07.105 | File I/O research success (4 MHz configured) | 128 KiB exact readback and remount |
| PH07.106A | 25 MHz experiment | Card initialization failed; no speed result |

**Not a complete flashable firmware distribution.** This repository publishes selective source patches, standalone diagnostics, mock tests, sanitized hardware evidence, and implementation/reproduction notes. Patches are relative to intermediate local development snapshots, not guaranteed to apply to clean upstream checkout. See the reports and AGENTS.md before reuse. No credentials, full dumps, configured MOD, firmware binaries or private logs are included.

## Quick test (macOS/Linux)
```sh
cc -std=c11 -Wall -Wextra -Werror sd-probe/test-probe.c -o /tmp/hani-sd-test
/tmp/hani-sd-test
node tests/test-boot-probe.mjs
node tests/test-namespace.mjs
node tests/test-power.mjs examples/power/setup-target.js
```
These are host-side mock tests, not hardware certification. No SD or flash writes. For hardware reproduction see docs/EN.md. License details in LICENSES/README.md.

## SD I/O and clock research
[한국어](docs/SD-IO-KO.md) · [English](docs/SD-IO-EN.md)

Run `node tests/test-file-io.mjs` and `node tests/test-speed.mjs` for additional host mocks.

## Speech playback / 음성 재생 안정화

[한국어 연구 결과](audio-research/README.md) · [English implementation and source patches](audio-research/IMPLEMENTATION.md) · [Machine-readable R25 results](audio-research/results-r25.json)
