# StackChan audio: R21–R25 implementation and reproduction

This is an **as-tested research snapshot**, not release firmware or a patch guaranteed to apply to clean upstream. Use [results-r25.json](results-r25.json) for the anonymized hardware summary and [README.md](README.md) for the Korean report.

## Decision record

- **Control:** 8.44 s of 24 kHz mono PCM through the same embedded output driver, without WebSocket, Opus or the ChatAudioIO shared buffer, sounded clean to the owner. The owner heard severe crackle on streamed XiaoZhi, worse on the restored stock firmware than on the HANI build. Mac-mediated HANI output was more tolerable. These are listening observations, not synchronized lab measurements.
- **Not sufficient:** turning off automatic expressions alone did not materially help. R08 reduced a broader set of visual updates, improving listening but leaving periodic gaps. R09 removed the PCM notification threshold, making listening worse. Priority tuning and the 16/24 kHz anecdote are leads, not a proven explanation: actual output was 24 kHz / 60 ms and sampled Opus decode maxima remained below the packet duration. These times do not include every scheduling or network wait.
- **R21:** distinguish “producer queue consumed” from “speaker finished.” At ordinary synchronous callback EOF, zero-pad only the unused suffix of the already-scaled staging block, then use TX DMA completion counters with a deadline. Keep explicit stop/disconnect behavior distinct.
- **R22–R23:** move synchronous 24 kHz mono PCM output to a single-producer/single-consumer FIFO in PSRAM (40 × 2048 bytes = 80 KiB). A dedicated FreeRTOS writer at priority 7 decouples I2S from the UI/XS callback. Publish the write index after copying (release); consume after acquire. Avoid new allocation per block. R22 used 14 blocks or 650 ms as a startup policy; R23/R25 used 39 blocks (~1.664 s at 48,000 B/s), elapsed 2.15 s after the first available block, or normal end-of-turn, whichever first permits start. This is a measured trade-off, **not** a universal tuning recommendation.
- **R24–R25:** optional pitch-preserving tempo adaptation after decoding exactly 1440 PCM16 samples (24 kHz × 60 ms), keeping output clock at 24 kHz. The waveform search and 10 ms crossfade reuse the previous timing error. Allocate capacity for 1920 samples (1440 + 480). Report the actual decoded length to consumers. Read output-only speed at decoder open from NVS (namespace `hani-studio`, key `xz-speed`, integer 85–100; fallback 93); 100 bypasses stretching. Reconnect the session to apply a new setting. 0.9302× is the captured test setting, not a claim about the owner's later preference. This logic does not change the 16 kHz microphone encoder.

## Apply and verify

Run host tests first:

```sh
cd audio-research
sh verify.sh
```

The FIFO mock checks order and source-buffer reuse across 2,049 blocks; tempo tests cover 176 speed/signal combinations with ASan/UBSan. These are not device tests. An exact patch round trip was separately verified against the two local preimages; no upstream clean-tree build is claimed.

Use the appropriate project root for each patch. Copy [tempo25.h](tempo25.h) next to the patched decoder before compiling. Keep your existing host archive/config, ESP-IDF (v6.1 in the research lab) and Moddable/XS toolchain aligned. If either preimage differs, review/adapt the diff manually. Never force a patch into an unknown source tree.

| Patch | Project root | Original file SHA-256 |
|---|---|---|
| [01 Output driver](patches/01-moddable-audio-output.patch) | Moddable SDK | `81bdba8bf773854379f1b8acf9efca329c825cea581a4c708a998c8da7dead37` |
| [02 Native Opus adapter](patches/02-stackchan-opus-output.patch) | StackChan firmware source | `5071790e68d2005137cae6291a93a370dcfef1300c9c12e1b893ee73baeaac7a` |

Example: `git -C "$MODDABLE" apply --check /absolute/path/01-moddable-audio-output.patch`; likewise for the firmware root with patch 02. Review the changes before running `git apply` without `--check`. Preserve existing driver/codec pin setup. The deployed private build also had earlier host/worker/MOD changes; the focused patches do not include the Studio, gateway, full SDK, device configs, or build images.

## On-device validation and guardrails

1. Verify the board and current source/build identity. Retain a private verified recovery image and a reversible path. Ask before touching flash. An `app-ready` marker does not verify the panel.
2. Check live negotiation and real loaded driver (`embedded:io/audio/out`, not `pins/audioout`). Hold gain, power, network and the speech sample constant. Use local PCM, short streamed replies, and ≥40 s replies. Test first/last syllables, reconnect, and mic recovery.
3. Log producer gap, queue depth/initial-fill delay, decoder absolute duration, I2S requested/accepted bytes and TX completions separately. `queued == sent` in this patch means the pump advanced through those blocks, not that a write error is impossible. `max_write_gap_us` is an interval between write completions, not the duration of audible silence. Read `short`, `timeout` and `errors` alongside queue and tail counters. Interpret the older percentage-based Opus load metric cautiously after increasing output capacity for tempo processing.
4. Four R25 replies observed. Three had no write interval >256 ms; one reached 1.136 s around output block 183. The 42.05 s reply's maximum was 47.211 ms. The device reported completion of all four tails. Do not generalize to all responses or say “all crackle fixed.” The owner heard a substantial improvement, including HANI, but there is no paired HANI numerical capture.
5. Known research limitations before production use: bound pump shutdown even if the task stalls; preserve earlier failure flags when padding succeeds; define policy for partial I2S writes and FIFO-full without replaying accepted bytes. Re-verify task priority/peripheral behavior on the exact board. Also measure microphone reopen latency after drain; do not assume STT is fixed or make unrelated changes to HANI memory or characters.

## 한국어 이식 요약

1. 정상 종료에서 PCM 링의 소비 완료와 DMA의 실제 출력 완료를 분리한다. 마지막 블록의 빈 부분만 0으로 채워 출력하고, DMA 완료를 제한 시간까지 기다린다.
2. 동기 PCM을 80 KiB PSRAM 큐로 넘기고 전용 작업에서 I2S에 공급한다. 시작 문턱과 기다림 상한은 연속성과 응답 지연의 절충이다. 큐 깊이와 실제 쓰기 오류는 따로 기록한다.
3. 말속도 조정은 선택 사항이며 24 kHz **답변**에만 적용된다. 마이크나 I2S 클록을 배속에 맞춰 바꾸지 않는다. 샤오지 응답 중간의 긴 공급 공백이 4회 중 1회 남았다.
4. 패치는 검증된 로컬 소스 기준이다. 바로 플래시할 수 있는 펌웨어가 아니며, 원본 해시와 복구 수단부터 확인한다.

## Licensing

Patch 01 modifies Moddable Tech's LGPL-3.0-or-later driver. Patch 02 modifies Shinya Ishikawa's Apache-2.0 adapter. Keep upstream headers and applicable terms; see [repo licensing notes](../LICENSES/README.md). Standalone research notes, mocks and helpers follow the repository's Apache-2.0 license. No credentials, user voice, raw serial logs, binaries or dumps are included.
