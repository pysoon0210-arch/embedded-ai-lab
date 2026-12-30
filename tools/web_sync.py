#!/usr/bin/env python3
"""
web_sync.py — embedded-ai-lab CLI <-> Web Gemini (gemini.google.com) 양방향 동기화 도구

지원 서브커맨드:
  1) gem   : GEMINI.md + .agents/skills/* 를 단일 웹 Gem 시스템 지침서로 자동 컴파일 & 클립보드 복사
  2) pack  : 특정 주차(예: w03)의 최신 progress.md + 로드맵/가이드 발췌 + 노트/코드를 묶어 클립보드 복사
  3) apply : 웹 Gemini 응답에서 <<<WEB_SYNC_FILE ...>>> 블록을 추출해 study/wXX/notes.md 또는 troubleshooting.md 자동 반영
"""

from __future__ import annotations

import argparse
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parent.parent
OUT_DIR = REPO_ROOT / "build" / "web_sync"

ALLOWED_CODE_DIRS = ("include", "src", "tests", "apps")
ALLOWED_CODE_ROOT_FILES = ("CMakeLists.txt", "CMakePresets.json")
ALLOWED_CODE_EXTS = {".hpp", ".h", ".cpp", ".c", ".cu", ".cmake", ".txt", ".json"}
MAX_CODE_FILE_BYTES = 32 * 1024


def normalize_week(raw: str) -> tuple[str, int]:
    m = re.fullmatch(r"w?0*([1-9]|[1-4][0-9]|5[0-2])", raw.strip().lower())
    if not m:
        raise ValueError(f"유효하지 않은 주차 코드입니다: '{raw}' (예: w03, w12)")
    num = int(m.group(1))
    return f"w{num:02d}", num


def read_utf8(path: Path) -> str:
    return path.read_text(encoding="utf-8")


def strip_yaml_frontmatter(md_text: str) -> str:
    if md_text.startswith("---\n") or md_text.startswith("---\r\n"):
        parts = re.split(r"^---\s*$", md_text, maxsplit=2, flags=re.MULTILINE)
        if len(parts) == 3:
            return parts[2].strip()
    return md_text.strip()


def copy_to_clipboard(text: str) -> tuple[bool, str]:
    OUT_DIR.mkdir(parents=True, exist_ok=True)
    tmp_file = OUT_DIR / ".clipboard_tmp.utf8.txt"
    tmp_file.write_text(text, encoding="utf-8")

    try:
        if sys.platform.startswith("win"):
            cmd = [
                "powershell.exe",
                "-NoProfile",
                "-NonInteractive",
                "-Command",
                f"Get-Content -LiteralPath '{tmp_file}' -Raw -Encoding UTF8 | Set-Clipboard",
            ]
            res = subprocess.run(cmd, capture_output=True, text=True)
            if res.returncode == 0:
                return True, "Windows 클립보드 복사 완료 (UTF-8)"
            return False, f"PowerShell Set-Clipboard 실패: {res.stderr.strip()}"

        for bin_name, args in (
            ("wl-copy", ["wl-copy"]),
            ("xclip", ["xclip", "-selection", "clipboard"]),
            ("xsel", ["xsel", "--clipboard", "--input"]),
            ("pbcopy", ["pbcopy"]),
        ):
            if shutil.which(bin_name):
                res = subprocess.run(args, input=text.encode("utf-8"), capture_output=True)
                if res.returncode == 0:
                    return True, f"{bin_name} 클립보드 복사 완료"
        return False, "클립보드 유틸리티(wl-copy/xclip/pbcopy)를 찾지 못해 파일로만 저장했습니다."
    finally:
        if tmp_file.exists():
            try:
                tmp_file.unlink()
            except OSError:
                pass


def read_from_clipboard() -> str:
    if sys.platform.startswith("win"):
        cmd = [
            "powershell.exe",
            "-NoProfile",
            "-NonInteractive",
            "-Command",
            "[Console]::OutputEncoding = [System.Text.Encoding]::UTF8; Get-Clipboard -Raw",
        ]
        res = subprocess.run(cmd, capture_output=True)
        if res.returncode != 0:
            raise RuntimeError("Windows 클립보드 읽기에 실패했습니다.")
        return res.stdout.decode("utf-8", errors="replace")

    for bin_name, args in (
        ("wl-paste", ["wl-paste", "--no-newline"]),
        ("xclip", ["xclip", "-selection", "clipboard", "-o"]),
        ("xsel", ["xsel", "--clipboard", "--output"]),
        ("pbpaste", ["pbpaste"]),
    ):
        if shutil.which(bin_name):
            res = subprocess.run(args, capture_output=True)
            if res.returncode == 0:
                return res.stdout.decode("utf-8", errors="replace")
    raise RuntimeError("클립보드 읽기 도구를 찾을 수 없습니다. --file 옵션을 사용해 주십시오.")


