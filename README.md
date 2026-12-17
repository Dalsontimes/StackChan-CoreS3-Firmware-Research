# StackChan CoreS3 Firmware Research / 스택찬 펌웨어 연구

[한국어 상세 보고서](docs/KO.md) | [English technical report](docs/EN.md) | [AI agent guide](AGENTS.md) | [Machine-readable results](research.json)

Independent research on M5Stack CoreS3-class StackChan (ESP32-S3), focused on recovery from a boot-loop and mounting a 64 GB FAT32 microSD card. Observed on hardware on **2026-12-17 (KST)**.

| Version | Role | Verified outcome |
|---|---|---|
| PH07.103 | Latest safe baseline (local designation) | PMIC initialization recovered; one observed boot, PSRAM, app-ready and management connection |
| PH07.104D | SD research candidate, not promoted to safe baseline | FAT32 mount + close; 12 sector reads, zero errors, zero mismatches |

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
