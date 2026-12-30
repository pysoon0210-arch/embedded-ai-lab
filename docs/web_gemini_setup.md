# 웹 Gemini (`gemini.google.com`) **스킬(Skills)** 양방향 자동화 가이드

최신 웹 Gemini의 **맞춤설정 → 스킬(Skills)** 기능(`스킬 이름` / `설명` / `요청사항` 3칸 구조)에 우리 프로젝트 헌장(`GEMINI.md`)과 `/learn`, `/prep`, `/rca`, `/review` 워크플로우를 등록하고 로컬 파일과 동기화하는 가이드입니다.

---

## 1. 최초 1회 세팅: 웹 Gemini `스킬(Skill)` 등록 (약 1분)

 먼저 터미널에서 아래 명령을 실행하면 **3번 칸(`요청사항`)에 들어갈 통합 지침 본문**이 클립보드에 자동 복사됩니다(동시에 `build/web_sync/SKILL_REQUEST_INSTRUCTIONS.md` 파일로도 생성됨).

```powershell
# Windows PowerShell (어느 폴더에서 열었든 바로 동작하는 절대 경로 명령)
powershell -ExecutionPolicy Bypass -File "C:\Users\pysoo\embedded-ai-lab\tools\web_sync.ps1" skill

# Ubuntu Linux VM / WSL
# python3 ~/embedded-ai-lab/tools/web_sync.py skill
```

이제 `https://gemini.google.com` → 좌측 **맞춤설정(Customize) / 스킬(Skills)** → **스킬 만들기** 화면의 3개 입력칸에 아래와 같이 넣습니다.

1. **스킬 (이름):**
   ```text
   embedded-ai-lab
   ```
   *(채팅창에서 `/embedded-ai-lab` 또는 `@embedded-ai-lab`으로 직접 호출하거나 자동 실행될 식별자입니다.)*

2. **설명 (Description — *Gemini가 이 스킬을 언제 켤지 판단하는 핵심 트리거*):**
   ```text
   embedded-ai-lab 프로젝트의 주차별 학습(/learn, /prep, /rca, /review 및 w01~w52 언급, [WEB_SYNC_CONTEXT] 번들 입력), C++17·Embedded Linux·TensorRT·STM32 원리 학습 및 5문항 확인 퀴즈 출제·채점, 구현 전 설계 점검, 시니어 Red-team 코드 리뷰, 5단 RCA 트러블슈팅을 수행할 때 사용합니다.
   ```

3. **요청사항 (Instructions):**
   - 방금 클립보드에 복사된 내용(`build/web_sync/SKILL_REQUEST_INSTRUCTIONS.md` 전체)을 **`Ctrl + V`**로 붙여넣고 **저장**합니다.
   - *(만약 화면에 참조 파일 첨부 버튼이 있다면 `docs/roadmap.md`, `docs/guides/w03_w12.md`를 첨부해도 좋으며, 첨부 칸이 없어도 아래 `pack` 명령어가 해당 주차 명세를 자동 발췌해 넣어주므로 100% 정상 동작합니다.)*

---

## 2. 주간 반복 루프 (CLI ↔ 웹 100% 호환)

### Step A. 로컬 최신 진도·문맥을 웹으로 내보내기 (`Local → Web`)
새 주차를 시작하거나 웹에서 이어서 학습할 때 실행합니다.

```powershell
# [Windows PowerShell — 먼저 프로젝트 폴더로 이동]
cd C:\Users\pysoo\embedded-ai-lab

# 1) 이론 학습 & 5문항 퀴즈 시작용 번들 복사 (/learn w03 자동 포함)
powershell -ExecutionPolicy Bypass -File .\tools\web_sync.ps1 pack w03 -Cmd learn

# 2) 퀴즈 통과 후 구현 전 설계 청사진 점검 (/prep w03 + notes.md 자동 포함)
powershell -ExecutionPolicy Bypass -File .\tools\web_sync.ps1 pack w03 -Cmd prep

# 3) 내가 직접 짠 로컬 코드에 대한 시니어 Red-team 리뷰 요청 (-Code 옵션)
powershell -ExecutionPolicy Bypass -File .\tools\web_sync.ps1 pack w03 -Cmd review -Code

# 4) 에러/역검증 5단 RCA 작성용 컨텍스트 복사
powershell -ExecutionPolicy Bypass -File .\tools\web_sync.ps1 pack w03 -Cmd rca

# (Ubuntu Linux VM / WSL에서는: python3 tools/web_sync.py pack w03 --cmd learn [--code])
```
- 실행 즉시 클립보드에 최신 `docs/progress.md` + 해당 주차 명세 + 기존 노트가 복사됩니다.
- 웹 Gemini(`embedded-ai-lab 멘토` Gem) 채팅창에 **`Ctrl + V` → `Enter`**만 누르면 바로 시작됩니다.
- *(스마트폰/태블릿에서 학습 중이라면 컨텍스트 번들 없이 Gem 채팅창에 바로 `/learn w03`만 입력해도 업로드된 지식 파일 기준으로 동작합니다.)*

