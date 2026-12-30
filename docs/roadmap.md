# 12개월(52주) 임베디드 Edge Vision AI + Cortex-M4 실시간 제어 마스터 로드맵

> **프로젝트 주제:** 「오프라인 실시간 지능형 비전 감시·제어 시스템 (Edge Vision AI + MCU 연동)」
> **세부 시나리오:** 산업·로봇 작업 구역 실시간 안전 감시 및 능동 인터락 제어 시스템 (`Jetson Orin Nano Super` + `STM32 NUCLEO-F446RE`)
> **설계 기준:** 컴퓨터공학 3학년 학사 신입 취업 타깃 (임베디드 SW · 온디바이스 AI · 로보틱스/자동화 장비)

---

# [Part 1] 채용 공고 필터링 매트릭스 & 기존 초안 삭제 목록 (Cut List)

## 1.1 채용 공고 요구사항 3단계 필터링 매트릭스 (의사결정 1 & 4 결론)

| 채용 공고 요구사항 (실제 공고 원문 기준) | 출처 공고군 | 판정 등급 | 엔지니어링·채용 관점 판정 근거 및 반영 범위 |
| :--- | :---: | :---: | :--- |
| **C / Modern C++ (C++17) 개발** | 2, 4 (전 직군 공통) | **반드시 프로젝트에 통합** | 전 기업군 공통 1순위 필수 역량. Lock-Free 3스레드 파이프라인, 비동기 추론 래퍼, 바이너리 패킷 파서 전체를 순수 C++17(MCU는 C11)로 직접 구현해 증명. |
| **Ubuntu / Embedded Linux 개발 환경 및 시스템 SW** | 1, 3, 4 | **반드시 프로젝트에 통합** | 42dot(41%)·레인보우로보틱스 등 최다 빈도 필수 역량. `V4L2`/`NVMM`, `termios`+`epoll`, 코어 친화도(`pthread_setaffinity_np`), `systemd` 이중 Watchdog(`sd_notify` + `/dev/watchdog`), `perf` 프로파일링으로 통합. |
| **NVIDIA Jetson 및 JetPack** | 4 (우대 핵심) | **반드시 프로젝트에 통합** | 공고에 직접 명시된 업계 표준 "공용 화폐". `Jetson Orin Nano Super` + 안정 버전인 **`JetPack 6.2.3`(CUDA 12.6, TensorRT 10.3)**을 주력 타겟으로 확정해 호환성 함정 없이 완주. |
| **STM32CubeIDE / HAL 및 FreeRTOS 펌웨어** | 3, 4 | **반드시 프로젝트에 통합** | 임베디드·로봇 공고 서류 통과 핵심 축. `NUCLEO-F446RE`에서 바이트 폴링 대신 **`HAL_UARTEx_ReceiveToIdle_DMA` Circular DMA**와 **FreeRTOS 3태스크 + `IWDG`** 구조로 실무 수준 구현. |
| **UART · I2C 통신 및 모터 · 센서(IMU) 연동** | 1, 2, 3, 4 | **반드시 프로젝트에 통합** | Linux↔STM32 고속 **UART**(`CRC-16/CCITT-FALSE`, `Seq/ACK`, `Heartbeat`, `Failsafe FSM`) + STM32↔**I2C IMU 센서**(충격·전도 감지 인터락) + **TIM PWM 2축 서보/경보기 제어**로 물리 제어 루프 완결. |
| **Python 기반 테스트 자동화 · 데이터 분석 · 시각화** | 1, 3 | **반드시 프로젝트에 통합** | 화려한 웹 UI가 아니라 ① ONNX/INT8 정합성 자동 검증, ② `pytest`+`pyserial` UART 장애 주입(Fault Injection) 자동화 하네스, ③ 24h Soak Test CSV → p50/p95/p99·열평형 리포트 자동 생성기 및 경량 PyQt6 진단 모니터(1주 타임박스)로 통합. |
| **회로도(도면) 해석 및 로직 분석기 기반 HW/SW 디버깅** | 2, 3, 4 | **반드시 프로젝트에 통합** | PCB 제작이 아니라 `NUCLEO-F446RE` 회로도(UM1724 솔더브리지·핀맵)·3.3V 레벨 해석 및 **저가 USB 로직 분석기(PulseView)**로 UART IDLE 인터럽트·Failsafe 정지 지연(ms) 파형을 실측 캡처해 증명. |
| **SIL / HIL 검증 (기초 아키텍처)** | 4 | **반드시 프로젝트에 통합** | Phase 1에서 `socat` 가상 PTY 기반 **SIL 에뮬레이터**, Phase 2/4에서 Python→USB-TTL→실물 STM32 단선·CRC 오염을 주입하는 **경량 HIL 자동 회귀 테스트**로 본질 구현. |
| **ROS 2 및 DDS / QoS** | 4 | **선택적 학습/개념 방어** | **코어는 순수 C++17 독립 데몬으로 완성**하고, 38~39주차(2주 타임박스)에 상태/탐지 결과를 발행하는 **얇은 ROS 2 어댑터 노드 & QoS 지연 비교 실험**만 얹어 서류 필터와 면접을 동시 방어. |
| **SPI · CAN 통신** | 2, 4 | **선택적 학습/개념 방어** | 메인 통신은 UART/I2C로 완주하되, 전장·로봇 단골 면접 주제인 **CAN 2.0B**는 13주차에 `NUCLEO-F446RE` 내장 **bxCAN Loopback 모드**로 ID 중재·필터링 1회 실습 및 타이밍 이론 방어로 커버. |
| **Linux Kernel · Device Driver · BSP · Yocto · PREEMPT_RT** | 4 | **선택적 학습/개념 방어** | 커스텀 커널 드라이버(`insmod`) 제작과 `PREEMPT_RT` 패치는 일정 폭발을 유발하므로 제외. 대신 유저스페이스-커널 경계(`V4L2 ioctl`, `DMA-BUF`, `Device Tree` 핀먹스 점검, `SCHED_FIFO`+코어 피닝 지터 실측)로 실무 역량을 증명하고, Yocto는 4분기 선택 트랙으로만 제한. |
| **FPGA 설계·검증 및 HDL (Verilog / VHDL)** | 2 | **12개월 범위 밖(과감히 제외)** | 전자공학 디지털 ASIC/FPGA 설계 전문 직군 영역. C++ 시스템·온디바이스 AI 포트폴리오와 분절되며 수개월이 소모됨. |
| **PCB 설계 도구 (KiCad / Altium / EasyEDA) 및 커스텀 PCB Bring-up** | 2, 3 | **12개월 범위 밖(과감히 제외)** | HW 회로 설계 직무 영역. 공식 DevKit(`Jetson Orin Nano Super` + `NUCLEO-F446RE`)와 모듈 배선·회로도 판독으로 대체. |
| **BLDC · PMSM · FOC 심화 및 다관절 로봇 기구학/동역학** | 4 | **12개월 범위 밖(과감히 제외)** | 모션·모터 제어 연구직은 석/박사 필수 영역. 액추에이터는 PWM 서보 팬-틸트 위치/속도 제한 제어로 단순화. |
| **EtherCAT · CANopen 다축 제어 / `ros2_control` · MoveIt2 · Gazebo** | 4 | **12개월 범위 밖(과감히 제외)** | 산업용 다축 서보 드라이브 및 매니퓰레이터 플래닝 특화 영역으로 본 프로젝트의 Edge Vision C++ 초점을 흐림. |
| **ESP-IDF · BLE · 저전력 배터리 웨어러블 / 우주 방사선 · 의료기기 인증 규격** | 2, 3, 4 | **12개월 범위 밖(과감히 제외)** | 이종 MCU(ESP32) 분산 및 특수 도메인 경력직 영역. 인증 문서 암기 대신 CRC-16·Heartbeat·이중 Watchdog이라는 기능안전의 SW 공학 원리로 대체. |

---

## 1.2 기존 18개월 초안 삭제·축소 목록 (Cut List)

| 삭제 / 축소 대상 (기존 초안) | 왜 문제인가 (실패 원인 및 낮은 취업 ROI) | 무엇으로 대체하는가 (52주 재설계안) |
| :--- | :--- | :--- |
| **1. 임베디드 보드·MCU 9개월 차(37주차) 지연 도입** | x86 VMware에서 8개월간 짠 OpenCV·CPU 추론 코드는 실제 ARM SoC 진입 시 CSI/V4L2 포맷, NVMM 스트라이드·캐시 동기화, 8GB 공유 메모리 OOM, UART Device Tree 이슈로 절반 이상 재작성하게 되어 후반부 일정이 붕괴됨. | **`NUCLEO-F446RE` 9주차 조기 투입**, **`Jetson Orin Nano Super` 17주차 투입**(전체 기간의 70%인 36주를 실제 타겟 HW 위에서 개발·계측). |
| **2. MobileNetV3 + CIFAR-10 분류 학습 (기존 3주차)** | 32×32 저해상도 이미지 분류는 현업 비전 제어의 핵심 병목인 **고해상도 전처리(Letterbox)와 후처리(Sigmoid/DFL/NMS 및 ROI 좌표 역변환)**가 전혀 없어 포트폴리오 가치가 전무함. | 3~8주차는 순수 C++17 Lock-Free 동시성·시리얼 프로토콜에 집중하고, 모델은 14주차에 **사전학습 YOLOv8n(640×640 Static) 산업 안전 탐지 파인튜닝(2주 상한)**으로 직행. |
| **3. PC용 ONNX Runtime C++ 앱에 4개월(5~8개월) 소비** | 가속기 없는 x86 CPU 위에서 돌아가는 데스크톱 C++ 앱에 4개월을 쓰는 것은 타겟 배포·양자화·프로파일링을 보는 채용 기준 대비 시간 낭비임. | x86 ONNX Runtime C++는 **16주차 기준선(Baseline) 통합 검증 딱 1주**로 압축하고, 17주차부터 즉시 **Jetson `TensorRT 10.3 C++ (enqueueV3)`**로 진입. |
| **4. OpenCV `cv::VideoCapture` + CPU `resize`/`cvtColor` 장기 의존** | 커널 내부 큐잉 지연과 프레임당 수 MB의 숨은 CPU `memcpy`가 누적되어 30 FPS 실시간 제어가 불가능하며 면접에서 "입문 수준"으로 판정됨. | `VideoCapture`는 병목 대조군(Baseline)으로만 측정하고, **V4L2 MMAP/DMA-BUF** 원리 실습 후 **GStreamer `NVMM`(`NvBufSurface`) + Tegra VIC(`NvBufSurfTransform`) Zero-Copy**로 전환. |
| **5. SQLite 이벤트 로그 DB 연동 (기존 14~18개월)** | 임베디드 플래시(NVMe/SD)에 SQLite 트랜잭션(`fsync`)을 실시간 수행하면 커널 I/O 블로킹 스파이크가 발생해 추론·제어 스레드의 **p99 지연시간을 오염**시킴. | 실시간 스레드와 분리된 **Lock-Free 비동기 메모리 링 로거 + Log-rotated 바이너리/CSV 덤프** 및 오프라인 **Python 분석/시각화 리포터**로 대체. |
| **6. 후반부 1회성 단순 UART 텍스트 연동** | 개행 문자 기반 텍스트(`printf`/`scanf`)와 블로킹 `read()`, MCU 바이트 인터럽트는 패킷 분할·노이즈·단선 시 프레임 밀림과 액추에이터 오동작을 일으켜 펌웨어 면접 방어 불가. | 6~12주차에 **Linux `termios` Raw+`epoll` ↔ STM32 `ReceiveToIdle_DMA` + FreeRTOS + CRC-16(`0x29B1`) + Seq/ACK/Heartbeat + Failsafe FSM + `IWDG`**를 선행 완성. |
| **7. "평균 4.6 → 25~30 FPS" 단일 지표 및 막판 몰아치기 최적화** | 실시간 제어 시스템에서 평균 FPS만 높고 테일 지연(p99)이 튀면 불합격이며, 14개월 차에 프로파일링을 시작하면 구조적 병목을 고칠 수 없음. | **5주차부터 `CLOCK_MONOTONIC` E2E p50/p95/p99 상시 계측**, 20~22주차 Polygraphy/INT8 정합성, 24주차 `nsys`, 33주차 `perf` FlameGraph로 단계마다 즉시 병목 격리. |

---

# [Part 2] 최적 하드웨어·소프트웨어 아키텍처 최종 확정안

