---
name: git-ship
description: >-
  금지 산출물 유입 및 학습 노트·진도표 갱신 여부를 사전 감사하고, 승인 후에만 git add/commit/push 실행.
  Use when the user invokes /git-ship (or /git:ship) with a target week such as w03.
---

# Git Ship — 출하 전 품질·보안 감사(Pre-ship Audit) 및 승인 기반 커밋·푸시

사용자가 요청한 출하 대상 주차 인자(`<wXX>`, 예: `w03`)에 대해 아래 절차를 순서대로 엄격히 수행하라.

## Step 0: 실시간 Git 상태 스냅샷 수집
터미널 명령 도구(`run_command`)를 사용하여 저장소 루트에서 아래 3가지 상태를 먼저 조회하라.
- `git status --short`
- `git diff --stat`
- `git log -n 5 --oneline`

## 사전 감사 및 커밋 제안 절차 (순서 엄수)
1. **[Gate 1] 커밋 금지 산출물 유입 검사:**
   - 변경/미추적 파일 목록에 `build/`, `build-*/`, `cmake-build-*/`, `.venv/`, `venv/`, 대용량 데이터·모델·엔진 바이너리(`*.bin`, `*.pt`, `*.pth`, `*.onnx`, `*.engine`, `*.dxnn`, `*.calib`), 프로파일링/덤프(`*.nsys-rep`, `*.qdrep`, `perf.data*`, `core`, `vgcore.*`), 빌드 바이너리(`*.elf`, `*.o`, `*.exe`)가 단 하나라도 포함되어 있는지 검사하라.
   - 유입이 발견되면 **즉시 출하 보류(FAIL)** 판정을 내리고 `.gitignore` 보완 또는 `git rm --cached` / 파일 정리 방법을 먼저 안내하라.
2. **[Gate 2] 주간 필수 문서 완결성 검사:**
   - 대상 주차(`<wXX>`)에 대해 ① `study/<wXX>/notes.md` 파일이 존재하고 비어 있지 않은지, ② `docs/progress.md`에 `<wXX>` 주차 진행/완료 결과와 검증 수치가 갱신되어 있는지 실제 파일을 읽어 확인하라(필요 시 `troubleshooting.md` RCA 누락 여부도 함께 점검).
   - 누락된 문서가 있으면 어떤 항목을 먼저 채워야 하는지 구체적으로 경고하라.
3. **[Gate 3] 스테이징 대상 확정 및 Conventional Commits 메시지 제안:**
   - Gate 1~2 점검 결과 표(`PASS` / `WARN` / `FAIL`)를 먼저 출력하라.
   - 최근 커밋 히스토리 스타일과 변경 내역을 반영해, 스테이징할 정확한 파일 목록과 **Conventional Commits** 규격의 커밋 메시지(제목 1줄 + 본문 핵심 구현·Sanitizer/정량 검증 요약 bullet)를 코드 블록으로 제안하라.
4. **[Hard Rule] 명시적 승인 전 실행 절대 금지:**
   - **이번 응답에서는 절대 `git add`, `git commit`, `git push` 명령을 실행하지 마라.**
   - 마지막 줄에 `"제안한 파일 목록과 커밋 메시지로 git add -> commit -> push를 진행할까요? (승인 시 실행)"`이라고 묻고 대기하라.
   - 다음 턴에 사용자가 명시적으로 승인한 경우에만 지정된 파일만 안전하게 `git add`한 뒤 `git commit` 및 `git push`를 실행하고 원격 반영 결과를 보고하라.
