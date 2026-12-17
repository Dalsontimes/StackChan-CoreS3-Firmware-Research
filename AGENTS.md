# AI agent instructions / AI 개발 에이전트용
1. Read research.json, docs/EN.md (or KO.md), then evidence. Treat measured, derived, hypothesized, and pending as distinct. Do not claim successful file I/O for PH07.104D, large-file certification, 25 MHz success, or full firmware reproducibility.
2. PH07.103 = safe baseline; PH07.104D = experimentally successful FAT32 mount candidate. Do not promote or automatically flash. PH07.105 = bounded file I/O success at configured 4 MHz; PH07.106A = failed 25 MHz initialization; see docs/SD-IO-EN.md.
3. Read patches in order. The prior working tree contained modifications not included here; reconstruct/adapt manually. Preserve license notices. Do not invent missing prerequisites or report a clean upstream build.
4. The C probe has no write/format API. Keep automatic formatting disabled; do not add write or erase operations without explicit approval.
5. Key fixes: PMIC accessor instead of runtime prototype mutation; GPIO35 LCD/SD ownership; namespace import (second argument true); remove stale --wrap=ff_disk_ioctl but keep --wrap=f_mount.
6. Use 12 reads/zero errors/zero mismatches and actual mounted-closed marker as evidence; do not interpret malformed PRIu64 trailing values. Prior format completion unknown.
7. Run host mocks first. Real hardware tests require safe backups, board-specific layout, physical verification, and rollback plan.
8. Never publish Wi-Fi credentials, configured MOD, private dumps, full raw boot logs, or internal paths. No binary is included.