## 2.1 엣지 보드 최종 확정, 도입 주차 및 200만 원 예산 배분안 (의사결정 2 결론)

1. **1순위 주력 보드 확정 (17주차 투입):** **`NVIDIA Jetson Orin Nano Super Developer Kit (8GB)`**
   - **고정 OS/SDK 베이스라인:** **`JetPack 6.2.3` (L4T 36.5.2, Ubuntu 22.04, CUDA 12.6.10, TensorRT 10.3.0, VPI 3.2)**
   - **필수 통제 사항:**
     1. 초반 `JetPack 7.2.x`(CUDA 13.2, TRT 11.4) 진입 금지: 컨테이너 `Error 801`, PyTorch `sm_87` NaN, OpenCV 빌드 깨짐, TRT 11 `kINT8`/`IInt8Calibrator` 삭제로 일정 지연 위험이 실증됨 → **`JetPack 6.2.3`으로 40주차 v1.0까지 완주**.
     2. **NVENC(HW 비디오 인코더) 미탑재:** 벤치마크 측정 경로와 이벤트 전후 비동기 스냅샷 저장 경로를 분리해 CPU `x264` 인코딩 부하 오염 차단.
     3. **UART Device Tree 선검증:** 17주차 설치 당일 40-pin 헤더 UART TX-RX 루프백 테스트 최우선 수행.
2. **2순위 보드 / 4분기(41~44주) 선택적 확장 트랙:**
   - **옵션 A (전장·로보틱스 심화 — 추가 ~12만 원):** 보조 NVMe SSD에 `JetPack 7.2.2` + `nvidia-modelopt` Q/DQ + `TensorRT 11.4 (--stronglyTyped)` 마이그레이션 및 공식 OE4T Yocto(`meta-tegra`) 빌드 검증.
   - **옵션 B (국산 AI 반도체 차별화 — 추가 ~68만 원):** `Raspberry Pi 5 (8GB) + Sixfab AI HAT+ (DEEPX DX-M1M, 25 TOPS)` 도입 후 `DX-AllSuite v2.5.1` (`dxrt::InferenceEngine::RunAsync`) 포팅 및 GPU vs NPU 전성비(FPS/W)·지연시간 비교 벤치마크 완성.
   - **영구 배제:** `Orange Pi 5 Plus (RK3588) + DEEPX DX-M1` (벤더 커널 6.1.43 종속·공식 Yocto 미검증·CSI 파편화).

### 하드웨어 예산 배분표 (총예산 200만 원 이내)

| 구분 | 도입 주차 | 품목 및 세부 규격 | 기준 단가 (VAT 포함, 2026.12 기준) | 비고 |
| :--- | :---: | :--- | :---: | :--- |
| **MCU & 물리 제어 부품** | **8주차 발주**<br>(9주차 투입) | `NUCLEO-F446RE` (STM32F446RET6, Cortex-M4 180MHz) | 33,891원 | 디바이스마트 정품 기준 |
| | | `CP2102` USB-to-TTL 브리지 (3.3V 로직 호환) | 2,750원 | Linux VM ↔ STM32 직결 및 HIL 테스트용 |
| | | 8채널 USB 로직 분석기(PulseView 호환) + I2C IMU 센서(MPU6050/ICM-20948) + 2축 팬-틸트 서보 브래킷(외부 5V 어댑터 분리) + 경보 LED/부저/E-Stop 버튼/배선재 | 약 80,000 ~ 120,000원<br>`[세부 단가 직접 확인 필요]` | 서보 모터 전원은 반드시 MCU/Jetson 로직 전원과 분리(공통 GND만 연결) |
| **1순위 주력 Edge AI 풀세트** | **16주차 발주**<br>(17주차 투입) | `NVIDIA Jetson Orin Nano Super Developer Kit (8GB)` (정품 19V 45W PSU·팬 동봉) | 792,000원 | 176만 원대 양산 호환 캐리어보드 키트와 혼동 주의 |
| | | M.2 2280 NVMe SSD 500GB | 121,490원 | INT8 엔진 빌드용 10GB 스왑 및 로그 파티션 |
| | | IMX219 77° 8MP MIPI CSI-2 카메라 + 22-to-15pin 리본 케이블 | 28,490원 | 22-pin 커넥터 접점 방향(하향) 확인 필수 |
| **주력 필수 총계** | — | **1순위 풀시스템 완주 총비용** | **약 1,058,621 ~ 1,098,621원** | **예산 200만 원의 ~55% 수준 (배송비 별도)** |
| **4분기 선택 확장 (택1)** | **40주차 판정**<br>(41주차 투입) | [옵션 A] 보조 NVMe SSD 500GB (`JetPack 7.2.2`/Yocto용)<br>또는 [옵션 B] `RPi 5 (8GB)` + `Sixfab AI HAT+ (DX-M1M)` 풀세트 | [A] 121,490원<br>[B] 626,440 ~ 646,426원 | 옵션 B까지 병행해도 총합 약 172~175만 원으로 200만 원 예산 이내 |

---

## 2.2 전체 시스템 아키텍처 및 역할 분담 확정 (의사결정 3 결론 포함)

```mermaid
flowchart LR
  subgraph HOST["Embedded Linux Host (Jetson Orin Nano Super / JetPack 6.2.3)"]
    CAM["IMX219 CSI Camera"] -->|"NVMM / VIC Zero-Copy"| T1["Thread 1 (Core 2)\nCapture & HW Preprocess\n(NvBufSurface Pool)"]
    T1 -->|"Lock-Free SPSC #1\n(Cap=2, Drop-Oldest)"| T2["Thread 2 (Core 3)\nTensorRT 10.3 C++ Engine\n(enqueueV3 FP16/INT8)"]
    T2 -->|"Lock-Free SPSC #2\n(Cap=2, Drop-Oldest)"| T3["Thread 3 (Core 4)\nNMS + Zone Interlock Logic\n+ termios Raw / epoll UART"]
    T3 -->|"Async Ring Logger"| LOG["CSV/Bin Telemetry\n(Python Report & PyQt Monitor)"]
    T3 -.->|"IPC (Optional Plugin)"| ROS["ROS 2 Bridge Node\n(QoS Telemetry)"]
    WDT_L["systemd SW Watchdog (sd_notify)\n+ Kernel HW /dev/watchdog"] -.->|"Monitors Frame & ACK"| T3
  end

  subgraph MCU["STM32 Cortex-M4 (NUCLEO-F446RE / FreeRTOS + HAL)"]
    DMA["USART Circular DMA\n(ReceiveToIdle_DMA)"] -->|"Ring Buffer Index"| RT1["Task_CommParser (High)\nBinary Frame + CRC-16 (0x29B1)\nSeq / ACK / Telemetry"]
    RT1 <-->|"PI Mutex"| RT2["Task_ActuatorSensor (100Hz)\nTIM PWM 2-Axis Servo + LED/Buzzer\n+ I2C IMU Shock Interlock"]
    RT1 -->|"Heartbeat Timestamp"| RT3["Task_SafetySupervisor (Highest)\nFSM (INIT/ARMED/ACTIVE/FAILSAFE/ESTOP)\n+ EXTI E-Stop + HW IWDG Kick"]
    RT3 -->|"Force Safe Output"| RT2
  end

  T3 <==>|"3.3V UART (921600 bps)\n[SOF|Len|Type|Seq|Payload|CRC16]\n100ms Heartbeat + ACK/Retry"| DMA
```

- **Embedded Linux 호스트 역할:** `NVMM`+`VIC` Zero-Copy 캡처(`T1`) → Lock-Free SPSC Drop-Oldest 큐 → `TensorRT 10.3 C++ (enqueueV3)` 비동기 추론(`T2`) → 다각형 안전 구역 침범 판정 및 `termios` Raw+`epoll` UART 제어(`T3`) + `systemd` SW/HW 이중 Watchdog + 비결합 외부 프로세스(Python 리포터/진단 모니터/ROS 2 브리지).
- **STM32(`NUCLEO-F446RE`) 역할 상한선:** `HAL_UARTEx_ReceiveToIdle_DMA` Circular DMA + FreeRTOS 3태스크(`CommParser`, 100Hz `ActuatorSensor`, `SafetySupervisor`) + `CRC-16/CCITT-FALSE(0x29B1)` + TIM PWM 2축 서보/경보 + I2C IMU 충격 인터락 + EXTI 물리 E-Stop + 500ms 통신 두절 독자 `FAILSAFE` FSM 및 `IWDG` 하드웨어 워치독. (FOC 벡터 제어·커스텀 부트로더·칼만 필터 유도는 제외).

## 2.3 비전 탐지 시나리오 & 모델/데이터셋 전략 확정
- **단일 시나리오:** **「산업·로봇 작업 구역 실시간 안전 감시 및 능동 인터락 제어 시스템」** (`SAFE` → `WARNING` 팬-틸트 능동 추적·경고 → `DANGER_INTERLOCK` 즉시 정지 잠금 → `FAILSAFE/ESTOP` 단선·충격 시 MCU 독자 안전 차단).
- **모델 및 데이터셋:** 사전학습 `YOLOv8n` (`1x3x640x640` Static Shape), 도메인 파인튜닝 2주 상한, `Train / Val / INT8 Calib(300~500장, 배치=1)` 물리적 완전 분리로 데이터 누수 없이 **FP32 대비 mAP ≥ 97%** 유지 검증.

---

# [Part 3] 컴공 3학년 맞춤 실전 학습·개발 프로토콜

1. **주간 학습-구현 표준 루프:** `/study:learn wXX`(C·OS 대조 원리 학습 + 5문항 퀴즈 통과 → `study/wXX/notes.md`) → `/study:prep wXX`(모듈·합격 기준·설계 질문 3가지 점검) → 설계 합의 기반 구현(직접 또는 AI 협업 + 라인별 원리 해부) + 경고 0건 + Sanitizer 클린 패스 + 의도적 1줄 버그 역검증(Negative Test) → `/study:rca wXX`(`troubleshooting.md` 5단 RCA 누적) → `docs/progress.md` 갱신 → `/git:ship wXX`.
2. **AI 코딩 도구(`Gemini CLI`) 협업 원칙:**
   - **전 영역 협업 구현 허용:** 학습자 요청 시 핵심 동시성·소유권·파서·UART·RTOS·TensorRT 모듈을 포함해 CMake·테스트·Python 도구까지 AI가 직접 코드를 작성·수정할 수 있다.
   - **이해·검증 필수 원칙:** 모든 핵심 구현은 ① 사전 설계 트레이드오프 합의 → ② 주요 라인별 메모리/동시성/하드웨어 원리 해설 → ③ Sanitizer 클린 패스 및 의도적 1줄 버그 역검증(Negative Test)·5단 RCA 기록을 함께 완료한다.
3. **일정 지연 복구 규칙(Circuit Breaker):** 일요일 마감 미달 시 차주 수요일(+72h)까지만 연장 허용 후 즉시 MVP 폴백(INT8 지연 시 FP16 우선 고정, NVMM 지연 시 V4L2 MMAP+CUDA 전처리 폴백)으로 우회해 수직 슬라이스를 유지하며, 37~39주차 및 41~44주차를 공식 일정 버퍼 슬롯으로 운용한다.

---

# [Part 4] 12개월(52주) 주단위 마스터 플랜

## 4.1 Phase 구조 및 수직 슬라이스(Vertical Slice) 마일스톤