def build_gem_instructions() -> str:
    gemini_md = read_utf8(REPO_ROOT / "GEMINI.md").strip()
    learn_md = strip_yaml_frontmatter(
        read_utf8(REPO_ROOT / ".agents" / "skills" / "study-learn" / "SKILL.md")
    )
    prep_md = strip_yaml_frontmatter(
        read_utf8(REPO_ROOT / ".agents" / "skills" / "study-prep" / "SKILL.md")
    )
    rca_md = strip_yaml_frontmatter(
        read_utf8(REPO_ROOT / ".agents" / "skills" / "study-rca" / "SKILL.md")
    )

    return f"""# embedded-ai-lab — 웹 Gemini 전용 통합 멘토 지침 (Auto-generated)

아래 헌장(`GEMINI.md`)과 주간 슬래시 명령어 프로토콜을 예외 없이 준수하라.

---

{gemini_md}

---

# 웹 Gemini 환경 전용 운영 및 자동 동기화 프로토콜 (필수 준수)

웹 Gemini는 사용자의 로컬 디스크를 직접 읽거나 쓸 수 없으므로 아래 규칙으로 동작한다.

## 1. 기준 문서(Knowledge) 및 최신 컨텍스트 우선순위
1. 이 Gem의 **지식(Knowledge)**에 업로드된 `roadmap.md`, `w03_w12.md`를 기본 참조 문서로 삼는다.
2. 사용자가 대화창에 `[WEB_SYNC_CONTEXT]` 블록(`python tools/web_sync.py pack wXX` 출력물)을 붙여넣으면, 그 안에 포함된 최신 `docs/progress.md`, 주차별 가이드, `study/wXX/notes.md`, `troubleshooting.md`, 로컬 소스 코드를 **최우선 최신 상태(Single Source of Truth)**로 취급한다.
3. 만약 현재 대화에 `progress.md`나 대상 주차 명세를 확인할 수 없다면 추측하지 말고 `"터미널에서 python tools/web_sync.py pack wXX 실행 후 붙여넣어 주십시오"`라고 짧게 안내하라.

## 2. 웹 채팅 명령어 라우팅
사용자가 아래 단축 명령(슬래시 유무 무관)을 입력하면 해당 스킬 절차를 즉시 수행하라.
- `/learn wXX` (또는 `/study-learn wXX`, `/study:learn wXX`, `learn wXX`) → **[프로토콜 A: Study Learn]** 실행
- `/prep wXX` (또는 `/study-prep wXX`, `/study:prep wXX`, `prep wXX`) → **[프로토콜 B: Study Prep]** 실행
- `/rca wXX [메모]` (또는 `/study-rca wXX`, `/study:rca wXX`, `rca wXX`) → **[프로토콜 C: Study RCA]** 실행
- `/review wXX` → 붙여넣은 코드에 대해 불변식·수명·동시성·엣지 케이스 중심의 **시니어 Red-team 코드 리뷰 및 개선 코드 제시** 수행

## 3. 로컬 자동 반영(`web_sync.py apply`)을 위한 파일 출력 규약
다음 두 시점에는 사용자가 명령어 한 줄로 로컬 파일에 자동 저장할 수 있도록, 응답 맨 마지막에 **반드시 4중 백틱(````text) 코드블록 안에 `<<<WEB_SYNC_FILE ...>>>` 마커**로 파일 내용을 출력하라.
1. **5문항 퀴즈 채점 통과(및 오개념 재확인 완료) 시:** `study/<wXX>/notes.md` 전체 본문 출력 (`mode="overwrite"`)
2. **`/rca wXX` 5단 RCA 작성 완료 시:** `troubleshooting.md` 하단에 추가할 새 `## [RCA-wXX-NN] ...` 섹션만 출력 (`mode="append"`)

출력 포맷 예시(마커 철자 절대 변경 금지):
````text
<<<WEB_SYNC_FILE path="study/w03/notes.md" mode="overwrite">>>
# [w03] C++17 ScopedThread & Bounded Drop-Oldest Queue 핵심 노트
...본문...
<<<END_WEB_SYNC_FILE>>>
````

주의: `web_sync.py apply` 자동 저장은 문서 경로(`study/wXX/notes.md`, `troubleshooting.md`, `docs/progress.md`) 전용이며, 소스 코드 파일 작성·수정은 로컬 CLI에서 수행한다.

---

# [프로토콜 A] {learn_md}

---

# [프로토콜 B] {prep_md}

---

# [프로토콜 C] {rca_md}
"""


