# Troubleshooting & 5-Step RCA Log (`troubleshooting.md`)

> 모든 빌드·링크·런타임·Sanitizer·하드웨어 장애 및 의도적 1줄 버그 역검증(Negative Test)을 5단 RCA 형식으로 누적 기록합니다.

---

## [RCA-w03-01] `dropped_count()` 락 1줄 누락 의도적 주입을 통한 TSan Data Race 역검증 (2026-12-30)

- **분류 태그:** `Negative-Test (역검증)` / `TSan/Concurrency`

### 1. 증상 및 재현 조건 (Symptom & Reproduction)
- **환경:** Ubuntu Linux VM, GNU GCC `15.2.0`, CMake 프리셋 `tsan` (`-fsanitize=thread -g -O1`, `-Wall -Wextra -Werror -Wpedantic -Wconversion -Wsign-conversion -Wshadow`)
- **재현 절차:**
  1. `include/core/bounded_drop_oldest_queue.hpp:83`의 `dropped_count() const` 내부 `std::lock_guard<std::mutex> lock(mtx_);` 1줄을 의도적으로 주석 처리.
  2. `cmake --build --preset tsan && ./build/tsan/test_bounded_queue_stress` 실행.
- **관측 증상:** 기능 테스트 출력 자체는 `ALL w03 TESTS PASSED.`로 통과하는 것처럼 보였으나, ThreadSanitizer 런타임이 즉시 Data Race 경고 1건을 검출하며 비정상 리포트를 출력함:
  ```text
  WARNING: ThreadSanitizer: data race (pid=4200)
    Write of size 8 at 0x7fffffffdba8 by thread T9 (mutexes: write M0):
      #0 push .../include/core/bounded_drop_oldest_queue.hpp:46
      #1 operator() .../tests/test_bounded_queue_stress.cpp:263
    Previous read of size 8 at 0x7fffffffdba8 by thread T7:
      #0 dropped_count .../include/core/bounded_drop_oldest_queue.hpp:84
      #1 operator() .../tests/test_bounded_queue_stress.cpp:210
    Location is stack of main thread.
  SUMMARY: ThreadSanitizer: data race .../include/core/bounded_drop_oldest_queue.hpp:46 in push
  ThreadSanitizer: reported 1 warnings
  ```

### 2. 원인 가설 (Hypotheses)
1. **(채택 후보)** 생산자 스레드(`T9`)가 `mtx_`(M0)를 잠근 채 `dropped_count_`를 증가(`++dropped_count_`)시키는 동안, 관측 스레드(`T7`)가 `mtx_` 없이 동일 8바이트 주소(`0x7fffffffdba8`)를 읽어 Happens-Before 관계가 성립하지 않아 C++17 Data Race(UB)가 발생했다.
2. **(기각 후보)** `monitor` 스레드의 `std::atomic` 변수(`last_observed_drops`) 자체의 메모리 오더링 문제일 수 있다 → 스택 트레이스 대상 주소가 `main` 스택 위 `BoundedDropOldestQueue::dropped_count_`(offset `+0xB0` from `M0` at `0x7fffffffdaf8`)의 일반 `std::size_t` 8바이트임을 확인해 기각.

### 3. 격리 계측 및 검증 증거 (Isolation & Evidence)
- **사전 기준선(정상 코드, `tsan` 프리셋):** 경고 0건, `600 == 144 + 454 + 2` (EXACT MATCH), `p50=12.80 ms, p95=17.37 ms, Max=19.05 ms`.
- **1줄 주입 후 (`git diff`로 단일 1줄 변경만 격리):**
  - `T9`(120Hz 생산자)는 `M0`를 보유한 Write(`bounded_drop_oldest_queue.hpp:46`), `T7`(2ms 폴링 모니터)는 **보유 뮤텍스 목록이 비어 있는** Read(`bounded_drop_oldest_queue.hpp:84`)로 TSan Vector Clock이 동시 비동기화 접근을 정확히 지목.
  - 특히 `ALL w03 TESTS PASSED.`가 함께 출력되었다는 사실이, **단위 기능 테스트만으로는 멀티스레드 데이터 레이스(UB)를 전혀 잡을 수 없음**을 실증.
- **원복 검증 (`git checkout -- include/core/bounded_drop_oldest_queue.hpp` 후 재빌드·실행):** TSan 경고 0건 복구 (`600 == 144 + 454 + 2`, `p50=13.22 ms, p95=17.66 ms, Max=18.82 ms`).