| Phase | 기간 (주차) | 단계 목표 | Phase 종료 수직 슬라이스(Vertical Slice) 시연 데모 |
| :--- | :---: | :--- | :--- |
| **Phase 1** | **1 ~ 8주** | Modern C++17 Lock-Free 동시성 코어 & Linux 비동기 시리얼 프로토콜 엔진 (SIL) | `socat` 가상 PTY로 연결된 **[3스레드 C++ 비전 시뮬레이터 ↔ 가상 MCU 에뮬레이터]** 실시간 패킷 송수신·노이즈 복구 데모 (ASan/TSan 오류 0, 10만 패킷 무결성 통과) |
| **Phase 2** | **9 ~ 16주** | `NUCLEO-F446RE` FreeRTOS·DMA 물리 제어기 완성 & x86 ONNX C++ 실물 통합 | **[x86 Linux C++ ONNX(YOLOv8n) 추론 → 실물 STM32 FreeRTOS 서보 추적·인터락 정지·IMU 충격 페일세이프]** 첫 실물 하드웨어 End-to-End 작동 데모 |
| **Phase 3** | **17 ~ 28주** | `Jetson Orin Nano Super (JP 6.2.3)` 포팅 · TensorRT INT8/FP16 · NVMM Zero-Copy 통합 | **[Jetson CSI Zero-Copy 캡처 → TensorRT C++ 비동기 추론 → Lock-Free 3스레드 → 실물 STM32 실시간 인터락 제어]** 온디바이스 오프라인 풀 하드웨어 실시간 데모 |
| **Phase 4** | **29 ~ 40주** | 무인 운영(`systemd` 이중 Watchdog) · 심층 프로파일링 · 24h Soak Test · 진단/ROS2 확장 | **[전원 인가 시 콜드부팅 자동 기동 + 단선/크래시 자동 안전 복구 + 24시간 메모리 누수 0 실증 + Python 리포터/진단뷰어 + ROS 2 브리지]** 양산급 신뢰성 v1.0 릴리스 |
| **Phase 5** | **41 ~ 52주** | 차세대 스택/NPU 크로스 백엔드 확장(선택) · 벤치마크 백서 · 실전 기술면접 디펜스 완성 | **[백엔드 추상화 비교 벤치마크 + 8대 정량 지표 백서/5단 RCA집 + 원테이크 장애복구 시연 영상 + 기업군별 PT/라이브코딩 방어 완료]** 최종 취업 출격 패키지(`v2.0`) |

---

## 4.2 1주~52주 전체 주간 마스터 테이블 (전 주차 개별 편성)