def extract_roadmap_week(roadmap_text: str, week_num: int) -> str:
    lines = roadmap_text.splitlines()
    header_lines: list[str] = []
    matched_rows: list[str] = []
    row_pattern = re.compile(rf"^\|\s*\*\*{week_num}주\*\*\s*\|")

    for i, line in enumerate(lines):
        if line.strip().startswith("| 주차 | Phase | 핵심 학습 주제 |"):
            header_lines = lines[i : i + 2]
        if row_pattern.match(line.strip()):
            matched_rows.append(line)

    if not matched_rows:
        return f"(roadmap.md에서 {week_num}주 행을 찾지 못했습니다.)"
    return "\n".join(header_lines + matched_rows)


def extract_guide_week(guide_text: str, week_code: str) -> str:
    pattern = re.compile(
        rf"(^### \[[^\]]*\b{re.escape(week_code)}\b[^\]]*\].*?)(?=^### \[|\Z)",
        flags=re.MULTILINE | re.DOTALL,
    )
    m = pattern.search(guide_text)
    if not m:
        return f"(w03_w12.md 범위 밖 주차이거나 {week_code} 섹션이 없습니다. roadmap.md 기준을 따릅니다.)"
    return m.group(1).strip().rstrip("-").strip()


def collect_code_files() -> list[tuple[str, str]]:
    collected: list[tuple[str, str]] = []
    for root_name in ALLOWED_CODE_ROOT_FILES:
        p = REPO_ROOT / root_name
        if p.is_file() and p.stat().st_size <= MAX_CODE_FILE_BYTES:
            collected.append((root_name, read_utf8(p)))

    for dir_name in ALLOWED_CODE_DIRS:
        base = REPO_ROOT / dir_name
        if not base.is_dir():
            continue
        for p in sorted(base.rglob("*")):
            if (
                p.is_file()
                and p.suffix.lower() in ALLOWED_CODE_EXTS
                and p.stat().st_size <= MAX_CODE_FILE_BYTES
            ):
                rel = p.relative_to(REPO_ROOT).as_posix()
                collected.append((rel, read_utf8(p)))
    return collected


def cmd_gem(args: argparse.Namespace) -> int:
    OUT_DIR.mkdir(parents=True, exist_ok=True)
    content = build_gem_instructions()
    out_file = OUT_DIR / "SKILL_REQUEST_INSTRUCTIONS.md"
    out_file.write_text(content, encoding="utf-8")

    print(f"[OK] 웹 Gemini 스킬 '요청사항' 본문 생성 완료: {out_file.relative_to(REPO_ROOT).as_posix()}")
    print(f"     크기: {len(content):,} chars")
    if not args.no_clip:
        ok, msg = copy_to_clipboard(content)
        print(f"[{'OK' if ok else 'WARN'}] {msg}")
    print("\n[다음 단계] gemini.google.com -> 맞춤설정 -> 스킬(Skills) -> 스킬 만들기:")
    print("  1) 스킬(이름): embedded-ai-lab")
    print("  2) 설명      : docs/web_gemini_setup.md 의 '설명' 문구 복사·붙여넣기")
    print("  3) 요청사항  : 방금 클립보드에 복사된 내용을 Ctrl+V로 붙여넣고 저장")
    return 0


