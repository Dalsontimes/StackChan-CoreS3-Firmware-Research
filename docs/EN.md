# Technical report — PH07.103 and PH07.104D

## Scope and source baseline
StackChan CoreS3-class ESP32-S3, 16 MiB internal flash; ESP-IDF 6.1.0; Moddable SDK commit `2d54ac4308501a03f45d4fcfe33beee45ee44ac4`; local Stack-chan package 2.1.0 (exact upstream commit unavailable in copied tree). SDK and firmware were already locally modified. Patches are incremental deltas against those working snapshots, **not** a clean-upstream patch series or a reproducible complete binary build. Source links: https://github.com/stack-chan/stack-chan , https://github.com/Moddable-OpenSource/moddable , https://github.com/espressif/esp-idf .

## PH07.103 — PMIC boot recovery
PH07.102 encountered an unhandled XS exception during setup import (status 5, setup/m5stackchan-power). The problematic approach was runtime prototype capture/patching of AXP2101. PH07.103 removes preload for the StackChan CoreS3 target, exports an explicit accessor from the SDK-owned Power class, aliases axp2101-power-capture to axp2101-power-access for this target, and reads the existing PMIC instance. Board rail/expander setup is retained. An exception trace is retained in xsPlatform.c. Other target preload policies remain unchanged. Mock checks covered direct access, absent power, 74% battery reading and rail writes/continuation.
Observed: flash digest matched; existing prefix/NVS, MOD and storage preserved at install; one observed ROM boot, PSRAM test, app-ready, Wi-Fi IP assignment and management connection. USB-independent boot, long-running operation, physical battery display, audio and menu appearance were not established. This version is the local safe baseline, not factory firmware.
Host binary: 8,967,056 bytes; SHA-256 `5cad95f2d29017d7660ff4c94e03345574876550bc78af3304086b4ef7e0dc20`. Hash identifies the tested local artifact; binary is intentionally excluded.

## SD diagnosis
Initial PH07.90 result: `fat 0xffffffff fr=13 61119MiB s=55aa p=07 l=32768 b=55aa k=0 z=0 c=0 e=0`. FR_NO_FILESYSTEM. The user described prior Linux FAT32 formatting. Old z/c fields were not measured when boot-kind classification failed. FatFs check_fs and find_volume were reviewed: for ordinary MBR automatic discovery, partition start LBA is examined, not restricted to FAT32 type codes. 0x07 alone does not prove an incompatible filesystem. The user previously authorized a single PH07.91 format attempt; completion was not acknowledged. No further format was initiated in PH07.104.
GPIO configuration: SD CS4, SCK36, MISO35, MOSI37; LCD DC shares GPIO35. Existing begin/end handles handoff; hardware contention was a hypothesis, not a proven historical cause. Current SDSPI configured 4 MHz. Probe uses bounded 512-byte reads; each tested sector is read three times and compared. It parses all four MBR entries, BPB fields independently of label, validates plausible FAT32 layout, FSInfo signature and first 90 bytes of backup boot record. GPT protective entries are skipped, not parsed. There is no SD write/format API in the probe. Standard FAT mount path was not hardware write-blocked, so whole-card bitwise immutability was not proven.

## Development sequence
- 104A: code audit, corrected interpretation of type and BPB metrics.
- 104B: standalone C diagnostic, 7 synthetic scenarios with ASan/UBSan. Integrated into VFS mount; removed stale generated CMake linker option --wrap=ff_disk_ioctl from earlier format research, retained --wrap=f_mount. Normal boot but no SD call.
- 104C: one temporary root mount/close before context creation, after Wi-Fi readiness; begin/end in finally. Three lease mock tests passed. Hardware logs: sd-probe-unavailable.
- 104D: native Moddable Modules.importNow(name, namespace) returns default export by default. Change to `Modules.importNow('stackchan-sdcard', true)` to retrieve named export bootReadOnlyProbe. Three dispatch tests passed. Actual mount and close succeeded. This fixes diagnostic invocation, not the FAT filesystem itself.

## Actual hardware results
MBR primary type 0x0C, LBA 63, 125171649 sectors; partition bytes 64,087,884,288 (64.09 GB decimal). FAT32 label, signature and jump valid. 512 B sectors, 64 sectors/cluster (32 KiB), 32 reserved sectors, two FATs, 15280 sectors per FAT, root cluster 2, hidden sectors 63, FAT32 version 0. Calculated cluster count 1,955,329. FSInfo LBA 64 valid; backup VBR LBA 69 signature and first 90 bytes match. 12 reads, 0 errors, 0 mismatches, 1 volume. Boot marker sd-probe-mounted-closed. One ROM boot, PSRAM test OK, app-ready, management connected, zero recorded XS exceptions.
**Log flaw:** target printf did not render PRIu64 correctly (clusters=lu) and shifted later fields; ignore that line's fsinfo, backup and plausible printed values. Independent sector checks and actual mount marker are valid. Cluster count calculated from preceding BPB values, not from malformed format. No file I/O or long-term stability verified by these versions. PH07.105 is outside scope.
Host binary: 8,968,816 bytes; SHA-256 `3ccc6b1ead577587b9947498e164d04491bb196949f994dcba48e082f34f8580`.
Historical partition changed from 0x07/LBA32768 to 0x0C/LBA63. Previous format may have taken effect, but cannot prove this; do not infer that type or GPIO caused failure. Only the present successful mount and diagnostic call correction are established.

## Reuse and reproduction (not a flash script)
1. Obtain upstream versions and inspect the local differences. Patches 103, 104B/C/D are reference deltas; apply manually against matching code, review all hunks. 103 paths include firmware/ and sdk/ roots; 104B paths relative to SDK; 104C/D to firmware. The generated CMake correction is documented above, not an upstream source patch.
2. Keep each target's existing pin and partition configuration. Set automatic formatting off (MODDEF_FILE_FORMAT=0). Never run mkfs to diagnose a card with data.
3. Run host mocks. Port the independent parser into card init with DMA buffers, preserve LCD ownership and cleanup. Check namespace import support; run before application context once, nonfatal on failure.
4. Backup actual device prefix/NVS, MOD, storage and original host privately; verify board/flash identity, partition offsets and binaries before any flash. Local tested Host offset 0x10000, MOD 0xFA0000, storage 0xFE0000; **not universal or factory layout**. Preserve other regions. No flash binary/script supplied.
5. Capture sanitized boot markers: sd-probe-start, summary, sd-probe-mounted-closed, sd-probe-end; validate PSRAM, app-ready and connection. Roll back to separately verified baseline on failures. Don't treat diagnostic success as general release readiness.

See the subsequent I/O and speed research / 후속 입출력·속도 연구: [EN](SD-IO-EN.md) · [KO](SD-IO-KO.md).