| 주차 | Phase | 핵심 학습 주제 | 일요일 마감 구현 산출물 | 합격 검증 기준 (정량 수치 · Sanitizer · 무결성) |
| :---: | :---: | :--- | :--- | :--- |
| **1주** | Phase 1 | `[완료]` 타깃 기반 Modern CMake · RAII · ASan/UBSan 검증 | `[완료]` `PUBLIC`/`PRIVATE` CMake 빌드, 640×480×3 `VirtualFrameBuffer`, ASan/UBSan 역검증 및 5단 RCA | `[완료]` 컴파일 경고 0건, ASan/UBSan 클린 패스 및 1줄 버그 검출 입증 |
| **2주** | Phase 1 | `[완료]` 스마트 포인터 소유권(`unique_ptr`/Custom Deleter) · HWC→NCHW 메모리 레이아웃 | `[완료]` `unique_ptr<uint8_t[]>` 이동 전용 `VirtualFrameBuffer` 리팩토링, `FILE*` 8B 래퍼, `.contiguous()` 증명 | `[완료]` 복사 차단·이동 `noexcept` 적용, 확인 퀴즈 5/5 통과 및 바이트 오프셋 수식 검증 |
| **3주** | Phase 1 | C++17 스레드 수명 관리(`ScopedThread`) & Mutex/CV 기반 Bounded Drop-Oldest 큐 + TSan 검증 | `VirtualFrameBuffer` 이동 소유권을 주고받는 `BoundedDropOldestQueue<T>` 라이브러리 및 멀티스레드 스트레스 테스트 바이너리 | `-fsanitize=thread`(TSan) 레이스 0건, 생산자 120Hz·소비자 30Hz 속도차에서 OOM 없이 최신 프레임 유지 및 드롭 카운트 정확도 100% |
| **4주** | Phase 1 | `std::atomic` (`acquire`/`release`) Lock-Free SPSC 링 버퍼 & 캐시 라인 False Sharing 방지 | `alignas(64)` 적용 `LockFreeSpscQueue<T, Capacity>` 및 3주차 Mutex 큐 대비 지연시간 분포 비교 벤치마크 CLI | TSan/ASan 에러 0건, 1,000만 건 이동 전달 무손실(No-drop 모드 검증), Mutex 큐 대비 p99 push/pop 지연시간 단축 정량 리포트(`w04_bench.md`) |
| **5주** | Phase 1 | 3스레드 비동기 비전 파이프라인 골격 & `CLOCK_MONOTONIC` E2E 백분위 계측기 | T1(30FPS 합성 프레임 생성)→SPSC#1→T2(더미 전처리)→SPSC#2→T3(ROI 판정) 실행 파일(`pipeline_sim`) 및 `LatencyTracker`(p50/p95/p99) | `SIGINT` 수신 시 데드락 없는 100ms 내 Graceful Shutdown, ASan/LSan 누수 0B, 10분 구동 시 프레임 적체 없이 E2E p99 지연시간 산출 |
| **6주** | Phase 1 | 바이너리 시리얼 프레임 설계 & CRC-16/CCITT-FALSE(`0x1021`) 바이트 스트림 파서 FSM | `[SOF 2B|Len|Type|Seq|Payload|CRC16 2B]` 직렬화기·바이트 단위 재조립 FSM(`PacketParser`) 및 GoogleTest 퍼징 스위트 | 표준 벡터 `"123456789"` → CRC **`0x29B1`** 일치, 임의 크기 바이트 분할·랜덤 가비지 100만 바이트 주입 시 크래시 0건(ASan/UBSan) 및 정상 프레임 복원율 100% |
| **7주** | Phase 1 | Linux `termios` Raw Mode(`cfmakeraw`) + `O_NONBLOCK` + `epoll_wait` 비동기 UART 엔진 | 블로킹 `read()`와 `VMIN`/`VTIME` 함정을 제거한 `LinuxSerialTransport` 클래스 및 `socat` 가상 PTY 에코 벤치마크 툴 | `socat` 가상 포트 쌍에서 1~64B 랜덤 분할 송신 10만 회 시 파서 결합 수신 누락 0건, 포트 미응답 시 이벤트 루프 블로킹 지연 ≤ 20ms |
| **8주** | Phase 1 | Seq/ACK/재전송(최대 3회)·100ms Heartbeat 신뢰성 계층 & **Phase 1 SIL 수직 슬라이스 완성** | 가상 MCU 에뮬레이터(`virtual_mcu_sil`, 패킷 드롭·CRC 오류 주입기 내장)와 연동된 3스레드+시리얼 통합 데모 *(+ STM32·부품 발주)* | 인위적 패킷 손실 5%·CRC 오염 5% 주입 하에 10만 명령 송수신 시 미검출 오염 패킷 0건, 재전송 복구율 ≥ 99.9%, Heartbeat 두절 시 500ms 내 링크 타임아웃 감지 |
| **9주** | Phase 2 | `NUCLEO-F446RE` 브링업·회로도(UM1724) 판독 & `HAL_UARTEx_ReceiveToIdle_DMA` Circular DMA | STM32CubeIDE 프로젝트: Circular DMA + HT/TC/IDLE 인터럽트 수신 링버퍼 펌웨어 및 USB 로직 분석기(PulseView) 파형 캡처 리포트 | 921600 bps 연속 버스트 수신 시 `ORE`(Overrun Error) 0건, 로직 분석기로 마지막 바이트 후 1프레임 IDLE 시점 ISR 진입 확인, ISR 내 블로킹/`printf` 0건 |
| **10주** | Phase 2 | STM32 C 패킷 파서·CRC-16 포팅 & Linux(`termios`+`epoll`) ↔ 실물 STM32 고속 링크 검증 | Linux 호스트 C++ ↔ 실물 `NUCLEO-F446RE` 양방향 명령/ACK/텔레메트리 펌웨어 및 10만 패킷 RTT·무결성 측정 CLI | 실물 UART(CP2102/ST-LINK VCP, 921600 bps) 10만 패킷 연속 왕복 시 패킷 유실률 0%, CRC 불일치 검출 100%, 왕복 지연(RTT) p99 ≤ 5 ms 실측 |
| **11주** | Phase 2 | STM32 `FreeRTOS` 3태스크 아키텍처 전환 & TIM PWM 2축 서보 팬-틸트·경보 구동 | `Task_CommParser`·`Task_ActuatorSensor`(100Hz `vTaskDelayUntil`)·`Task_SafetySupervisor` 분리 펌웨어 및 서보 각도/경보 제어기 | 100Hz 제어 태스크 주기 지터 ±1 ms 이내(로직 분석기 GPIO 토글 실측), Priority Inheritance Mutex 적용, 모든 태스크 스택 여유분(`uxTaskGetStackHighWaterMark`) ≥ 30% |
| **12주** | Phase 2 | I2C IMU 충격·기울기 인터락 + EXTI E-Stop + Failsafe FSM & `IWDG` 하드웨어 워치독 | MPU6050/ICM-20948 I2C 드라이버 연동, `INIT→ARMED→ACTIVE→FAILSAFE→ESTOP` FSM 및 `IWDG` 적용 안전 제어 펌웨어 완전체 | 호스트 `kill -9` 또는 UART TX 선 물리적 분리 시 **500 ms (±20 ms) 이내** 서보 안전 위치 정지·적색 경보 전이(로직 분석기 실측), 펌웨어 강제 무한루프 주입 시 `IWDG` 자동 리셋 검증 |
| **13주** | Phase 2 | Python HIL 장애 주입 테스트 자동화(`pytest`+`pyserial`) & STM32 bxCAN Loopback 실습 | 실물 STM32 대상 12종 비정상 프레임·타임아웃 자동 회귀 테스트 스크립트(`tests/hil_uart_test.py`) + bxCAN 루프백 필터/ID 중재 실험 코드 | `pytest` HIL 테스트 12/12 전 항목 자동 PASS, bxCAN Loopback에서 표준/확장 ID 마스크 필터링 송수신 성공 및 CAN 중재 원리 노트 완성 |
| **14주** | Phase 2 | 산업 안전 시나리오 데이터셋 구축(누수 차단 3분할) & YOLOv8n 파인튜닝·Static ONNX 변환 | 학습/검증/INT8캘리브레이션 완전 분리 데이터셋 + 파인튜닝 `YOLOv8n` 가중치 및 `model.eval()` 고정 입력(`1x3x640x640`) `.onnx` 파일 | `onnx.checker` 및 형상 추론 오류 0건, Dynamic 축 0개(완전 Static Shape 확인), PyTorch FP32 vs ONNX Runtime Python 출력 `Max Abs Diff` ≤ `1e-5` |
| **15주** | Phase 2 | C++17 Letterbox 전처리 버퍼 풀 · NMS 후처리 · 다각형 ROI 안전 구역 침범 판정기 | 고정 메모리 재사용 C++ 전처리/후처리 모듈(`vision_postproc`) 및 고정 테스트 이미지 `.bin` 텐서 Python↔C++ 정합성 대조기 | Python 레퍼런스 대비 C++ 전처리 텐서 픽셀 오차 허용 범위 내 일치 및 동일 입력 텐서에 대한 최종 바운딩박스 IoU ≥ 0.99·클래스/ROI 침범 판정 100% 일치, ASan 누수 0B |
| **16주** | Phase 2 | x86 Linux ONNX Runtime C++(`Ort::Session`) 통합 & **Phase 2 실물 MCU E2E 수직 슬라이스** | 웹캠/테스트 영상 입력 → x86 C++ ORT 추론 → 3스레드 → 실물 `NUCLEO-F446RE` 서보 추적·위험 구역 인터락 정지 통합 앱 *(+ Jetson 풀세트 발주)* | 실시간 영상 내 위험 구역 침입 시 서보 즉시 정지·경보 동작, IMU 충격 시 MCU 독자 Failsafe 동작 시연 성공 및 x86 CPU 기준선 E2E p50/p95/p99 측정 완료 |
| **17주** | Phase 3 | `Jetson Orin Nano Super` 브링업 · `JetPack 6.2.3` 클린 설치 · NVMe 스왑 & UART/CSI 선검증 | NVMe 500GB 기반 `JetPack 6.2.3`(L4T 36.5.2, CUDA 12.6.10, TRT 10.3.0) 환경 구축, 10GB 스왑 스크립트, 40-pin UART 루프백 & IMX219 CSI 캡처 검증 리포트 | `tegrastats` 전력 모드(`15W`/`MAXN_SUPER`) 전환 정상, 40-pin UART 921600 bps 루프백 1만 패킷 오류 0건(DT 이슈 무결성 확인), CSI 카메라 1080p@30fps 프레임 수신 확인 |
| **18주** | Phase 3 | Jetson 타겟 Modern CMake 이식(`CMakePresets.json`) & `trtexec` FP32/FP16 엔진 베이스라인 | ARM64 네이티브 빌드 프리셋(`-O3`, `-fno-rtti` 호환 모듈 분리) 및 YOLOv8n `trtexec` FP32 vs FP16 레이어별 지연·메모리 프로파일 리포트 | Jetson 위에서 C++ 코어 전체 경고 0건 빌드 및 GoogleTest 전체 PASS, FP32 대비 FP16 추론 지연시간 단축률·GPU 메모리 사용량 정량 표 산출 |
| **19주** | Phase 3 | 순수 `TensorRT 10.3 C++ API (enqueueV3)` 비동기 추론 엔진 & RAII CUDA/Pinned 메모리 풀 | `TrtInferenceEngine` 클래스(`deserializeCudaEngine`, `setTensorAddress`, `enqueueV3(stream)`) 및 `CudaBufferPool`(`cudaMallocHost`/Device RAII 래퍼) | 런타임 중 `cudaMalloc`/`free` 동적 할당 0회(초기화 시 1회 고정 풀 할당), 1만 프레임 연속 추론 시 CUDA 에러 0건 및 LSan/메모리 누수 0건 |
| **20주** | Phase 3 | NVIDIA `Polygraphy` 및 고정 `.bin` 텐서 기반 ONNX vs TensorRT FP32/FP16 수치 정합성 검증 | `polygraphy run` 자동 검증 스크립트 및 C++ `TrtInferenceEngine` 출력 `.bin` ↔ Python ONNX 출력 대조 리포트(`w20_parity.md`) | FP32 `atol=1e-3, rtol=1e-3` 정합성 통과, FP16 출력 Cosine Similarity ≥ 0.999 및 검증셋(Val) mAP 하락폭 FP32 대비 ≤ 0.5%p 입증 |
| **21주** | Phase 3 | TensorRT 10.3 `IInt8EntropyCalibrator2` (배치=1, 무누수 대표셋) INT8 PTQ 엔진 빌더 | 캘리브레이션 캐시 생성 C++ 빌더(`trt_int8_builder`, 배치 크기=1 고정, 300~500장 Calib 전용셋) 및 FP32/FP16/INT8 3자 정확도·속도 비교표 | NVMe 스왑 활용 OOM 없이 INT8 `.engine` 빌드 성공, 검증셋 데이터 누수 0건 상태에서 INT8 추론 지연시간·FPS 및 클래스별 AP 변화량 정량 도출 |
| **22주** | Phase 3 | INT8 양자화 오차 레이어 격리 & 민감 레이어 FP16 혼합 정밀도 폴백(또는 QAT) 정합성 복구 | `Polygraphy` 레이어별 오차 랭킹 분석 스크립트 + 민감 레이어(SiLU/Head 등) FP16 고정 혼합 정밀도 엔진 및 **5단 양자화 Decision Log** | **FP32 기준 mAP 대비 ≥ 97.0% 정확도 유지율 달성**과 동시에 순수 FP16 대비 유의미한 추론 지연 단축(또는 미달 시 정량 근거 기반 FP16 채택 판정문) 완성 |
| **23주** | Phase 3 | CUDA 커스텀 전처리 커널(Resize + Letterbox + BGR→RGB + Normalize + HWC→NCHW 단일 패스) | `.cu` CUDA 전처리 커널(또는 VPI 3.2 파이프라인) CMake CUDA 타겟 통합 및 OpenCV CPU 전처리 대비 지연·CPU 점유율 대조 벤치마크 | Python/CPU 전처리 텐서와 출력 정합성(Cosine Sim ≥ 0.999) 유지, 전처리 구간 지연시간 CPU OpenCV 대비 **3배 이상 단축** 및 CPU 코어 부하 급감 실측 |
| **24주** | Phase 3 | CUDA Stream 비동기 더블 버퍼링(전처리–추론–후처리 오버래핑) & `Nsight Systems (nsys)` 검증 | 듀얼 CUDA Stream + 이벤트 동기화 파이프라인 구현 및 오버래핑 적용 전/후 `.nsys-rep` 타임라인 캡처 비교 리포트 | `nsys` 타임라인 상 Frame $N$ GPU 추론과 Frame $N-1$ CPU 후처리/Frame $N+1$ 입력 준비 병렬 중첩 확인, 동기 직렬 실행 대비 전체 처리량(FPS) 향상 실측 |
| **25주** | Phase 3 | Linux `V4L2` 저수준 카메라 캡처(`VIDIOC_REQBUFS`/`MMAP`/`VIDIOC_EXPBUF` DMA-BUF) 직접 구현 | `cv::VideoCapture`를 제거한 순수 `V4l2MmapCapturer` C++ 모듈 및 `VideoCapture` 대비 캡처 지연·CPU 복사 비용 비교 실험기 | `ioctl` 에러 핸들링(`EINTR`/`EAGAIN`) 완비, 1만 프레임 연속 `DQBUF`/`QBUF` 시 버퍼 고갈·누수 0건, 기본 `VideoCapture` 대비 캡처 지연 감소 실측 |
| **26주** | Phase 3 | Jetson GStreamer C++ `NVMM`(`NvBufSurface` 풀) + Tegra VIC(`NvBufSurfTransform`) Zero-Copy | `nvarguscamerasrc` → `memory:NVMM` → 고정 `NvBufSurface` 풀 + VIC 색변환/스케일링 C++ 캡처 엔진(`NvmmZeroCopyCapturer`) | `numFilled`·개별 plane `SyncForDevice`·하드웨어 `pitch` 스트라이드 정확 반영(영상 깨짐 0), 매 프레임 동적 할당 0회, CPU 복사 경로 대비 CPU 사용률·지연 절감 실측 |
| **27주** | Phase 3 | Jetson 3스레드 Lock-Free 통합 + `pthread_setaffinity_np` 코어 피닝 & `SCHED_FIFO` 지터 실험 | T1(NVMM/VIC, Core 2) → SPSC → T2(TRT `enqueueV3`, Core 3) → SPSC → T3(후처리/UART, Core 4) 피닝 적용 데몬 및 스케줄링 지터 대조 리포트 | 일반 CFS 스케줄링(코어 미고정) 대비 코어 피닝 + `SCHED_FIFO` 적용 시 고부하(`stress-ng` 백그라운드 주입) 조건에서 **E2E p99 테일 지연 지터 유의미 감소** 실측 |
| **28주** | Phase 3 | Jetson 40-pin UART ↔ `NUCLEO-F446RE` 실물 직결 & **Phase 3 온디바이스 E2E 수직 슬라이스** | NVENC 미탑재 대응 무부하 계측 모드/이벤트 비동기 스냅샷 분리 적용, Jetson CSI→TRT→STM32 서보 추적·위험 침범 인터락 완전체 바이너리(`edge_guardian`) | 오프라인 단독 구동으로 **Sustained FPS ≥ 30 FPS(목표치, `[타겟 실측 확인]`)**, 캡처~STM32 인터락 ACK 수신 E2E p95 지연시간 목표치 달성 및 실시간 물리 차단 시연 성공 |
| **29주** | Phase 4 | 무인 운영 설정 관리(TOML/JSON ROI·임계치) & 실시간 스레드 비간섭 비동기 링 로거 | 코드 재컴파일 없는 설정 로더 + Lock-Free 로그 큐 기반 백그라운드 바이너리/CSV Log-Rotation 기록기(디스크 용량 상한 강제) | 로깅 ON/OFF 간 추론·제어 스레드 E2E p99 지연시간 차이 ≤ 0.5 ms(I/O 블로킹 오염 0 입증), 디스크 할당 한도 초과 시 최고령 로그 자동 순환 삭제 검증 |
| **30주** | Phase 4 | `systemd` 프로덕션 데몬(`Type=notify`, `WatchdogSec=10s`, `sd_notify`) SW Watchdog 복구 | `edge-guardian.service` 유닛 파일 및 추론 프레임 갱신 + MCU Heartbeat 생존 동시 충족 시에만 kick하는 `SystemdWatchdog` 래퍼 | 부팅 후 자동 기동 성공, 추론 스레드에 인위적 `sleep(15)` 데드락 주입 시 `systemd`가 `SIGABRT`로 종료 후 **자동 재기동하여 제어 루프 복구** 실측 |
| **31주** | Phase 4 | 커널 HW Watchdog(`RuntimeWatchdogSec=`, `/dev/watchdog` 단일 소유) & 장치 Hot-plug 복구 | `/etc/systemd/system.conf` HW WDT 활성화 구성 + UART 재연결·카메라 스트림 일시 단절 시 프로세스 무중단 재초기화 상태 머신 | `/dev/watchdog` `EBUSY` 충돌 0건, 구동 중 USB-UART/시리얼 케이블 분리 시 MCU 즉시 Failsafe 진입 → 재연결 시 수동 개입 없이 2초 내 `ACTIVE` 자동 복귀 검증 |
| **32주** | Phase 4 | 5대 장애 시나리오 Chaos / Fault Injection 종합 검증 및 안전 복구 시간 정량 리포트 | ① 호스트 `kill -9`, ② 추론 데드락, ③ UART 단선, ④ CRC 연속 오염, ⑤ 카메라 스트림 정지 자동 주입 스크립트 및 복구 계측 백서(`w32_chaos.md`) | 5대 장애 전 시나리오에서 액추에이터 폭주 0건, MCU 물리 안전 정지 전이 **≤ 500 ms**, 호스트 데몬 자동 복구 시간(초) 10회 반복 편차 실측 완료 |
| **33주** | Phase 4 | `perf` + Brendan Gregg `FlameGraph` & `Nsight Systems` 기반 5단계 Stage Breakdown 해부 | `perf record -F 99 -g --call-graph dwarf` SVG FlameGraph + `nsys` 통합 리포트 및 캡처/전처리/추론/후처리/UART 구간별 ms·비율(%) 분해표 | 핫스팟 상위 3개 함수 식별 및 불필요 복사/문자열 포맷팅/락 경합 1건 이상 추가 제거 후 Before/After p95/p99 개선 수치 증명 |
| **34주** | Phase 4 | 전력 모드별(`7W`/`15W`/`25W MAXN_SUPER`) 전성비(FPS/W) · 열평형 · OC 스로틀링 검증 | `tegrastats --interval 1000` 파서 및 3개 전력 모드별 1시간 연속 고부하 온도(°C)·소비전력(W)·FPS/W·스로틀링 비교 리포트 | 최적 운영 전력 모드 확정 및 1시간 열평형 상태에서 `/sys/devices/platform/soctherm-oc-event/.../oc1_event_cnt` 및 `oc2_event_cnt == 0` 무스로틀링 입증 |
| **35주** | Phase 4 | Sanitizer 전수 회귀 점검 & **24시간 무중단 연속 구동(Soak Test) 1차 실행·누수 디버깅** | `/proc/<pid>/status` `VmRSS`/`PSS`·열린 FD 개수·E2E 지연·온도·UART 에러를 1초 주기로 기록하는 24h Soak 모니터 및 1차 결함 수정 패치 | ASan/LSan/UBSan/TSan 단위·통합 회귀 테스트 오류 0건, 24시간 구동 중 발견된 메모리 아레나 증가(`MALLOC_ARENA_MAX` 등) 또는 핸들 누수 원인 규명·패치 완료 |
| **36주** | Phase 4 | **24시간 무중단 Soak Test 최종 클린 패스** & Python 원클릭 벤치마크 차트 리포트 생성기 | 24시간(86,400초, 약 250만+ 프레임) 무중단 실측 로그 데이터셋 + CSV를 읽어 PNG 차트 4종과 Markdown 요약표를 자동 생성하는 `tools/gen_report.py` | 초기 15분 워밍업 이후 **24시간 동안 `VmRSS`·FD 단조 증가 기울기 0(메모리 누수 0)**, 크래시 0회, 미복구 UART 에러 0건 달성 |
| **37주** | Phase 4 | [공고군 1·3 대응] Python 경량 엔지니어링 실시간 진단 모니터(`tools/diag_monitor.py`) *(버퍼 슬롯)* | 코어 C++ 데몬의 로컬 UDP/UDS 미러 패킷을 수신해 실시간 FPS, E2E p99, MCU FSM 상태, IMU 진동 그래프, Fault Injection 버튼을 띄우는 PyQt6(또는 TUI) 툴 | 진단 모니터 실행/종료 여부와 무관하게 코어 C++ 데몬 크래시 0건 및 E2E p99 지연 변동 ≤ 1 ms(완전 비결합 격리 증명) |
| **38주** | Phase 4 | [공고군 4 대응] ROS 2 C++ 브리지 어댑터 노드(1/2): 비침투적 토픽 발행 플러그인 *(버퍼 슬롯)* | 코어 엔진 코드 수정 없이 IPC 공유 데이터를 받아 `/edge_guardian/detections`, `/edge_guardian/mcu_state`를 발행하는 독립 ROS 2 패키지 *(호환 태그 `[직접 확인 필요]`)* | ROS 2 노드 장애(`kill -9`) 시에도 코어 C++ 비전-STM32 안전 인터락 루프는 100% 무중단 지속 동작 입증 |
| **39주** | Phase 4 | [공고군 4 대응] ROS 2 어댑터(2/2): DDS QoS(`BestEffort` vs `Reliable`) 지연 오버헤드 실측 *(버퍼 슬롯)* | QoS 프로파일별 메시지 전달 지연·드롭률 비교 실험 스크립트 및 **"순수 C++ Lock-Free IPC vs ROS 2 DDS 오버헤드"** 정량 비교 리포트 | 패킷 손실/고부하 조건에서 QoS 설정별 지연시간(ms) 차이를 실측해 안전 코어 순수 C++ 분리 아키텍처 면접 방어 데이터 확보 |
| **40주** | Phase 4 | GitHub Actions CI 자동화 파이프라인 구축 & **Phase 4 양산급 v1.0 마스터 릴리스 동결** | `.github/workflows/ci.yml`(코어 C++ 빌드 + GoogleTest + ASan/TSan + 프로토콜 퍼징 + Python `pytest` 자동 실행) 및 `v1.0.0` Git 릴리스 태그 | Push/PR 마다 CI 전 잡 Green 통과, 하드웨어 비의존 코어 모듈 테스트 커버리지 확보 및 v1.0 아키텍처 동결 |
| **41주** | Phase 5 | 추론 백엔드 하드웨어 추상화 계층(`IInferenceBackend`) 분리 설계 *(버퍼/확장 슬롯)* | `Trt10Backend`를 플러그인화하여 3스레드 코어·전후처리·STM32 UART 제어 계층을 1줄 수정 없이 이종 SDK에 재사용하는 모듈형 아키텍처 | 가상 Mock 백엔드 및 `Trt10Backend` 교체 시 다형성 오버헤드로 인한 E2E p99 지연 저하 0 ms 입증 |
| **42주** | Phase 5 | [4분기 투트랙 확장 1/3] 차세대 `JetPack 7.2.2`(TRT 11.4) 별도 NVMe 구축 **또는** `RPi 5 + DEEPX DX-M1M` 브링업 | **[기본 트랙 A]** 보조 NVMe에 `JP 7.2.2` 설치 + `nvidia-modelopt` Q/DQ ONNX 생성 / **[NPU 트랙 B]** RPi 5 PCIe Gen3 활성화 + `DX-AllSuite v2.5.1` & `dx-com`(`pre_optimize`) `.dxnn` 컴파일 | 기존 v1.0 주력 NVMe(JP 6.2.3) 훼손 0%, 신규 타겟에서 공식 CLI(`trtexec --stronglyTyped` 또는 `dxrun`) 단일 모델 추론 정상 구동 확인 |
| **43주** | Phase 5 | [4분기 투트랙 확장 2/3] 신규 C++ 추론 백엔드 구현 & 동일 STM32 제어 루프 포팅 통합 | **[트랙 A]** `Trt11StronglyTypedBackend` C++ 구현 / **[트랙 B]** `DxrtAsyncBackend`(`dxrt::InferenceEngine::RunAsync` + 콜백) 구현 및 STM32 연동 | 41주차 공통 3스레드·UART 제어 코어 재사용률 ≥ 90%, 신규 백엔드에서 실물 `NUCLEO-F446RE` 인터락 제어 E2E 정상 동작 달성 |
| **44주** | Phase 5 | [4분기 투트랙 확장 3/3] 크로스 스택/플랫폼 전성비·지연 비교 벤치마크 & 공식 Yocto 레이어 분석 | **JP 6.2.3(TRT 10) vs JP 7.2.2(TRT 11) [또는 Jetson GPU vs DEEPX DX-M1M NPU]** 동일 모델 FPS·FPS/W·p99 지연·정합성 대조 리포트 + 공식 Yocto(`meta-tegra` 또는 `meta-deepx-m1`) 레시피 구조 분석서 | 동일 측정 조건(해상도·주변온도·검증셋) 하의 정량 비교표 완성 및 API 마이그레이션/NPU 호스트 후처리 병목 분석 5단 Decision Log 작성 |
| **45주** | Phase 5 | 원클릭 재현성 패키지(`scripts/setup_and_bench.sh`) 및 클린 콜드 부팅 재현 테스트 | 의존성 점검 → TensorRT 엔진 빌드 → 정합성 체크 → `systemd` 등록 → 벤치마크 측정을 자동화한 배포 스크립트 및 `INSTALL.md` | 초기화 상태 환경에서 문서 절차만 따라 30분 내 전체 빌드·데몬 기동·STM32 연동 재현 실패 0건 검증 |
| **46주** | Phase 5 | **8대 필수 정량 벤치마크 마스터 백서(`docs/BENCHMARK_REPORT.md`)** 완성 | 최적화 단계별(OpenCV CPU → ORT → TRT FP32/FP16/INT8 → CUDA 전처리 → NVMM Zero-Copy → Lock-Free 피닝) 누적 성능 향상 계단 차트 및 8대 지표 총괄표 | 모든 수치에 고정 측정 조건(전력모드·해상도·온도·샘플 수) 명시, 누락 지표 0개, 원본 CSV 로그 및 재현 명령어 링크 100% 매핑 |
| **47주** | Phase 5 | **아키텍처 의사결정 기록집(ADR 10선) & 5단 RCA 트러블슈팅 백서(12선)** 편찬 | 1~46주차 동안 누적한 핵심 트레이드오프 Decision Log 10건(`docs/ADR.md`) + 실전 장애 해결 5단 RCA 12건(`docs/RCA_HANDBOOK.md`, 로직 분석기·`nsys`·`FlameGraph` 캡처 포함) | 모든 RCA 문서가 `[증상 → 가설 → 격리 계측 증거 → 근본 원인 → 재발 방지 코드/테스트 커밋 링크]` 5단 구성을 충족 |
| **48주** | Phase 5 | 오프라인 무편집 원테이크 실물 시연·장애복구 데모 영상(3분 요약 + 10분 딥다이브) 촬영 | 외부 카메라/캡처로 촬영한 원테이크 영상(전원 인가 콜드부팅 자동 감시 → 팬-틸트 추적 → 위험 침범 인터락 정지 → UART 단선 시 500ms 내 MCU Failsafe → 재연결 자동 복구) | Jetson 내부 녹화(CPU x264) 부하 오염 없이 외부 촬영으로 실측 OSD 지표와 로직 분석기·실물 모터 반응이 한 화면에서 동시 입증 |
| **49주** | Phase 5 | 대기업·로보틱스 1차 직무면접용 **기술 PT 슬라이드(15장)** & GitHub **Executive README** 완성 | 최상단 1문장 압축 실증 요약 + 시스템 아키텍처 + Before/After 벤치마크 + 핵심 장애 극복 사례 중심의 `README.md` 및 10분 발표용 PT 덱 | 첫 30초 내 정량 성과 파악 가능 및 시니어 면접관이 아키텍처 도식만으로 스레드·DMA·Watchdog 경계를 즉시 검증 가능한 수준 달성 |
| **50주** | Phase 5 | 임베디드 C/C++ 실전 라이브 코딩 & 코딩테스트 핵심 구현 15선 무결점 검증 하네스 | AI 도움 없이 백지에서 직접 재구현한 임베디드 핵심 자료구조·비트연산 15종(Lock-free SPSC, CRC-16, 패킷 FSM, 고정 Memory Pool, 레지스터 비트마스킹 등) + GoogleTest | 15개 전 문항 시간 제한(문항당 30분) 내 백지 구현 성공, `-Wall -Wextra -Werror` 경고 0건 및 ASan/UBSan 테스트 100% 통과 |
| **51주** | Phase 5 | 하드웨어·시스템 압박 기술면접 30문항 구술 디펜스 시뮬레이션 및 코드 라인별 방어 점검 | 본 프로젝트 코드 기반 압박 꼬리질문 30선(동시성·DMA 캐시·TensorRT 양자화·`termios`·Watchdog·RTOS 우선순위 역전) 구술 녹음 자가 채점표 및 취약 코드 보완 패치 | 모든 질문에 대해 추상적 정의가 아닌 **"내 프로젝트의 어느 파일 몇 번째 줄에 어떻게 구현했고 실측 수치가 얼마였는지"** 90초 내 답변 완료 |
| **52주** | Phase 5 | **최종 포트폴리오 `v2.0-final` 동결** & 3대 타깃 기업군 맞춤형 이력서·포트폴리오 패키지 출격 | ① 전장·가전 대기업용 / ② 로보틱스·자동화 장비용 / ③ 온디바이스 AI·NPU 기업용 강조점 맞춤 이력서·포트폴리오 PDF 3종 및 최종 실물 데모 키트 콜드 부팅 점검 | 전체 Git 커밋 히스토리·문서 링크 깨짐 0건, 실물 데모 장비 전원 연결 15초 내 정상 작동 최종 확인 완료 |