def cmd_pack(args: argparse.Namespace) -> int:
    week_code, week_num = normalize_week(args.week)
    progress_text = read_utf8(REPO_ROOT / "docs" / "progress.md").strip()
    roadmap_text = read_utf8(REPO_ROOT / "docs" / "roadmap.md")
    guide_path = REPO_ROOT / "docs" / "guides" / "w03_w12.md"
    guide_slice = (
        extract_guide_week(read_utf8(guide_path), week_code)
        if guide_path.exists()
        else "(가이드 파일 없음)"
    )
    roadmap_slice = extract_roadmap_week(roadmap_text, week_num)

    sections: list[str] = []
    if args.cmd:
        sections.append(f"/{args.cmd} {week_code}\n")

    sections.append(f"[WEB_SYNC_CONTEXT target={week_code}]")
    sections.append("## 1. 최신 진행 기록 (`docs/progress.md`)\n" + progress_text)
    sections.append(f"## 2. `{week_code}` 마스터 로드맵 목표 (`docs/roadmap.md` 발췌)\n" + roadmap_slice)
    sections.append(f"## 3. `{week_code}` 상세 설계 가이드 (`docs/guides/w03_w12.md` 발췌)\n" + guide_slice)

    notes_path = REPO_ROOT / "study" / week_code / "notes.md"
    if notes_path.is_file():
        sections.append(
            f"## 4. 기존 학습 노트 (`study/{week_code}/notes.md`)\n" + read_utf8(notes_path).strip()
        )
    else:
        sections.append(f"## 4. 기존 학습 노트 (`study/{week_code}/notes.md`)\n(아직 생성되지 않음)")

    trouble_path = REPO_ROOT / "troubleshooting.md"
    if trouble_path.is_file():
        t_text = read_utf8(trouble_path)
        headings = [ln for ln in t_text.splitlines() if ln.startswith("## [RCA-")]
        summary = "\n".join(headings) if headings else "(등록된 RCA 섹션 없음)"
        sections.append("## 5. 기존 `troubleshooting.md` RCA 목차 현황\n" + summary)
    else:
        sections.append("## 5. 기존 `troubleshooting.md` RCA 목차 현황\n(파일 아직 없음 — 첫 RCA 작성 시 생성)")

    if args.code:
        code_files = collect_code_files()
        if code_files:
            rendered = []
            for rel, body in code_files:
                rendered.append(f"### `{rel}`\n```\n{body.strip()}\n```")
            sections.append("## 6. 현재 로컬 작업 코드 스냅샷\n" + "\n\n".join(rendered))
        else:
            sections.append("## 6. 현재 로컬 작업 코드 스냅샷\n(현재 include/src/tests/apps 내 소스 파일 없음)")

    sections.append(f"[/WEB_SYNC_CONTEXT target={week_code}]")
    bundle = "\n\n---\n\n".join(sections) + "\n"

    OUT_DIR.mkdir(parents=True, exist_ok=True)
    suffix = f"_{args.cmd}" if args.cmd else ""
    out_file = OUT_DIR / f"context_{week_code}{suffix}.md"
    out_file.write_text(bundle, encoding="utf-8")

    print(f"[OK] {week_code} 웹 컨텍스트 번들 생성: {out_file.relative_to(REPO_ROOT).as_posix()} ({len(bundle):,} chars)")
    if not args.no_clip:
        ok, msg = copy_to_clipboard(bundle)
        print(f"[{'OK' if ok else 'WARN'}] {msg}")
        if ok:
            print("     -> 웹 Gemini 채팅창에 바로 Ctrl+V 후 Enter를 누르십시오.")
    return 0


def validate_apply_target(rel_path: str) -> Path:
    clean = rel_path.strip().replace("\\", "/").lstrip("/")
    if ".." in clean.split("/"):
        raise ValueError(f"경로 이탈(Path Traversal) 차단: {rel_path}")

    allowed = (
        clean == "troubleshooting.md"
        or clean == "docs/progress.md"
        or bool(re.fullmatch(r"study/w([0-4][0-9]|5[0-2])/notes\.md", clean))
    )
    if not allowed:
        raise ValueError(
            f"허용되지 않은 자동 저장 경로입니다: '{clean}' "
            "(허용 대상: study/wXX/notes.md, troubleshooting.md, docs/progress.md — 문서 동기화 전용)"
        )
    return REPO_ROOT / clean


def parse_sync_blocks(raw_text: str) -> list[tuple[str, str, str]]:
    normalized = raw_text.replace("\\<", "<").replace("\\>", ">")
    pattern = re.compile(
        r'<<<WEB_SYNC_FILE\s+path="([^"]+)"\s+mode="(overwrite|append)">>>\s*\r?\n(.*?)\r?\n<<<END_WEB_SYNC_FILE>>>',
        flags=re.DOTALL,
    )
    return [(m.group(1), m.group(2), m.group(3).strip()) for m in pattern.finditer(normalized)]


