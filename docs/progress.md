# Embedded Edge Vision AI + MCU 마스터 프로젝트 진행 기록 (`progress.md`)

> **프로젝트:** 오프라인 실시간 지능형 비전 감시·제어 시스템 (`Jetson Orin Nano Super` + `NUCLEO-F446RE`)
> **현재 진행 위치:** `w03` 완료 → **`w04` 착수 대기** (`/study:learn w04`)

---

## 1. 주차별 누적 대시보드 (Quick Status)

| 주차 | Phase | 핵심 주제 | 이론/퀴즈 (`notes.md`) | 구현 & Sanitizer 역검증 | 5단 RCA (`troubleshooting.md`) | 상태 |
| :---: | :---: | :--- | :---: | :---: | :---: | :---: |
| **w01** | Phase 1 | Modern CMake 타깃 전파 · `VirtualFrameBuffer` RAII · ASan/UBSan | 완료 | 경고 0건 + ASan/UBSan + 1줄 역검증 완료 | 링크 옵션 누락 장애 5단 RCA 완료 | **DONE** |
| **w02** | Phase 1 | `unique_ptr` 이동 전용 리팩토링 · `FILE*` 8B Deleter · HWC→NCHW 레이아웃 | 5/5 통과 | 이동 전용 `noexcept` + `.contiguous()` 증명 완료 | 완료 | **DONE** |
| **w03** | Phase 1 | `ScopedThread` & Bounded Drop-Oldest 큐 + TSan 검증 | 완료 (`notes.md`) | 경고 0건 + TSan/ASan/UBSan + 1줄 역검증 완료 | `[RCA-w03-01]`, `[RCA-w03-02]` 완료 | **DONE** |
| **w04** | Phase 1 | `std::atomic` (`acquire`/`release`) Lock-Free SPSC 링 버퍼 & False Sharing 방지 | 대기 | 대기 | 대기 | **NEXT** |

---

## 2. 기완료 주차 상세 이력 (중복 학습 금지 기준선)

### [w01] Modern CMake · RAII · Sanitizer 검증 (`DONE`)
- **빌드 시스템 (Modern CMake):**
  - 전역 플래그 오염을 유발하는 레거시 Makefile 패턴을 탈피하고 타깃 중심 Modern CMake(`target_include_directories`, `target_compile_options`, `target_link_options`의 `PUBLIC` · `PRIVATE` · `INTERFACE` 전파 경계) 구축.
  - 엄격한 컴파일러 경고 플래그 기반 **컴파일 경고 0건 클린 빌드** 확립.
- **메모리·자원 관리 (RAII & 방어적 설계):**
  - 스택 언와인딩(Stack Unwinding) 시에도 누수가 발생하지 않는 `640×480×3` `VirtualFrameBuffer` RAII 클래스 설계.
  - 암묵적 얕은 복사(Double Free 위험) 차단을 위한 복사 생성자·복사 대입 연산자 명시적 삭제(`= delete`) 및 방어적 CLI 인자 예외 처리 적용.
- **검증 및 5단 RCA 트러블슈팅:**
  - AddressSanitizer(섀도 메모리 매핑 및 Redzone 오염 감지 원리) / UndefinedBehaviorSanitizer 클린 패스 검증.
  - **의도적 1줄 버그 주입 역검증(Negative Test)**으로 Sanitizer 검출 동작 실증 및 컴파일/링크 단계 Sanitizer 옵션 불일치(링크 옵션 누락) 장애에 대한 **5단 RCA** 실습 완료.

