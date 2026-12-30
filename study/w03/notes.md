# [w03] C++17 스레드 수명 관리(`ScopedThread`) & Bounded Drop-Oldest 큐 + TSan 검증

> **학습 완료일:** 2026-12-28
> **5문항 확인 퀴즈 결과:** 5문항 채점 및 오개념 보완 완료 (초회: 부분 정답 5 / 오답 세부 항목 전원 교정 완료)
> **다음 단계:** `/prep w03` (모듈 청사진 · 합격 체크리스트 · 착수 전 설계 질문 3가지)

---

## 1. 핵심 원리 요약 (C·OS 대조 및 커널 동작)

### 1.1 스레드 수명 관리 (`pthread` vs `std::thread` vs `ScopedThread`)
- Linux의 `std::thread`는 NPTL `pthread_create`를 래핑하며, 내부 `clone(2)` 시스템 콜로 가상 주소 공간과 힙은 공유하되 독립 유저 스택(기본 8MB `mmap`)과 TLS를 할당한다.
- **C++17 `std::thread`의 Fail-fast 정책:** `joinable() == true` 상태로 `~thread()` 소멸자에 진입하거나, 이미 `joinable() == true`인 객체에 이동 대입(`operator=(thread&&)`)을 수행하면 즉시 **`std::terminate()`(`SIGABRT`)로 프로세스 전체가 강제 종료**된다.
- **`detach()` 금지:** 백그라운드 스레드의 수명 추적이 불가능해져 지역 변수나 공유 큐가 파괴된 뒤 접근하는 **Use-After-Free(UAF)**를 유발한다.
- **`ScopedThread` RAII 목적:** 예외 발생(스택 언와인딩)이나 조기 `return` 경로에서도 소멸자가 `if (thread_.joinable()) thread_.join();`을 결정적으로 수행하도록 보장한다.

### 1.2 상호 배제와 `futex(2)` (Fast Path vs Slow Path)
- `std::mutex`는 유저 공간의 4바이트 정수 상태값(`0`: Unlocked, `1`: Locked, `2`: Contended)과 Linux `futex(2)`로 동작한다.
- **무경합 고속 경로 (Fast Path):** 아무도 락을 잡지 않은 상태면 커널 시스템 콜 없이 CPU 원자적 CAS 명령어(x86-64 `lock cmpxchg`, ARM64 `ldxr`/`stxr` 또는 `casal`)와 Acquire 배리어로 `0 -> 1` 전환 후 즉시 통과한다.
- **경합 저속 경로 (Slow Path):** 이미 점유 중이면 상태를 `2`로 바꾸고 `futex(FUTEX_WAIT)` 시스템 콜을 호출해 커널 대기 큐에서 수면한다. 락 해제 시 Release 배리어 후 대기자가 있을 때만 `futex(FUTEX_WAKE)`를 호출한다.
- **`std::unique_lock` 필수 이유:** `cv.wait(lock)`은 수면 직전 뮤텍스를 풀고(`unlock`), 기상 직후 다시 잠가야(`lock`) 하므로 수동 잠금·해제를 지원하지 않는 `std::lock_guard`는 사용할 수 없다.

### 1.3 120Hz 생산자 vs 30Hz 소비자 — Drop-Oldest 정책
- `640×480×3 = 921,600 B`(~0.9MB) 프레임을 120Hz로 생산하고 30Hz로 소비하면 매초 90프레임(~83MB/s)의 속도 비대칭이 발생한다.
- **무제한 FIFO 큐:** 메모리 폭증(OOM) + 수 초 이상 과거 프레임 추론(제어 실패).
- **용량 N=2 Bounded Drop-Oldest 큐:** 큐가 가득 찬 상태에서 새 프레임이 오면 가장 오래된 프레임을 폐기(`dropped_count_++`)하고 최신 프레임을 `std::move` 삽입하여 **메모리 상수 고정 + 항상 33.3ms 이하 최신 프레임 유지**를 달성한다.
- **프레임 보존 불변식:**
  $$\text{Produced} = \text{Consumed} + \text{Dropped} + \text{RemainingInQueue}$$

