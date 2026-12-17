# PH07.104 — StackChan CoreS3 64GB FAT32 SD 마운트 성공 연구 기록

- 기록일: 2026-12-17 (KST)
- 대상: StackChan / ESP32-S3 / M5Stack CoreS3 계열, ESP-IDF 6.1, Moddable SDK
- 결과: PH07.104D에서 실제 카드 FAT32 마운트 및 해제 성공. 공식 최신 안전판은 PH07.103 유지.
- 범위: 읽기 전용 진단 코드 및 마운트 확인. 파일 읽기·쓰기, 장기 안정성, 재부팅 반복 검증은 미완료.

## 1. 최초 실패와 안전 원칙

PH07.90의 저장된 진단: `fat 0xffffffff fr=13 61119MiB s=55aa p=07 l=32768 b=55aa k=0 z=0 c=0 e=0`. FR_NO_FILESYSTEM(13). 물리 섹터 접근과 MBR/VBR 서명은 확인되었으나 FAT 인식 실패. z/c=0은 구 진단기가 bootKind 인식 뒤에만 BPB를 읽는 탓에 미측정된 값이며 실제 섹터·클러스터 크기가 0이라는 증거가 아니다. 사용자는 기존 64GB 카드를 Linux에서 FAT32로 포맷했다고 설명했다.

PH07.91에서 사용자 허락을 받아 포맷 명령을 한 차례 발송했으나 완료 응답은 확보하지 못했다. 이후 진단 과정에서는 추가 포맷을 금지하고 MODDEF_FILE_FORMAT=0을 유지했다. 최초 출고 백업 및 PH07.103 최신 안전판을 변경하지 않았다.

## 2. 코드 수준 분석

- ESP-IDF FatFs ff.c의 check_fs()는 점프 바이트, 부트 서명, FAT32 문자열 및 일부 BPB 조건을 확인한다. find_volume()의 일반 MBR 자동 탐색은 시작 LBA를 읽어 검사하며 파티션 유형 0x07 자체를 이유로 FAT32를 배제하지 않는다. 실제 BPB 구조와 마운트 판정은 별개다.
- CoreS3 SD SPI: CS=GPIO4, SCK=GPIO36, MISO=GPIO35, MOSI=GPIO37. GPIO35는 LCD DC와 공유. 기존 begin/end에서 LCD 전송 정리·CS 비활성화·MISO 전환 및 LCD 핀 복구. SPI 공유는 조사 대상이었으나 과거 실패 원인으로 확정되지 않았다.
- 64GB 용량 자체만으로 실패했다고 단정할 수 없다.

## 3. 단계별 개발·검증 이력

| 단계 | 수정 및 결과 |
|---|---|
| PH07.103 | 전원 초기화 부팅 복구, 안전판 지정. Wi-Fi 및 관리 통신 정상. |
| PH07.104A | 실제 FatFs 소스와 구 진단 코드 검토. MBR 유형 가설 및 z/c 해석 정정. |
| PH07.104B | 512B 섹터 3회 비교, 4개 MBR 항목, BPB 원본, FSInfo, 백업 VBR 검증 C 분석기 작성. ASan/UBSan 모의 시험 7종 통과. 이전 포맷 실험의 생성 CMakeLists.txt에 남은 --wrap=ff_disk_ioctl 제거; --wrap=f_mount 유지. 빌드·설치·정상 부팅 성공, SD 진단 호출은 없었음. |
| PH07.104C | Wi-Fi 준비 후 context 생성 전 1회 bootReadOnlyProbe() 호출 추가. 임시 root를 열고 닫으며 finally에서 LCD 복구. 정상/마운트 실패/닫기 실패 모의 시험 3종 통과. 실기 정상 부팅했으나 sd-probe-unavailable. |
| PH07.104D | SDK modules.c의 xs_modules_importNow()를 확인해 기본 호출이 XS_IMPORT_DEFAULT임을 발견. Modules.importNow('stackchan-sdcard', true)로 namespace 가져오기 수정. 정상 호출/실패 비치명 처리/모듈 부재 모의 시험 3종 통과. 실기에서 SD 마운트 및 해제 성공. |

## 4. 결정적 소스 변경

```ts
// PH07.104C: 기본 내보내기만 반환하여 진단 함수가 보이지 않음
Modules.importNow('stackchan-sdcard')
// PH07.104D: 이름 있는 내보내기 함수까지 포함
Modules.importNow('stackchan-sdcard', true)
```

SD 임시 마운트 경로: begin() → openSDRoot() → root.close() → finally end(). 메인 부팅 경로는 Wi-Fi 준비 직후 검사하고 오류를 잡아 앱 실행을 이어간다. 원격 메뉴 권한을 추가하지 않았다. 이 수정은 자동 진단 실행을 해결한 것이며, FAT32 자체를 고치는 패치는 아니다.

## 5. PH07.104D 실제 측정