---

### Step B. 웹에서 완성된 노트·RCA를 로컬 디스크에 자동 반영 (`Web → Local`)
웹 Gemini에서 5문항 퀴즈를 통과하거나 `/rca w03`를 마치고 나면, 응답 하단에 아래와 같은 동기화 블록이 함께 출력됩니다.

```text
<<<WEB_SYNC_FILE path="study/w03/notes.md" mode="overwrite">>>
...
<<<END_WEB_SYNC_FILE>>>
```

1. 웹 Gemini 응답 하단의 **복사(Copy)** 아이콘 클릭
2. 로컬 터미널에서 아래 한 줄 실행:

```powershell
# Windows PowerShell (어느 위치에서든 실행 가능)
powershell -ExecutionPolicy Bypass -File "C:\Users\pysoo\embedded-ai-lab\tools\web_sync.ps1" apply

# Ubuntu Linux VM / WSL
# python3 tools/web_sync.py apply
```

- `study/w03/notes.md` 생성(`overwrite`) 또는 `troubleshooting.md` 하단 누적(`append` + 중복 RCA ID 자동 방지)이 자동으로 처리됩니다.
- **문서 동기화 전용 안전 가드레일:** `apply`는 `study/wXX/notes.md`, `troubleshooting.md`, `docs/progress.md` 문서 경로만 자동 반영합니다(소스 코드 작성·수정은 로컬 CLI에서 직접 수행).
- 마지막 커밋 전 감사 및 푸시는 기존과 동일하게 로컬 CLI에서 `/git-ship w03`로 마무리합니다.

---

## 3. 다음 주차(`w04`, `w05` ... `w52`) 진행 치트시트

웹 Gemini에 등록한 `/embedded-ai-lab` 스킬은 **52주 내내 재등록할 필요 없이 그대로 유지**됩니다. 매주 주차 코드(`w04`, `w05`...)만 바꿔 아래 5단계 순서로 돌리면 됩니다.

1. **[월/화] 이론 & 5문항 퀴즈 (`learn` → `apply`):**
   - `powershell -ExecutionPolicy Bypass -File "C:\Users\pysoo\embedded-ai-lab\tools\web_sync.ps1" pack w04 -Cmd learn` → 웹 새 채팅창에 `Ctrl+V`
   - 5문항 통과 후 웹 응답 복사 → `powershell -ExecutionPolicy Bypass -File "C:\Users\pysoo\embedded-ai-lab\tools\web_sync.ps1" apply` (`study/w04/notes.md` 자동 생성)
2. **[수] 설계 점검 (`prep`):**
   - `powershell -ExecutionPolicy Bypass -File "C:\Users\pysoo\embedded-ai-lab\tools\web_sync.ps1" pack w04 -Cmd prep` → 웹에 `Ctrl+V` 후 설계 질문 3가지 토의
3. **[목~토] 직접 구현 & 코드 리뷰 (`review -Code`):**
   - 직접 구현 + Sanitizer 클린 패스 + 1줄 버그 역검증 수행
   - 리뷰 필요 시: `powershell -ExecutionPolicy Bypass -File "C:\Users\pysoo\embedded-ai-lab\tools\web_sync.ps1" pack w04 -Cmd review -Code` → 웹에 `Ctrl+V`
4. **[일] 트러블슈팅·역검증 기록 (`rca` → `apply`):**
   - `powershell -ExecutionPolicy Bypass -File "C:\Users\pysoo\embedded-ai-lab\tools\web_sync.ps1" pack w04 -Cmd rca` → 웹에 `Ctrl+V` + 에러/역검증 로그 전달
   - 웹 응답 복사 → `powershell -ExecutionPolicy Bypass -File "C:\Users\pysoo\embedded-ai-lab\tools\web_sync.ps1" apply` (`troubleshooting.md` 자동 누적)
5. **[일 마감] 진도표 갱신 & 출하 (`progress.md` → `/git-ship`):**
   - `docs/progress.md`에 해당 주차 완료 상태와 실측 수치를 갱신(그래야 차주 `pack w05` 실행 시 기완료 역량으로 자동 전달됨)
   - 로컬 CLI에서 `/git-ship w04`로 감사 후 커밋·푸시