---

## 4.3 즉시 실행용 초정밀 가이드 (3주~12주차)

1~2주차에 완성한 `Modern CMake`, `ASan/UBSan`, 그리고 `std::unique_ptr<uint8_t[]>` 기반 이동 전용(Move-only) `VirtualFrameBuffer`를 그대로 이어받아 당장 실행할 3~12주차 상세 설계 지침입니다.

---

### [3주차 / w03] C++17 스레드 수명 관리(`ScopedThread`) & Bounded Drop-Oldest 큐 + TSan 검증
- **① 권장 1차 레퍼런스:**
  - *ISO C++ Core Guidelines* — `CP.Concurrency` (`CP.20: Use RAII, never plain lock()/unlock()`, `CP.4: Think in terms of tasks, rather than threads`)
  - `cppreference.com` — `std::thread`, `std::mutex`, `std::condition_variable::wait`, GCC/Clang `ThreadSanitizer` (`-fsanitize=thread`) 공식 매뉴얼
- **② 디렉터리·모듈 설계 포인트 (`~/embedded-ai-lab`):**
  - `include/core/scoped_thread.hpp`: 소멸자에서 `joinable()` 확인 후 자동 `join()`하는 이동 전용 RAII 래퍼(`std::thread` detach 금지).
  - `include/core/bounded_drop_oldest_queue.hpp`: 내부 고정 용량(`Capacity = 2`) 배열/덱 위에 `push(VirtualFrameBuffer&& frame)` 호출 시 큐가 가득 차 있으면 **가장 오래된 프레임을 pop하여 폐기(`dropped_count_++`)하고 최신 프레임을 `std::move` 삽입**하며, `close()` 호출 시 대기 중인 소비자 스레드를 모두 깨워 안전 종료시키는 구조.
  - `CMakeLists.txt`: `-fsanitize=address` 빌드 프리셋과 별도로 **`-fsanitize=thread -g -O1` 전용 CMake 프리셋(`tsan`)** 분리(ASan과 TSan은 동시 링크 불가!).
- **③ 실무에서 자주 터지는 함정 1가지:**
  - **`condition_variable::wait()`의 가짜 기상(Spurious Wakeup)과 종료 데드락:** 조건식(Predicate) 람다 없이 `cv.wait(lock)`만 호출하면 데이터가 없는데 깨어나 빈 큐를 읽다가 UB가 발생하고, 반대로 파이프라인 종료(`closed_ == true`) 플래그를 Predicate(`!queue_.empty() || closed_`)에 함께 넣지 않으면 소비자 스레드가 영원히 잠들어 프로그램이 종료되지 않습니다.
- **④ 학습자료(Docs/PPT) 핵심 도식 & 복습 질문 2개:**
  - **핵심 도식:** `[생산자 120Hz]` vs `[소비자 30Hz]` 속도 비대칭 상황에서 **무제한 FIFO 큐(메모리 폭증 + 수백 ms 과거 프레임 지연 누적)**와 **용량 N=2 Drop-Oldest 큐(메모리 상수 고정 + 항상 최신 ≤33ms 프레임 소비)**의 타임라인 비교도.
  - **복습 질문 1:** 왜 `VirtualFrameBuffer`를 큐에 넣을 때 `std::shared_ptr` 복사 대신 `VirtualFrameBuffer&&`(`std::unique_ptr` 이동)를 사용하면 실시간 파이프라인에서 유리한가?
  - **복습 질문 2:** ASan과 TSan을 하나의 바이너리에 동시에 켜서 컴파일할 수 없는 메모리 매핑 상의 이유는 무엇이며, CMake에서 이를 어떻게 분리해야 하는가?