| 항목 | 결과 |
|---|---|
| MBR | 첫 파티션 type 0x0C, LBA 63, 125171649 sectors |
| 파티션 바이트 수 | 64,087,884,288 (약 64.09 GB, 약 59.69 GiB; 계산값) |
| FAT32 부트 섹터 | 서명·점프·FAT32 문자열 정상, exFAT 아님 |
| BPB | 512 B/sector, 64 sectors/cluster = 32 KiB, reserved=32, FAT 2개, root entries=0, FAT16 size=0, FAT32 revision=0 |
| FAT32 영역 | 각 15280 sectors, root cluster=2, hidden=63 |
| 데이터 클러스터 | 1,955,329 (BPB로 계산) |
| FSInfo | LBA 64, 서명 정상 |
| 백업 부트 섹터 | LBA 69, 서명 정상, 첫 90바이트 일치 |
| 반복 읽기 | 12회, 오류 0, 불일치 0, 볼륨 1 |
| 마운트 및 해제 | sd-probe-mounted-closed |
| 부팅 | ROM 부팅 1회, PSRAM 검사 통과, app-ready, 원격 관리 연결 정상, XS 예외 0 |

실측 로그는 evidence/PH07.104D/boot.json에 보존. BPB 로그의 clusters=lu 및 뒤 필드 밀림은 대상 printf의 64비트 출력 호환 오류로 판단된다. 해당 줄의 fsinfo=0, backup=1955329, plausible=0은 신뢰하지 않는다. 별도 FSInfo/backup 검사 성공과 실제 mounted-closed 마커로 판단한다. 출력은 후속 후보에서 수정할 것.

## 6. 성공 원인과 불확실성

이전에는 type 0x07 / LBA 32768 / FR_NO_FILESYSTEM, 현재는 type 0x0C / LBA 63 / FAT32 마운트 성공. 과거 포맷 명령이 반영되었을 가능성이 있으나 완료 응답이 없어 원인을 확정하지 않는다. 이번에 입증된 것은 현재 파티션·BPB가 정상으로 읽히며 마운트가 된다는 사실과 namespace 수정으로 자동 호출이 성공했다는 사실이다. 0x07 자체가 장애였거나 GPIO35 충돌을 해결했다는 결론은 내리지 않는다.

## 7. 재현 및 복구 기준

1. PH07.103 최신 안전판과 후보 바이너리 해시, 파티션 레이아웃 확인.
2. 백업 및 설치 전 검증: 내부 prefix/NVS, MOD, storage 및 기존 Host. 설치는 Host 영역 0x10000만 교체하고 보존 영역 재검증.
3. SD 자동 포맷 비활성화 및 이전 포맷 요청 대기 파일 없음 확인.
4. 부팅 USB 로그의 sd-probe-start, [PH104B SD] summary, sd-probe-mounted-closed, sd-probe-end 확인. PSRAM/app-ready/관리 연결/예외 카운트 확인.
5. 실패 시 기존 검증판으로 복귀. 공식 안전판 승격은 별도 검증 후 결정.

## 8. 남은 과제

- 출력 포맷 정정, 자동 부팅 진단 제거 또는 명시적 실행 방식으로 전환 검토.
- 파일 목록 및 기존 파일 읽기, 체크섬 비교, 반복 마운트/해제와 LCD·Wi-Fi·음성 동시 안정성.
- SD 쓰기·삭제·포맷은 별도 승인 및 백업 후에만 시험.
- 이번 진단 자체에는 쓰기 API를 추가하지 않았으며 자동 포맷은 비활성화했다. 단, 일반 FAT 마운트 경로 전체에 하드웨어 쓰기 차단을 적용한 것은 아니므로 카드 전체 불변을 입증한 것은 아니다.
- 원본 실기 USB 로그와 내부 플래시 백업에는 민감 정보가 포함될 수 있으므로 외부 공개하지 않는다. 이 기록에는 선별된 SD·부팅 정보만 보존한다.

## 9. 공개 저장소 이용 방법
이 저장소는 완전한 펌웨어가 아니라 수정 패치·독립 진단기·모의 시험·선별 증거를 공개한다. Stack-chan 로컬 패키지 2.1.0(정확한 원본 커밋 미확인), Moddable SDK 2d54ac4308501a03f45d4fcfe33beee45ee44ac4, ESP-IDF 6.1.0. 기존 수정 작업본을 기준으로 한 단계별 차이이므로 순정 upstream에 바로 적용된다고 보장하지 않는다. PH07.103 패치는 firmware/와 sdk/ 기준, 104B는 SDK 기준, 104C/D는 firmware 기준이다. 실제 장치 레이아웃 확인 없이 주소를 그대로 사용하지 말 것. 원본 바이너리·설정·MOD·개인 로그는 제외했다. README의 모의 시험을 먼저 실행하고 AGENTS.md 및 research.json을 읽을 것.

See the subsequent I/O and speed research / 후속 입출력·속도 연구: [EN](SD-IO-EN.md) · [KO](SD-IO-KO.md).