### 1.4 `VirtualFrameBuffer&&` (`std::unique_ptr`) vs `std::shared_ptr`
- **메모리 레이아웃:** `unique_ptr`는 8B 원시 포인터 1개(제어 블록 없음). 이동 시 0.9MB 픽셀 복사 없이 8B 주소 대입 + 원본 `nullptr` 처리로 완료. `shared_ptr`는 16B 포인터 쌍 + 힙 제어 블록(Control Block) 오버헤드 존재.
- **멀티코어 비용:** `shared_ptr` 복사·소멸마다 참조 카운트에 원자 명령어(x86-64 `lock xadd`, ARM64 `ldaxr`/`stlxr` 또는 `ldaddal`)가 실행되며, 생산자·소비자 코어 간 동일 64B 캐시 라인이 무효화·왕복하는 **Cache Line Bouncing**을 유발한다.
- **소유권 불변식:** `shared_ptr`의 원자적 참조 카운트는 **제어 블록의 수명만 보호**할 뿐 픽셀 데이터 내부의 동시 읽기/쓰기 데이터 레이스는 막지 못한다. `&&` 이동은 어느 시점이든 단일 스레드 단독 소유를 타입 수준에서 강제한다.

---

## 2. 1차 레퍼런스 핵심 시그니처 & 규약 요약

### `std::thread` (`<thread>`)
```cpp
thread() noexcept;
template<class F, class... Args> explicit thread(F&& f, Args&&... args);
thread(const thread&) = delete;
thread& operator=(const thread&) = delete;
thread(thread&& other) noexcept;
thread& operator=(thread&& other) noexcept; // *this가 joinable()이면 std::terminate()!
~thread();                                  // joinable()이면 std::terminate()!
bool joinable() const noexcept;
void join();                                // 오류 시 std::system_error (EDEADLK, EINVAL)
```

### `std::condition_variable::wait` 표준 등가 동작 (`<condition_variable>`)
```cpp
template <typename Predicate>
void condition_variable::wait(std::unique_lock<std::mutex>& lock, Predicate pred) {
    while (!pred()) {   // 가짜 기상(Spurious Wakeup) 및 도난 기상(Stolen Wakeup) 재검사
        wait(lock);     // 원자적 unlock + 커널 수면 진입 → 기상 후 lock 재획득
    }
}
```

### ISO C++ Core Guidelines (`CP.Concurrency`)
- **`CP.4`:** 원시 스레드 대신 태스크·데이터 흐름 단위로 설계하라.
- **`CP.20`:** 수동 `lock()`/`unlock()` 금지, RAII 락(`lock_guard`, `unique_lock`)만 사용하라.
- **`CP.25`:** 원시 `std::thread` 대신 소멸 시 자동 조인하는 `ScopedThread`(`std::jthread` 개념)를 사용하라.
- **`CP.26`:** `detach()`를 금지하라.
- **`CP.42`:** 조건식(Predicate) 없이 `cv.wait(lock)`을 호출하지 마라.

---

## 3. 실무 함정 방어 패턴 & 불변식

### 3.1 Spurious / Stolen Wakeup 및 Lost Wakeup 방어
```cpp
// 소비자 대기 패턴 (Predicate에 데이터 존재와 종료 플래그 병기)
std::unique_lock<std::mutex> lock(mtx_);
cv_.wait(lock, [this] {
    return !queue_.empty() || closed_;
});

// 종료 정책 분기 (wait 직후 if 한 줄로 결정)
// - Drain(잔여 프레임 끝까지 소비 후 종료): if (queue_.empty()) return std::nullopt;
// - Immediate Abort(즉시 폐기·종료):       if (closed_) return std::nullopt;
```

```cpp
// 종료 알림 패턴 (반드시 동일한 mtx_ 잠금 안에서 상태 수정 후 락 해제 뒤 notify_all)
void close_pattern() {
    {
        std::lock_guard<std::mutex> lock(mtx_);
        closed_ = true;
    }
    cv_.notify_all(); // 대기 중인 모든 소비자를 깨워 Hang 방지
}
```
- **핵심 불변식:** `cv.wait`의 Predicate에 참여하는 상태 변수는 설령 `std::atomic`이라도 **쓰기 시점에 반드시 동일한 `std::mutex`로 보호**해야 `조건 확인 → 수면 진입` 사이의 Lost Wakeup 틈을 원천 봉쇄할 수 있다.
- **`notify_one()` vs `notify_all()`:** `push()` 직후에는 Thundering Herd 방지를 위해 `notify_one()`, `close()` 직후에는 모든 대기 소비자 종료를 위해 반드시 `notify_all()`을 호출한다.