---

### [4주차 / w04] `std::atomic` (`acquire`/`release`) Lock-Free SPSC 링 버퍼 & False Sharing 방지
- **① 권장 1차 레퍼런스:**
  - `cppreference.com` — `std::atomic`, `std::memory_order` (`memory_order_relaxed`, `memory_order_acquire`, `memory_order_release`)
  - Vasu Sharma, *Building a Lock-Free Ring Buffer: From C++ Atomics to CPU Cache Coherency* (`https://vasusharma7.medium.com/building-a-lock-free-ring-buffer-from-c-atomics-to-cpu-cache-coherency-6b72f8df17cd`)
- **② 디렉터리·모듈 설계 포인트:**
  - `include/core/lockfree_spsc_queue.hpp`: 단일 생산자–단일 소비자(SPSC) 전용 고정 배열 `std::array<T, Capacity + 1>` (Full/Empty 구분용 1슬롯 여유). `head_`(생산자 쓰기 인덱스)와 `tail_`(소비자 읽기 인덱스) 멤버에 각각 **`alignas(64)`**를 지정해 서로 다른 CPU 캐시 라인에 배치.
  - `tests/bench_spsc_vs_mutex.cpp`: 3주차 Mutex 큐 vs 4주차 Lock-Free SPSC 큐에 1,000만 개의 `VirtualFrameBuffer` 이동 핸드오프를 수행하며 `CLOCK_MONOTONIC`으로 연산당 p50/p95/p99/Max(ns) 비교 출력.
- **③ 실무에서 자주 터지는 함정 1가지:**
  - **ARM 아키텍처(Weak Memory Model)에서의 메모리 재정렬 버그:** x86(TSO 강한 메모리 모델) VMware에서는 `memory_order_relaxed`만 써도 우연히 잘 돌아가는 것처럼 보이지만, ARM64(Jetson Cortex-A78AE)로 포팅하는 순간 CPU/컴파일러가 **버퍼 페이로드 쓰기 완료 전에 `head_` 인덱스 증가를 먼저 노출**시켜 소비자가 쓰레기 프레임을 읽습니다. 반드시 생산자는 슬롯 데이터 이동 후 `head_.store(next, std::memory_order_release)`, 소비자는 `head_.load(std::memory_order_acquire)` 쌍을 맞춰야 합니다.
- **④ 학습자료(Docs/PPT) 핵심 도식 & 복습 질문 2개:**
  - **핵심 도식:** 64바이트 CPU 캐시 라인 1개 안에 `head_`와 `tail_`이 나란히 놓였을 때 두 코어 간 캐시 무효화 핑퐁(**False Sharing**)이 일어나는 현상 vs `alignas(64)` 패딩 분리 후 캐시 라인 독립 구조도.
  - **복습 질문 1:** C의 `volatile` 키워드를 `head_` 인덱스에 붙이는 것만으로 멀티코어 환경의 Lock-Free SPSC 동기화가 해결되지 않는 이유는 무엇인가?
  - **복습 질문 2:** Lock-Free SPSC에서 엄밀한 의미의 무락(Wait-free) `Drop-Oldest`를 구현하려 할 때 소비자도 `tail_`을 수정하고 생산자도 `tail_`을 밀어내면 SPSC 불변식이 깨져 레이스가 발생한다. SPSC 불변식을 깨지 않고 최신 프레임만 유지하려면 생산자-소비자 간 버퍼 교환(예: Double/Triple Buffering Atomic Swap 또는 소비자 측 최신 슬롯 스킵)을 어떻게 설계해야 하는가?

---

### [5주차 / w05] 3스레드 비동기 비전 파이프라인 골격 & `CLOCK_MONOTONIC` E2E 백분위 계측기
- **① 권장 1차 레퍼런스:**
  - Linux `man 2 clock_gettime` (`CLOCK_MONOTONIC` vs `CLOCK_REALTIME`)
  - *ISO C++ Core Guidelines* — `R.Resource` & 파이프라인 종료 시그널 처리(`sigaction`/`sigwait`, Async-signal-safe 원칙)
- **② 디렉터리·모듈 설계 포인트:**
  - `include/core/frame_envelope.hpp`: `VirtualFrameBuffer` + `frame_id` + 단계별 타임스탬프(`t_capture_ns`, `t_infer_start_ns`, `t_infer_end_ns`, `t_control_sent_ns`)를 담는 이동 전용 메타 구조체.
  - `include/metrics/latency_tracker.hpp`: 고정 크기 사전 할당 벡터(런타임 재할당 금지)에 구간 지연시간을 기록하고 롤링 윈도우 기준 **p50, p95, p99, Max, FPS**를 산출하는 계측기.
  - `apps/pipeline_sim_main.cpp`: Thread 1(30 FPS 정주기 프레임 스탬핑) → SPSC#1 → Thread 2(2주차 NCHW 변환 + 인위적 추론 부하 시뮬레이션) → SPSC#2 → Thread 3(가상 이벤트 판정 및 지연 집계).
- **③ 실무에서 자주 터지는 함정 1가지:**
  - **`std::chrono::system_clock`(`CLOCK_REALTIME`)으로 지연시간을 재는 실수:** NTP 시간 동기화가 도는 순간 시스템 시계가 과거로 역행하거나 미래로 점프해 지연시간이 음수(언더플로) 또는 수천 ms 스파이크로 기록됩니다. 임베디드 지연 계측은 예외 없이 단조 증가가 보장되는 **`CLOCK_MONOTONIC`(`std::chrono::steady_clock`)**만 사용해야 합니다.
- **④ 학습자료(Docs/PPT) 핵심 도식 & 복습 질문 2개:**
  - **핵심 도식:** 단일 프레임(`Frame #104`)이 T1 캡처부터 T2 추론, T3 제어 송신까지 흐르며 찍히는 4개 타임스탬프 지점과 **Throughput(FPS) vs End-to-End Latency(ms)**가 서로 다른 지표임을 보여주는 파이프라인 간트 차트.
  - **복습 질문 1:** 평균 지연시간(Mean Latency)이 18 ms인데 p99 지연시간이 140 ms인 시스템이 실시간 로봇 안전 인터락 장비에서 왜 위험한가?
  - **복습 질문 2:** POSIX 시그널 핸들러(`SIGINT`) 내부에서 직접 `std::cout` 출력이나 뮤텍스 락을 호출하면 왜 데드락/미정의 동작이 발생하는가?

---

### [6주차 / w06] 바이너리 시리얼 프레임 설계 & CRC-16/CCITT-FALSE(`0x1021`) 파서 FSM
- **① 권장 1차 레퍼런스:**
  - mbedded.ninja — *CRCs (Cyclic Redundancy Checks)* (`CRC-16/CCITT-FALSE`: `Width=16, Poly=0x1021, Init=0xFFFF, RefIn=False, RefOut=False, XorOut=0x0000`, `"123456789"` → `0x29B1`)
  - *ISO C++ Core Guidelines* — 타입 안전 버퍼 접근 및 구조체 패딩/엔디안 직렬화 규약
- **② 디렉터리·모듈 설계 포인트:**
  - **공통 C 헤더로 설계 (`include/protocol/packet_defs.h`, `extern "C"` 호환):** 10주차에 STM32 C 펌웨어에 **동일 헤더/C 소스를 그대로 공유**할 수 있도록 프로토콜 코어는 C11 호환 모듈(+ C++ 래퍼)로 작성.
  - 프레임 포맷 고정: `[SOF1=0xAA][SOF2=0x55][Len 1B (0~64)][Type 1B][Seq 1B][Payload 0~64B][CRC16_HI 1B][CRC16_LO 1B]` (`#pragma pack` 포인터 캐스팅 대신 명시적 시프트 직렬화로 정렬 UB 원천 차단).
  - `src/protocol/packet_parser.c` + `tests/test_packet_fuzz.cpp`: `WAIT_SOF1 → WAIT_SOF2 → READ_LEN → READ_HEADER → READ_PAYLOAD → READ_CRC` 바이트 단위 유한 상태 머신(FSM) 및 GoogleTest 100만 바이트 랜덤/분할 스트림 퍼징 테스트.
- **③ 실무에서 자주 터지는 함정 1가지:**
  - **페이로드 안에 우연히 `0xAA 0x55`(SOF 바이트)가 들어있을 때 생기는 동기 이탈(False SOF Lock):** 앞선 프레임이 노이즈로 깨진 직후 파서가 페이로드 중간의 `0xAA 0x55`를 새 패킷 시작점으로 착각하고 긴 `Len`(예: 250)을 읽어버리면 뒤따르는 정상 패킷 여러 개를 통째로 삼켜버립니다. 반드시 **`MAX_PAYLOAD_LEN`(예: 64B) 상한 검사**를 두어 초과 시 즉시 리셋하고, CRC 실패 시 버퍼 내 다음 `0xAA` 위치부터 재스캔(Sliding Resync)하거나 COBS 프레이밍과 비교 분석해야 합니다.
- **④ 학습자료(Docs/PPT) 핵심 도식 & 복습 질문 2개:**
  - **핵심 도식:** `PacketParser` 6단계 바이트 단위 상태 전이도(State Diagram) 및 1개 패킷이 `3B + 2B + 7B` 세 조각으로 쪼개져 유입되고 앞뒤에 노이즈 바이트(`0xFF 0xAA 0x12`)가 섞였을 때의 상태 추적 시퀀스.
  - **복습 질문 1:** "CRC-16을 썼다"는 말만으로 Linux와 STM32 양쪽 엔지니어가 각자 구현하면 체크섬 값이 달라지는 이유는 무엇이며, 반드시 일치시켜야 할 6가지 CRC 파라미터는 무엇인가?
  - **복습 질문 2:** C/C++ 구조체 포인터(`reinterpret_cast<PacketHeader*>(buf)`)를 네트워크/시리얼 바이트 배열에 직접 덮어씌우면 ARM/STM32에서 어떤 정렬(Alignment) 및 패딩 문제가 발생할 수 있는가?

---

### [7주차 / w07] Linux `termios` Raw Mode(`cfmakeraw`) + `O_NONBLOCK` + `epoll_wait` 비동기 UART 엔진
- **① 권장 1차 레퍼런스:**
  - Linux man-pages — `man 3 termios` (`cfmakeraw`, `cfsetspeed`, `tcsetattr`, `TCSANOW`), `man 7 epoll` (`epoll_create1`, `epoll_ctl`, `epoll_wait`)
  - Steve Friedl's Unixwiz.net Tech Tips — *Understanding UNIX termios VMIN and VTIME* (`http://www.unixwiz.net/techtips/termios-vmin-vtime.html`)
- **② 디렉터리·모듈 설계 포인트:**
  - `include/transport/linux_serial_port.hpp`: 파일 디스크립터(`int fd_`)와 `epoll_fd_`를 RAII로 감싸 소멸자에서 자동 `close()`(복사 금지, 이동 허용).
  - 초기화 표준 시퀀스: `open(path, O_RDWR | O_NOCTTY | O_NONBLOCK)` → `tcgetattr` → `cfmakeraw` (`ICANON`, `ECHO`, `IXON/IXOFF`, `ICRNL`/`OPOST` 전부 해제, `CLOCAL | CREAD`, `8N1`) → `VMIN = 0, VTIME = 0` → `tcflush(TCIOFLUSH)` → `tcsetattr` → `epoll` 등록.
  - `tools/pty_echo_bench.cpp`: `socat -d -d pty,raw,echo=0 pty,raw,echo=0` 가상 시리얼 쌍 위에서 비동기 송수신 처리량과 CPU 유휴율을 검증하는 도구.