### [w02] 스마트 포인터·소유권 설계 · 텐서 메모리 레이아웃 (`DONE`)
- **스마트 포인터 구조 및 소유권 규약 (확인 퀴즈 5/5 통과):**
  - `std::unique_ptr`(단독 소유권 · 8B Zero-overhead · `std::move` 명시적 이전) vs `std::shared_ptr`(공유 소유권 · 16B 포인터 쌍 + 제어 블록 동적 할당 + 원자적 참조 카운트 증감 비용) 메모리·성능 비교 완료.
  - `auto` 컴파일 타임 타입 추론 규칙(일반 비정적 멤버 변수 선언 불가, `static` 상수 예외), 비소유 접근 규약(`const T&`, `T*`), `.get()`(소유권 유지 비소유 포인터 반환) vs `.release()`(소유권 포기) 구분 확립.
  - 상태 없는 빈 Functor Custom Deleter(Empty Base Optimization 적용)를 활용해 C 리소스 핸들(`FILE*`)을 추가 크기 오버헤드 없는 **8바이트 RAII 객체**로 래핑.
  - `VirtualFrameBuffer` 내부 버퍼를 `std::unique_ptr<uint8_t[]>` 및 `std::make_unique` 기반으로 리팩토링(복사 `= delete`, 이동 생성/이동 대입 `noexcept = default`, `.get()` 읽기 전용 비소유 접근자 적용).
- **비전 텐서 메모리 레이아웃 (Python ↔ C++ 경계):**
  - `HWC` (Interleaved `uint8`, 픽셀 단위 RGB 인접) → `NCHW` (Planar `float32`, 채널 평면 분리) 바이트 배치 및 1D 선형 메모리 오프셋 수식 정립.
  - 메타데이터(shape)만 바꾸는 `reshape`와 축 순서·스트라이드(stride)를 바꾸는 `transpose`/`permute`의 메모리 동작 차이 규명.
  - `permute(2, 0, 1)` 직후 물리 메모리는 그대로인 채 스트라이드만 변경된 **비연속(Non-contiguous) 뷰**가 생성되는 원인과, C++ 포인터 전달 또는 raw `.bin` 파일 직렬화 전 **`.contiguous()` 호출이 필수인 이유**를 실험으로 증명 완료.

---

## 3. 주차별 상세 검증 누적 기록 (`w03`~)

### [w03] C++17 스레드 수명 관리(`ScopedThread`) & Bounded Drop-Oldest 큐 + TSan 검증 (`DONE`)
- **기간 / 완료일:** 2026-12-30
- **이론 학습 & 5문항 퀴즈:** `study/w03/notes.md` (5문항 채점 및 오개념 전원 교정 완료)
- **핵심 구현 산출물:**
  - `include/core/virtual_frame_buffer.hpp`, `src/core/virtual_frame_buffer.cpp`: `w02` 기준선(`640×480×3`, `unique_ptr<uint8_t[]>`, 복사 `= delete`, 이동 `noexcept = default`, 기본 생성자 제거) 복원
  - `include/core/scoped_thread.hpp`: 복사 `= delete`, 이동 생성/대입 `noexcept`, 이동 대입 시 선 `join()` 후 이관(`std::jthread` 정책), 소멸 시 `joinable()` 확인 후 자동 `join()` RAII 래퍼
  - `include/core/bounded_drop_oldest_queue.hpp`: `std::deque<T>` + 런타임 `capacity`(`0` 차단), `push(T&&)` 시 `std::optional<T> evicted`를 통한 Unlock-Before-Destroy(락 밖 0.9 MB 해제) + `notify_one()`, `pop()` 시 Predicate `cv.wait` + Immediate Abort + `std::in_place` 반환, `close()` 시 `mtx_` 보호 + `notify_all()`, `mutable std::mutex` 기반 조회 보호
  - `CMakeLists.txt`, `CMakePresets.json`: `asan-ubsan`(`build/asan-ubsan`) / `tsan`(`build/tsan`) / `release`(`build/release`) 프리셋 분리, ASan+TSan 동시 활성화 시 `FATAL_ERROR` 차단, 컴파일·링크 양쪽 전파
  - `tests/test_bounded_queue_stress.cpp`: 예외 언와인딩·이동 대입·Immediate Abort·다중 소비자 종료·120Hz vs 30Hz 600프레임 스트레스(2 ms 동시 폴링 `monitor` 포함) 검증 바이너리
