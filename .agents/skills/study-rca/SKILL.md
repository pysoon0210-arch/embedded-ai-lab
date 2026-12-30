---
name: study-rca
description: >-
  방금 겪은 빌드·런타임·Sanitizer 오류나 의도적 1줄 버그 역검증 결과를 5단 RCA 형식으로 troubleshooting.md에 추가.
  Use when the user invokes /study-rca (or /study:rca) with a target week and optional memo such as w03.
---

# Study RCA — 5단 근본 원인 분석(RCA) 및 역검증 기록

사용자가 요청한 대상 주차 및 메모 인자(`<wXX>`, 예: `w03`)에 대해 수행한다.
`GEMINI.md`의 트러블슈팅 규칙에 따라, 방금 겪고 해결한 빌드·링크·런타임·Sanitizer·하드웨어 통신 장애 또는 **의도적 1줄 버그 주입 역검증(Negative Test)** 결과를 5단 RCA 문서로 박제한다.

## 수행 절차
1. 현재 대화 맥락에서 방금 다룬 에러 로그, Sanitizer 출력, 디버깅 실험 과정, 또는 역검증 내용을 확인하라.
   - 만약 현재 세션 대화에 아직 구체적인 장애 로그나 역검증 내역이 없다면, 임의로 내용을 지어내지 말고 **에러 메시지·재현 조건·시도한 격리 실험 내용**을 먼저 알려달라고 짧게 요청한 뒤 대기하라.
2. 루트의 `troubleshooting.md` 파일을 확인하라.
   - 파일이 이미 존재하면 전체 또는 하단을 읽어 기존 RCA 일련번호(`RCA-wXX-01`, `RCA-wXX-02`...)와 서식을 유지하라.
   - 파일이 아직 없으면 상단에 `# Troubleshooting & 5-Step RCA Log` 헤더와 목차 규칙을 생성하라.
3. 아래 **5단 RCA 표준 템플릿**에 맞춰 기술면접에서도 즉시 인용 가능한 정밀도로 새 섹션을 `troubleshooting.md` 하단에 추가하라:

   - `## [RCA-<주차>-<순번>] <한 줄 핵심 장애/역검증 제목> (YYYY-MM-DD)`
   - **분류 태그:** `Build/CMake` | `Runtime/Logic` | `ASan/UBSan` | `TSan/Concurrency` | `Negative-Test (역검증)` | `UART/STM32/HW` 중 택1
   - **1. 증상 및 재현 조건 (Symptom & Reproduction):** 실행한 정확한 빌드/실행 명령어, 컴파일·Sanitizer 플래그, 발생한 에러 메시지·스택트레이스 핵심 줄 또는 이상 거동 수치
   - **2. 원인 가설 (Hypotheses):** 증상 직후 수립한 후보 원인 가설 2~3가지와 검증 우선순위
   - **3. 격리 계측 및 검증 증거 (Isolation & Evidence):** 가설을 기각/채택하기 위해 수행한 최소 재현 실험, Sanitizer 섀도 메모리/레이스 리포트, GDB/로그/로직 분석기/`perf` 실측 증거
   - **4. 근본 원인 (Root Cause):** 표면적 문법 실수가 아닌 메모리 수명·컴파일러/링커 동작·OS 커널·CPU 캐시/DMA 하드웨어 수준의 근본 원인 규명
   - **5. 해결 조치 및 재발 방지 (Fix & Prevention):** 수정한 파일·핵심 변경 요지(또는 역검증 버그 원복 확인) 및 향후 동일 결함을 자동 차단하는 단위 테스트/빌드 옵션/설계 불변식

4. 파일 저장 완료 후, `docs/progress.md`의 해당 주차 `5단 RCA / 트러블슈팅 링크` 항목에 복사해 넣을 한 줄 요약 링크 문구를 출력해 안내하라.