- **③ 실무에서 자주 터지는 함정 1가지:**
  - **Canonical 모드의 `0x0D`(`\r`) → `0x0A`(`\n`) 자동 변조 및 `0x11`/`0x13`(XON/XOFF) 삼킴 버그:** `cfmakeraw()` 없이 기본 포트 설정으로 바이너리 패킷을 보내면, 페이로드나 CRC 값에 우연히 `13`(`0x0D`)이나 `17`(`0x11`)이 들어가는 순간 Linux 커널 TTY 계층이 바이트를 멋대로 바꿔치기하거나 전송을 멈춰버려 "특정 숫자에서만 가끔 CRC가 깨지는" 악성 유령 버그가 터집니다. 또한 블로킹 모드에서 `VMIN > 0, VTIME > 0`을 쓰면 `VTIME`이 첫 바이트 이후 바이트 간 타이머(Inter-byte timer)로 동작해 첫 바이트가 안 오면 영원히 멈추므로 반드시 `O_NONBLOCK` + `epoll_wait(timeout_ms)` 패턴을 써야 합니다.
- **④ 학습자료(Docs/PPT) 핵심 도식 & 복습 질문 2개:**
  - **핵심 도식:** Linux 커널 `tty / line discipline` 계층에서 Canonical 모드가 바이너리 바이트(`0x0D`, `0x03`, `0x11`)를 가로채 오염시키는 경로 vs `cfmakeraw()` + `O_NONBLOCK` + `epoll`이 유저스페이스 `PacketParser`로 무손실 전달하는 경로 비교도.
  - **복습 질문 1:** Linux 시리얼 프로그래밍에서 `write(fd, pkt, 16)`으로 16바이트 패킷을 한 번에 보냈더라도 수신 측 `read(fd, buf, 64)`가 16바이트를 한 번에 반환한다고 절대 가정하면 안 되는 이유는 무엇인가?
  - **복습 질문 2:** `open()` 시 `O_NOCTTY` 플래그를 빠뜨리면 데몬 프로세스가 특정 시리얼 디바이스를 열 때 어떤 치명적 부작용(제어 터미널 획득 및 `SIGHUP`/종료 시그널 전파)이 생길 수 있는가?

---

### [8주차 / w08] 신뢰성 제어 링크(Seq/ACK/재전송/Heartbeat) & Phase 1 SIL 수직 슬라이스 완성
- **① 권장 1차 레퍼런스:**
  - Stop-and-Wait ARQ(순번 `Seq` 중복 패킷 필터링 및 멱등성 설계) 표준 패턴 및 Linux `epoll` 타이머(`timerfd_create` 또는 타임아웃 루프) 매뉴얼
- **② 디렉터리·모듈 설계 포인트:**
  - `include/protocol/reliable_link.hpp`: 명령 송신 시 `Seq`(0~255 순환) 부여 → `pending_ack` 타이머(예: 25 ms) 등록 → 미수신/NACK 시 최대 3회 자동 재전송, 100 ms 주기 `CMD_HEARTBEAT` 자동 발행 및 상대방 마지막 유효 수신 시각 기반 링크 상태(`LINK_UP` / `LINK_DEGRADED` / `LINK_LOST`) 판정.
  - `apps/virtual_mcu_sil.cpp`: 실물 STM32가 도착하기 전 `socat` 반대편 포트에 붙어 동작하는 **가상 MCU SIL 에뮬레이터**. CLI 옵션(`--drop-rate 0.05 --corrupt-rate 0.05 --delay-ms 30`)으로 선로 노이즈와 지연을 주입하고 중복 `Seq` 명령 멱등성(Idempotency) 처리를 검증.
  - **주말 필수 준비:** `NUCLEO-F446RE`, `CP2102`, USB 로직 분석기, I2C IMU 센서, 2축 서보 팬-틸트 키트 및 외부 5V 어댑터 주문 완료.
- **③ 실무에서 자주 터지는 함정 1가지:**
  - **ACK만 유실되었을 때의 중복 명령 실행(Duplicate Execution):** 호스트가 보낸 명령을 MCU가 정상 실행하고 ACK를 보냈는데 노이즈로 **ACK 패킷만 깨진 경우**, 호스트는 타임아웃 후 같은 명령을 재전송합니다. MCU 측에 `last_processed_seq` 기록 필터가 없으면 "모터 10도 회전" 같은 상대 이동 명령이 두 번 실행됩니다. 제어 명령은 가급적 **절대 목표값(Idempotent Target State)**으로 설계하고 `Seq` 중복 시 액추에이터 재실행 없이 ACK만 재응답해야 합니다.
- **④ 학습자료(Docs/PPT) 핵심 도식 & 복습 질문 2개:**
  - **핵심 도식:** ① 명령 손실 시 타임아웃 재전송, ② ACK 손실 시 `Seq` 중복 검출 및 멱등 재응답, ③ 500 ms Heartbeat 두절 시 양단 `LINK_LOST / FAILSAFE` 진입을 한 장에 그린 **시퀀스 다이어그램(`sequenceDiagram`)**.
  - **복습 질문 1:** 실시간 제어 루프에서 재전송 중에 새로운 최신 비전 인터락 명령(`DANGER_STOP`)이 발생했을 때, 오래된 팬-틸트 추적 패킷의 재전송 큐를 어떻게 선점·폐기해야 하는가?
  - **복습 질문 2:** 하드웨어 입고 전에 만든 이 `virtual_mcu_sil` 에뮬레이터가 향후 40주차 GitHub Actions 클라우드 CI(실물 보드가 없는 환경)에서 어떤 핵심 가치를 발휘하는가?

---

### [9주차 / w09] `NUCLEO-F446RE` 브링업·회로도(UM1724) 판독 & `ReceiveToIdle_DMA` Circular DMA
- **① 권장 1차 레퍼런스:**
  - STMicroelectronics **UM1724** (*STM32 Nucleo-64 boards User Manual* — `USART2` ST-LINK VCP 솔더브리지 `SB13/SB14` vs `SB62/SB63` 회로도 및 Morpho 핀맵)
  - STMicroelectronics **RM0390** (*STM32F446xx Reference Manual* — DMA Controller & USART IDLE Line Interrupt) & **AN4031** (*Using the STM32F2, STM32F4 and STM32F7 Series DMA controller*)
  - `STM32CubeF4` 공식 예제: `Projects/STM32446E-Nucleo/Examples/UART/UART_ReceptionToIdle_CircularDMA` *(설치할 `STM32CubeIDE` / `STM32CubeF4` 최신 패치 버전 번호는 `[직접 확인 필요]`)*
- **② 디렉터리·모듈 설계 포인트:**
  - `firmware/stm32f446_ctrl/`: STM32CubeMX `.ioc` 파일을 Git에 함께 버전 관리하고, `/* USER CODE BEGIN ... */` 블록에는 얇은 호출만 둔 채 실제 비즈니스 로직은 **`firmware/stm32f446_ctrl/App/` 분리 디렉터리(`uart_dma_rb.c`, `app_main.c`)**에 격리해 CubeMX 코드 재생성 시 덮어쓰기 사고 방지.
  - `USART` RX DMA 스트림을 **`DMA_CIRCULAR`** 모드로 설정하고 `HAL_UARTEx_ReceiveToIdle_DMA(&huartX, dma_rx_buf, DMA_BUF_SIZE)` 호출 → `HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size)` 콜백에서 `write_idx = Size`만 원자적으로 갱신.
  - 디버그 핀 1개(GPIO Output)를 할당해 ISR 진입 시 High, 복귀 시 Low로 토글하도록 심어 **USB 로직 분석기(PulseView)**로 UART RX 파형과 ISR 실행 시간(µs)을 동시 캡처.
- **③ 실무에서 자주 터지는 함정 1가지:**
  - **Circular DMA 롤오버(Wrap-around) 경계에서의 인덱스 역전 버그 & `ORE` 에러 방치:** Circular DMA 버퍼(예: 256B) 끝(255)을 넘어 0번지로 되돌아갈 때 `Size`가 `old_pos`보다 작아지므로 `[old_pos .. 255]` 구간과 `[0 .. Size-1]` 두 구간으로 나누어 읽지 않으면 패킷이 잘립니다. 또한 노이즈나 초기 부팅 글리치로 UART 에러(`HAL_UART_ErrorCallback`: `ORE`, `FE`, `NE`)가 뜨면 HAL이 DMA 수신을 멈춰버리므로 에러 콜백에서 플래그 클리어 후 `HAL_UARTEx_ReceiveToIdle_DMA`를 즉시 재가동하고 에러 카운터를 올려야 합니다.
- **④ 학습자료(Docs/PPT) 핵심 도식 & 복습 질문 2개:**
  - **핵심 도식:** 256바이트 Circular DMA 링버퍼 위에서 **HT(128B 도달) · TC(256B 롤오버) · IDLE(가변 길이 패킷 종료 후 1프레임 유휴)** 세 이벤트가 발생할 때 `old_pos`와 `Size` 포인터가 이동하는 메모리 구조도 + 실제 PulseView 캡처 파형.
  - **복습 질문 1:** 921600 bps 고속 통신에서 바이트당 1회 발생하는 `HAL_UART_Receive_IT` 대신 `ReceiveToIdle_DMA`를 쓰면 초당 CPU 인터럽트 진입 횟수가 얼마나 줄어드는가(16바이트 패킷 초당 1,000회 수신 기준 정량 계산)?
  - **복습 질문 2:** `NUCLEO-F446RE` 회로도(UM1724)에서 기본 `USART2`(PA2/PA3)는 어디에 연결되어 있으며, 향후 Jetson 40-pin 헤더와 외부 핀으로 직결할 때는 어떤 `USART` 포트(예: `USART1` PA9/PA10 등)와 공통 GND 배선을 써야 충돌이 없는가?

---

### [10주차 / w10] STM32 C 패킷 파서·CRC-16 포팅 & Linux ↔ 실물 STM32 10만 패킷 스트레스 검증
- **① 권장 1차 레퍼런스:**
  - STMicroelectronics **AN4031** (DMA TX 비동기 전송 완료 콜백 및 버퍼 수명 관리)
  - Embedded C ISR 설계 규범 (ISR 내부 4대 금지 원칙, `volatile`의 한계, `.map` 파일 정적 메모리 분석)
- **② 디렉터리·모듈 설계 포인트:**
  - **코드 단일 소스 공유(Single Source of Truth):** 6주차에 작성한 C11 호환 `packet_defs.h`, `crc16.c`, `packet_parser.c`를 복사 붙여넣기 하지 않고 공통 경로(`common/protocol/`)로 참조해 Linux 호스트와 STM32 펌웨어가 100% 동일한 파서·CRC 코드를 컴파일하도록 구성.
  - STM32 송신부(`HAL_UART_Transmit_DMA`) 역시 스택 지역 변수 버퍼를 넘기지 않도록 정적 전용 TX 버퍼(`tx_dma_buf_`)와 `tx_busy` 완료 플래그(`HAL_UART_TxCpltCallback`)로 보호.
  - `tools/hw_link_stress.cpp`: Linux VM(USB 패스스루된 `CP2102` 또는 ST-LINK VCP, 921600 bps)에서 10만 패킷을 연속 발사해 RTT(p50/p95/p99/Max), 재전송 횟수, MCU 측 `dma_overrun_cnt`/`crc_err_cnt` 텔레메트리를 회수·검증.
- **③ 실무에서 자주 터지는 함정 1가지:**
  - **스택 지역 배열을 `HAL_UART_Transmit_DMA()`에 넘기는 수명(Lifetime) 버그:** 함수 안에 선언한 `uint8_t pkt[32];`를 비동기 DMA 송신에 넘기고 함수가 즉시 리턴하면, DMA 컨트롤러가 백그라운드에서 바이트를 다 밀어내기도 전에 다음 함수 호출이 해당 스택 메모리를 덮어써서 패킷 뒷부분과 CRC가 깨집니다! 비동기 DMA 송신 버퍼는 반드시 전역/정적(또는 전송 완료 시까지 잠기는 전용 더블 버퍼)에 두어야 합니다.
- **④ 학습자료(Docs/PPT) 핵심 도식 & 복습 질문 2개:**
  - **핵심 도식:** STM32 SRAM 메모리 맵(`.data`/`.bss`/Stack/Heap) 위에서 `DMA Controller`가 CPU 개입 없이 `rx_dma_buf_`와 `tx_dma_buf_`에 접근하는 버스 경로 및 스택 지역 변수를 DMA에 넘겼을 때 발생하는 스택 프레임 오염 타임라인.
  - **복습 질문 1:** ISR 내부에서 절대 호출하면 안 되는 4가지 연산은 무엇이며, 9~10주차 내 펌웨어 코드에서 이를 어떻게 구조적으로 차단했는가?
  - **복습 질문 2:** 향후 Cortex-M7(D-Cache 탑재 MCU)이나 Linux SoC로 확장할 때 DMA 버퍼에서 발생하는 캐시 일관성(Cache Coherency) 버그의 원인과 수신 후 Invalidate / 송신 전 Clean 처리 순서를 설명하라.