### 4. 근본 원인 (Root Cause)
- C++ 메모리 모델에서 둘 이상의 스레드가 동일 비원자(non-atomic) 메모리 위치(`std::size_t dropped_count_`, 8B)에 접근하고 그중 하나 이상이 쓰기일 때, 모든 접근 스레드가 공통 동기화 수단(동일 `std::mutex` 또는 `std::atomic`)으로 Happens-Before 순서를 수립하지 않으면 **미정의 동작(Data Race)**이 된다. 쓰기 측(`push`)만 뮤텍스를 잡아도 읽기 측(`dropped_count`)이 뮤텍스를 생략하면 컴파일러의 레지스터 캐싱/재배치 및 CPU 스토어 버퍼 가시성 불일치를 막을 수 없다.

### 5. 해결 조치 및 재발 방지 (Fix & Prevention)
- **해결 조치:** `include/core/bounded_drop_oldest_queue.hpp:83`의 `std::lock_guard<std::mutex> lock(mtx_);`를 원복하고 `tsan` / `asan-ubsan` 양쪽 프리셋 클린 패스 재확인.
- **재발 방지:**
  1. `CMakePresets.json`에서 `tsan`과 `asan-ubsan`을 독립 `binaryDir`로 분리하고, `CMakeLists.txt:16`에서 동시 활성화 시 `FATAL_ERROR`로 구성 단계 차단 검증 완료.
  2. 스트레스 테스트(`tests/test_bounded_queue_stress.cpp`)에 2 ms 주기 동시 폴링 `monitor` 스레드를 상시 포함하여, 향후 어떤 조회 메서드에서라도 락이 누락되면 TSan 회귀 실행 시 즉시 검출되도록 구조화.

---

## [RCA-w03-02] `.gitignore`의 `core` 패턴이 `include/core/`·`src/core/` 디렉터리를 무시한 소스 누락 장애 (2026-12-30)

- **분류 태그:** `Build/CMake`

### 1. 증상 및 재현 조건 (Symptom & Reproduction)
- **증상:** Windows에서 `git add . && git commit` 수행 후 `git show --stat HEAD`를 점검한 결과, 디스크에 존재하는 `include/core/*.hpp` 3개와 `src/core/virtual_frame_buffer.cpp`가 커밋 목록에서 통째로 누락됨(`tests/test_bounded_queue_stress.cpp`만 포함).
- **재현 조건:** `.gitignore`에 Linux 크래시 덤프 무시용 단독 규칙 `core`가 존재하는 상태에서 `include/core/` 또는 `src/core/` 하위 파일을 `git add .`로 스테이징.

### 2. 원인 가설 (Hypotheses)
1. **(채택 후보)** `.gitignore`의 `core` 규칙이 크래시 덤프 파일뿐 아니라 이름이 `core`인 디렉터리(`include/core/`, `src/core/`)까지 매칭하여 하위 파일 전체를 무시했다.
2. **(기각 후보)** 파일이 다른 경로에 저장되었거나 권한 문제로 Git이 읽지 못했다 → `Get-ChildItem -Recurse include, src`로 4개 파일 모두 정상 존재 확인해 기각.

### 3. 격리 계측 및 검증 증거 (Isolation & Evidence)
- `git check-ignore -v include/core/scoped_thread.hpp src/core/virtual_frame_buffer.cpp` 실행 결과:
  ```text
  .gitignore:94:core	include/core/scoped_thread.hpp
  .gitignore:94:core	src/core/virtual_frame_buffer.cpp
  ```
- 수정 후 동일 명령 재검증:
  - `git check-ignore -v core` → `.gitignore:95:core` (루트 크래시 덤프 파일은 계속 무시)
  - `git status -s -u` → `include/core/*.hpp` 3개 및 `src/core/virtual_frame_buffer.cpp` 모두 정상 추적 확인.

### 4. 근본 원인 (Root Cause)
- Git의 `.gitignore` 매칭 규칙에서 슬래시 없는 패턴 `core`는 저장소 내 모든 깊이의 **파일과 디렉터리 둘 다**에 일치하며, 부모 디렉터리(`core/`)가 무시되면 Git은 성능상 그 하위 파일들을 탐색하지 않는다.

### 5. 해결 조치 및 재발 방지 (Fix & Prevention)
- **해결 조치:** `.gitignore`의 `core` 규칙 바로 아래에 디렉터리 제외 예외 `!core/`를 추가하고, 누락되었던 `include/core/` 및 `src/core/` 파일을 커밋(`2f4967e`)에 포함해 Ubuntu VM에서 정상 빌드 검증 완료.
- **재발 방지:** 새 서브디렉터리 추가 시 `git status -u` 및 `git show --stat HEAD`로 핵심 소스 트리(`include/`, `src/`, `tests/`) 반영 여부를 확인하고, `/git-ship` 사전 감사 절차에서 필수 추적 파일 누락을 점검한다.