### 3.2 멤버 선언 순서와 수명 대칭 (UAF 방지)
- C++ 클래스 멤버는 **선언 순서(위→아래)**대로 생성되고 **선언 역순(아래→위)**으로 소멸된다.
- 공유 자원(`BoundedDropOldestQueue`)을 스레드(`ScopedThread`)보다 **반드시 먼저 선언**해야, 생성 시 초기화된 큐를 워커가 참조하고, 소멸 시 `~ScopedThread()`가 `join()`을 완료한 뒤 `~queue_()`가 안전하게 파괴된다.
- 생성자 초기화 리스트 순서도 멤버 선언 순서와 일치시켜 `-Wreorder` 경고를 방지한다.

### 3.3 ASan vs TSan 분리 및 빌드 플래그
- **동시 링크 불가 이유:** ① 두 도구 모두 프로세스 기동 시 거대 가상 주소 영역에 서로 배타적인 공식으로 `mmap` 섀도 메모리를 매핑하며, ② `malloc`/`free` 할당자와 메모리 접근 계측 런타임을 각각 독점 가로채기(Interception)한다.
- **CMake 분리 전략:** `CMakePresets.json`에서 `asan-ubsan`(`build/asan-ubsan`)과 `tsan`(`build/tsan`) 프리셋을 분리하고, `CMakeLists.txt`에서 동시 활성화 시 `FATAL_ERROR` 차단 및 `target_compile_options`·`target_link_options` 양쪽 모두에 전파한다.
- **TSan 필수 플래그:** `-fsanitize=thread -g -O1` (`-g`: 정확한 파일·라인·스택 트레이스 출력, `-O1`: 5~15배 계측 오버헤드 완화 + 스택 트레이스 보존. 알파벳 대문자 `O` 주의).
- **GDB 실행 팁:** TSan 바이너리를 GDB로 실행할 때 ASLR 비활성화로 인한 섀도 `mmap` 실패를 피하려면 `gdb -ex 'set disable-randomization off' --args ./target`을 사용한다.

---

## 4. 5문항 퀴즈 오답·보완 노트 (복습 체크리스트)

1. **Lost Wakeup 인터리빙 (1번):** `wait(lock, pred)`의 `① 조건 확인`과 `② 수면 진입` 사이에 락을 잡지 않은 `close()` 스레드가 끼어들어 `closed_ = true` + `notify_all()`을 먼저 실행하면, 알림이 허공에 증발해 소비자가 영구 데드락에 빠진다. `std::atomic`은 쓰기 가시성만 보장할 뿐 인터리빙 틈을 막지 못하므로 반드시 `mtx_` 잠금이 필요하다.
2. **소멸 순서 버그는 Double Free가 아닌 UAF (2번):** `~ScopedThread()`는 큐를 해제하지 않고 `join()`만 호출한다. `queue_`가 `consumer_`보다 아래에 선언되면 `~queue_()`가 먼저 실행된 뒤 살아있는 워커 스레드가 파괴된 큐를 참조하는 **Use-After-Free(UAF)**가 발생한다.
3. **`shared_ptr` 성능 병목의 본질 (3번):** `unique_ptr`도 픽셀 본체는 힙 할당이지만, 큐 핸드오프 시 제어 블록 추가 할당이 없고 무엇보다 **멀티코어 간 원자적 참조 카운트 증감(`lock xadd` / `ldaxr`·`stlxr`)과 캐시 라인 바운싱**이 0회라는 점이 핵심이다.
4. **`close()` 알림 범위와 드레인 분기 (4번):** `close()`에서 `notify_one()`을 쓰면 다중 소비자 중 1명만 깨고 나머지가 Hang된다(`notify_all()` 필수). Drain vs Immediate Abort는 `wait` 전 검사가 아니라 `cv.wait` 직후 `if (queue_.empty())` vs `if (closed_)` 한 줄 차이로 결정된다.
5. **TSan 플래그 및 CMake 전파 (5번):** `-01`이 아니라 알파벳 O인 `-O1`이며, `-g`(심볼/스택 트레이스)와 `-O1`(오버헤드 완화)을 함께 쓰고 프리셋별 `binaryDir` 분리 및 컴파일/링크 양쪽 전파를 지켜야 한다.