def cmd_apply(args: argparse.Namespace) -> int:
    if args.file:
        source_text = read_utf8(Path(args.file))
    else:
        source_text = read_from_clipboard()

    blocks = parse_sync_blocks(source_text)
    if not blocks:
        print(
            "[ERR] 클립보드(또는 입력 파일)에서 <<<WEB_SYNC_FILE ...>>> 블록을 찾지 못했습니다.\n"
            "      웹 Gemini 응답 하단의 '복사' 버튼을 누른 뒤 다시 실행하거나,\n"
            "      웹 Gemini에 '로컬 반영용 WEB_SYNC_FILE 블록으로 출력해 줘'라고 요청하십시오.",
            file=sys.stderr,
        )
        return 1

    for rel_path, mode, body in blocks:
        target = validate_apply_target(rel_path)
        rel_disp = target.relative_to(REPO_ROOT).as_posix()

        if args.dry_run:
            print(f"[DRY-RUN] {rel_disp} (mode={mode}, {len(body):,} chars)")
            continue

        target.parent.mkdir(parents=True, exist_ok=True)
        if mode == "overwrite":
            target.write_text(body + "\n", encoding="utf-8")
            print(f"[OK] 파일 덮어쓰기/생성 완료: {rel_disp} ({len(body):,} chars)")
        elif mode == "append":
            rca_id_match = re.search(r"##\s*\[(RCA-[A-Za-z0-9_-]+)\]", body)
            if target.exists():
                existing = read_utf8(target)
                if rca_id_match and f"[{rca_id_match.group(1)}]" in existing:
                    print(f"[SKIP] 이미 동일한 RCA ID([{rca_id_match.group(1)}])가 {rel_disp}에 존재합니다.")
                    continue
                sep = "\n\n---\n\n" if existing.strip() else ""
                target.write_text(existing.rstrip() + sep + body + "\n", encoding="utf-8")
            else:
                header = (
                    "# Troubleshooting & 5-Step RCA Log (`troubleshooting.md`)\n\n"
                    "> 모든 빌드·런타임·Sanitizer·하드웨어 장애 및 의도적 1줄 버그 역검증(Negative Test)을 5단 RCA로 누적 기록합니다.\n\n---\n\n"
                )
                target.write_text(header + body + "\n", encoding="utf-8")
            print(f"[OK] 파일 누적 추가 완료: {rel_disp} ({len(body):,} chars)")

    return 0


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        description="embedded-ai-lab CLI <-> Web Gemini 양방향 자동화 브리지"
    )
    sub = parser.add_subparsers(dest="subcmd", required=True)

    p_skill = sub.add_parser("skill", aliases=["gem"], help="웹 Gemini 스킬 '요청사항' 통합 본문 컴파일 및 클립보드 복사")
    p_skill.add_argument("--no-clip", action="store_true", help="클립보드 복사 생략 (파일만 생성)")
    p_skill.set_defaults(func=cmd_gem)

    p_pack = sub.add_parser("pack", help="대상 주차 문맥을 묶어 클립보드 복사")
    p_pack.add_argument("week", help="대상 주차 코드 (예: w03)")
    p_pack.add_argument(
        "--cmd",
        choices=["learn", "prep", "rca", "review"],
        help="번들 최상단에 자동 삽입할 웹 명령어",
    )
    p_pack.add_argument("--code", action="store_true", help="현재 로컬 C/C++/CMake 소스 포함")
    p_pack.add_argument("--no-clip", action="store_true", help="클립보드 복사 생략")
    p_pack.set_defaults(func=cmd_pack)

    p_apply = sub.add_parser("apply", help="웹 Gemini 응답의 WEB_SYNC_FILE 블록을 로컬 파일에 자동 반영")
    p_apply.add_argument("--file", help="클립보드 대신 읽을 텍스트 파일 경로")
    p_apply.add_argument("--dry-run", action="store_true", help="실제 파일 쓰기 없이 파싱 결과만 검증")
    p_apply.set_defaults(func=cmd_apply)

    return parser


def main() -> int:
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(encoding="utf-8")
    if hasattr(sys.stderr, "reconfigure"):
        sys.stderr.reconfigure(encoding="utf-8")

    parser = build_parser()
    args = parser.parse_args()
    try:
        return args.func(args)
    except Exception as exc:
        print(f"[ERR] {exc}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