- **합격 검증 기준 실측 결과 (Ubuntu Linux VM, GNU GCC `15.2.0`):**
  - [x] 컴파일 경고 0건 (`-Wall -Wextra -Werror -Wpedantic -Wconversion -Wsign-conversion -Wshadow`)
  - [x] ASan+TSan 동시 활성화 차단 확인 (`CMake Error at CMakeLists.txt:16`, 구성 단계 즉시 차단)
  - [x] Sanitizer 클린 패스: `ASan` + `LSan`(누수 0 B) + `UBSan` 오류 0건, `TSan`(`-fsanitize=thread -g -O1`) 레이스 0건
  - [x] 의도적 1줄 버그 주입 역검증 (Negative Test): `bounded_drop_oldest_queue.hpp:83` `lock_guard` 1줄 주석 처리 시 `WARNING: ThreadSanitizer: data race`(`push:46` Write vs `dropped_count:84` Read, `0x7fffffffdba8`) 검출 확인 후 원복 및 클린 복구 완료
  - [x] 정량 지표 실측치 (`640×480×3` ~0.9 MB, `Capacity=2`, 120Hz vs 30Hz, 600프레임 / ~5초):
    - **ASan+UBSan:** Produced `600` == Consumed `147` + Dropped `451` (`75.17%`) + Remaining `2` (`EXACT MATCH`), Max Size `2/2`, Queue Wait Latency `p50=12.32 ms`, `p95=16.39 ms`, `Max=17.52 ms`
    - **TSan (초회 / 원복 후):** Produced `600` == Consumed `144` + Dropped `454` (`75.67%`) + Remaining `2` (`EXACT MATCH`), Max Size `2/2`, Queue Wait Latency `p50=12.80~13.22 ms`, `p95=17.37~17.66 ms`, `Max=18.82~19.05 ms`
- **5단 RCA / 트러블슈팅 링크:**
  - `troubleshooting.md` 내 `[RCA-w03-01]` `dropped_count()` 락 1줄 누락 의도적 주입을 통한 TSan Data Race 역검증
  - `troubleshooting.md` 내 `[RCA-w03-02]` `.gitignore`의 `core` 패턴이 `include/core/`·`src/core/` 디렉터리를 무시한 소스 누락 장애
- **핵심 의사결정(Decision Log) & 차주 연결 메모:**
  - `close()` 정책으로 **Immediate Abort**를 선택하고 `close()` 내부 `queue_.clear()`를 생략해 종료 후 `size()`로 보존 불변식(`600 == Consumed + Dropped + Remaining`)을 오차 0 검증. `VirtualFrameBuffer`는 SRP를 유지하고 `TimestampedFrame` 래퍼로 감싸 `w05` `FrameEnvelope` 구조에 대비.
  - 차주(`w04`)에서는 `BoundedDropOldestQueue`를 기준선(Baseline)으로 삼아 `alignas(64)` + `memory_order_acquire`/`release` 기반 `LockFreeSpscQueue`와 1,000만 건 핸드오프 p50/p95/p99 지연시간 분포를 직접 비교한다.

---

## 4. 주간 누적 기록 템플릿 (`w04`부터 아래 블록을 복사해 상단에 누적)

```markdown
### [wXX] <주차 핵심 학습 주제> (`IN_PROGRESS` | `DONE`)
- **기간 / 완료일:** YYYY-MM-DD
- **이론 학습 & 5문항 퀴즈:** `study/wXX/notes.md` (초회 점수: X/5 → 보완 완료 여부)
- **핵심 구현 산출물:**
  - `경로/파일명`: 핵심 설계 결정(소유권·동시성·메모리 레이아웃·상태 머신 포인트) 한 줄 요약
- **합격 검증 기준 실측 결과:**
  - [ ] 컴파일 경고 0건 (`-Wall -Wextra -Werror`)
  - [ ] Sanitizer 클린 패스 (`ASan` / `UBSan` / `TSan` 해당 항목)
  - [ ] 의도적 1줄 버그 주입 역검증 (Negative Test 검출 확인)
  - [ ] 정량 지표 실측치: <지연시간 p50/p95/p99, 처리량, 드롭/에러 카운트, 로직 분석기 파형 수치 기입>
- **5단 RCA / 트러블슈팅 링크:**
  - `troubleshooting.md` 내 `[RCA-wXX-01]` <한 줄 요약>
- **핵심 의사결정(Decision Log) & 차주 연결 메모:**
  - 선택한 트레이드오프 한 줄 요약 및 다음 주차(`wYY`) 진입 전 유의사항
```