---

### [11주차 / w11] STM32 `FreeRTOS` 3태스크 아키텍처 전환 & TIM PWM 2축 서보·경보 구동
- **① 권장 1차 레퍼런스:**
  - FreeRTOS 공식 레퍼런스 (*Mastering the FreeRTOS Real Time Kernel* — `xTaskCreate`/`xTaskCreateStatic`, `vTaskDelayUntil`, Queue/TaskNotification, Mutex Priority Inheritance, `uxTaskGetStackHighWaterMark`)
  - STMicroelectronics **RM0390** — General-purpose Timers (`TIM2`~`TIM5` PWM Generation 모드, Prescaler/ARR/CCR 계산)
- **② 디렉터리·모듈 설계 포인트:**
  - **FreeRTOS 3태스크 역할·우선순위 설계 (`firmware/stm32f446_ctrl/App/rtos_tasks.c`):**
    1. `Task_SafetySupervisor` (Priority: **Highest**): 태스크 생존 비트마스크·Heartbeat 감시 및 Failsafe 출력 강제 오버라이드.
    2. `Task_CommParser` (Priority: **High**): UART RX 이벤트(`xTaskNotifyFromISR`) 수신 시 즉시 깨어나 Circular DMA 버퍼 파싱 → 공유 제어 목표 구조체 갱신 및 ACK/상태 응답.
    3. `Task_ActuatorSensor` (Priority: **AboveNormal**, `vTaskDelayUntil` **10 ms / 100 Hz 정주기**): 목표 팬-틸트 각도에 속도 제한(Slew-rate limit)을 걸어 `TIM` PWM(`50 Hz`, `500~2500 µs` 펄스폭) 레지스터(`__HAL_TIM_SET_COMPARE`) 갱신 및 상태 LED/부저 패턴 구동.
  - 공유 상태(`ControlTargetState`) 접근에는 Binary Semaphore 대신 **우선순위 상속(Priority Inheritance)이 내장된 FreeRTOS Mutex(`xSemaphoreCreateMutex`)** 적용.
  - **필수 하드웨어 보호:** 서보 모터 2개의 `VCC(5V)`는 절대 `NUCLEO` 보드 5V 핀에서 끌어 쓰지 말고 **외부 5V 어댑터**로 공급하며 `GND`만 보드와 공통 연결(서보 기동 전류 스파이크로 인한 MCU 브라운아웃 리셋 방지).
- **③ 실무에서 자주 터지는 함정 1가지:**
  - **FreeRTOS에서 `HAL_Delay()` 및 `vTaskDelay()` 오용으로 인한 제어 주기 드리프트와 SysTick 충돌:** FreeRTOS 활성화 시 기본 HAL 타임베이스를 `SysTick` 그대로 두면 인터럽트 우선순위 충돌이 나므로 CubeMX에서 **HAL Timebase Source를 별도 하드웨어 타이머(예: `TIM6` 또는 `TIM7`)로 분리**해야 합니다. 또한 정주기 모터/센서 루프에서 상대 지연인 `vTaskDelay(10)`를 쓰면 연산 시간만큼 주기가 계속 밀리므로 반드시 절대 시각 기준인 **`vTaskDelayUntil(&last_wake_time, pdMS_TO_TICKS(10))`**을 사용해야 합니다.
- **④ 학습자료(Docs/PPT) 핵심 도식 & 복습 질문 2개:**
  - **핵심 도식:** FreeRTOS 3개 태스크 + UART DMA ISR 간의 선점형 스케줄링 타임라인(`xTaskNotifyFromISR` → `portYIELD_FROM_ISR` 문맥 전환) 및 **우선순위 역전(Priority Inversion) 발생 시나리오와 Mutex Priority Inheritance 해결 과정 도식**.
  - **복습 질문 1:** FreeRTOS에서 일반 Binary Semaphore와 Mutex의 결정적 차이는 무엇이며, 왜 공유 제어 구조체 보호에 Mutex를 써야 우선순위 역전을 막을 수 있는가?
  - **복습 질문 2:** 임베디드 펌웨어에서 각 FreeRTOS 태스크의 스택 크기를 감으로 잡지 않고 정량적으로 검증해 Stack Overflow를 예방하는 방법은 무엇인가(`configCHECK_FOR_STACK_OVERFLOW` 및 High Water Mark)?

---

### [12주차 / w12] I2C IMU 충격 인터락 + EXTI E-Stop + Failsafe FSM & `IWDG` 하드웨어 워치독 완성
- **① 권장 1차 레퍼런스:**
  - STMicroelectronics **RM0390** — `I2C` 인터페이스, `EXTI`(외부 인터럽트), **`IWDG` (Independent Watchdog, LSI 32kHz 클럭 기반 Prescaler/Reload 계산 및 `RCC_CSR` 리셋 원인 플래그 판별)**
  - 사용 IMU 데이터시트 (예: InvenSense `MPU-6050` 또는 TDK `ICM-20948` 레지스터 맵 — `WHO_AM_I` 레지스터, 가속도계 Full-scale 설정 및 Raw→$g$ 변환)
- **② 디렉터리·모듈 설계 포인트:**
  - `firmware/stm32f446_ctrl/App/imu_driver.c`: 부팅 시 `WHO_AM_I` 레지스터 읽기로 센서 물리 연결 무결성 검증 후 100Hz 태스크에서 3축 가속도 읽기 → 합성 가속도 변화량(충격/전도 임계치 초과) 감지 시 즉시 인터락 플래그 세트(I2C 버스 행 방지를 위해 짧은 타임아웃 강제 및 실패 시 I2C 버스 리커버리 처리).
  - `firmware/stm32f446_ctrl/App/safety_fsm.c`: **`INIT → ARMED → ACTIVE → FAILSAFE(COMM_LOST / IMU_SHOCK) → ESTOP(EXTI_BTN)`** 결정론적 상태 전이 테이블.
    - `FAILSAFE` 또는 `ESTOP` 진입 시: 즉시 PWM을 안전 중립/정지 위치로 고정 + 적색 경보등 점등, 그리고 단순 Heartbeat 재수신만으로는 풀리지 않고 호스트의 명시적 **`CMD_CLEAR_FAULT` 해제 시퀀스**(물리 E-Stop 해제 확인 포함)가 와야만 `ARMED`로 복귀하도록 래치(Latch) 설계.
  - `IWDG` 설정(예: 타임아웃 200 ms): `Task_SafetySupervisor`가 `CommParser`와 `ActuatorSensor` 두 태스크의 주기적 생존 카운터 증가를 모두 확인했을 때만 `HAL_IWDG_Refresh()` 호출. 부팅 시 `RCC->CSR`의 `IWDGRSTF` 플래그를 읽어 직전 리셋이 워치독 리셋이었는지 진단 패킷으로 Linux에 보고.
- **③ 실무에서 자주 터지는 함정 1가지:**
  - **최고 우선순위 타이머/태스크에서 아무 조건 없이 `HAL_IWDG_Refresh()`만 호출하는 '무늬만 워치독' 안티패턴:** 하위 통신 태스크나 센서 태스크가 I2C 버스 락업이나 데드락으로 완전히 죽었는데도 상위 타이머 인터럽트가 혼자 워치독을 계속 kick하면 시스템은 영원히 복구되지 않습니다. 반드시 **모든 핵심 워커 태스크가 각자의 체크인 비트(Alive Bitmask)를 세웠을 때만** 감독 태스크가 비트를 클리어하며 `IWDG`를 kick해야 합니다.
- **④ 학습자료(Docs/PPT) 핵심 도식 & 복습 질문 2개:**
  - **핵심 도식:** 5상태 안전 FSM(`INIT / ARMED / ACTIVE / FAILSAFE / ESTOP`)의 전이 조건(Heartbeat > 500ms, IMU > Threshold, EXTI Falling Edge, `CMD_CLEAR_FAULT`) 다이어그램(`stateDiagram-v2`) + 호스트 케이블 단선 시점부터 물리 PWM 안전 전환까지의 **로직 분석기 실측 지연 파형**.
  - **복습 질문 1:** 통신 두절로 `FAILSAFE`에 빠진 로봇/장비가 통신선만 다시 꽂혔다고 해서 즉시 기존 마지막 이동 명령으로 재기동하면 왜 현장 안전사고가 나며, 래치(Latch) 복구 시퀀스를 어떻게 설계했는가?
  - **복습 질문 2:** STM32의 `IWDG`(Independent Watchdog)가 메인 시스템 클럭(HSE/PLL)이 고장 난 상황에서도 멈추지 않고 MCU를 리셋할 수 있는 하드웨어 클럭 구조상의 이유는 무엇인가?

---

# [Part 5] 취업 포트폴리오 & 기술면접 방어 전략

## 5.1 GitHub README 필수 8대 정량 벤치마크 지표 세트
1. **Sustained FPS (10분 연속 평균 / 최소):** OpenCV CPU 경로 대비 NVMM·VIC Zero-Copy 경로 비교
2. **End-to-End Latency (`p50 / p95 / p99 / Max`):** 캡처 타임스탬프 → 추론 → STM32 인터락 ACK 수신 전 구간 (`CLOCK_MONOTONIC`)
3. **5단계 Stage Breakdown (%):** 캡처 / 전처리 / 추론 / 후처리 / UART (`nsys` + `perf` FlameGraph)
4. **양자화 정확도 유지율 & 수치 정합성:** FP32 대비 FP16/INT8(혼합정밀도) mAP 유지율(≥97%) 및 `Polygraphy` Cosine Similarity
5. **소비전력 · 전성비(FPS/W) · 열평형 & 무스로틀링:** `tegrastats` 1시간 고부하 및 `oc1/oc2_event_cnt == 0`
6. **24시간 무중단 메모리 · 데몬 복구 안정성:** 워밍업 후 24시간 `VmRSS`·FD 단조 증가 `0` 및 `systemd` SW Watchdog 복구 시간(초)
7. **UART 제어 링크 무결성:** 추론 병행 중 10만 패킷 유실 `0%`, RTT `p99 ≤ 5 ms`, 노이즈 주입 시 CRC-16(`0x29B1`) 검출 `100%`
8. **물리 페일세이프 안전 정지 응답시간:** 호스트 `kill -9` / 단선 시 `≤ 500 ms` 물리 정지(USB 로직 분석기 파형 실측)

## 5.2 예상 압박 기술면접 5대 핵심 방어 축
1. **C++ 동시성·소유권:** 무제한 `std::queue`+`shared_ptr` 배제 이유(프레임 적체 지연·원자적 참조 카운트·힙 단편화), `volatile`의 한계와 ARM64 `acquire`/`release` 메모리 배리어 + `alignas(64)` False Sharing 차단 근거.
2. **Zero-Copy & INT8 정합성:** `NVMM`+`VIC` Silent Fallback 부재를 `perf` FlameGraph·`nsys`로 교차 입증한 과정, 무누수 대표 캘리브레이션셋(배치=1)과 민감 레이어 FP16 혼합 정밀도 폴백 근거.
3. **고속 UART·DMA·파서:** `ReceiveToIdle_DMA`를 통한 초당 인터럽트 급감 계산, Linux `cfmakeraw`+`O_NONBLOCK`+`epoll` 채택 이유(`VMIN`/`VTIME` 롤링 타이머 함정 회피), 조각 분할·False SOF·중복 `Seq` 멱등 복구 설계.
4. **이중 안전 계층:** Linux `systemd`(`sd_notify` + `/dev/watchdog` 단일 소유) 자가 치유와 STM32 독자 `FAILSAFE` FSM(500ms Heartbeat 타임아웃·IMU 충격·Alive Bitmask 조건부 `IWDG` kick)의 물리적 책임 분리.
5. **순수 C++ 코어 vs ROS 2 / RT 커널:** 안전 인터락 핫패스의 결정론적 p99 지연을 위한 순수 C++17 코어 격리와 비침투적 ROS 2 어댑터 분리 설계(39주차 QoS 지연 실측치 제시), 그리고 코어 피닝+`SCHED_FIFO`+이종 MCU(FreeRTOS) 역할 분담 근거.
