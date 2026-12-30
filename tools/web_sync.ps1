param(
    [Parameter(Position = 0, Mandatory = $true)]
    [ValidateSet("skill", "gem", "pack", "apply")]
    [string]$Action,

    [Parameter(Position = 1)]
    [string]$Week = "",

    [ValidateSet("", "learn", "prep", "rca", "review")]
    [string]$Cmd = "",

    [switch]$Code,
    [switch]$NoClip,
    [string]$File = "",
    [switch]$DryRun
)

$ErrorActionPreference = "Stop"
$Utf8NoBom = New-Object System.Text.UTF8Encoding($false)
$RepoRoot = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path
$OutDir = Join-Path $RepoRoot "build\web_sync"

function Read-Utf8File([string]$Path) {
    return [System.IO.File]::ReadAllText($Path, [System.Text.Encoding]::UTF8)
}

function Write-Utf8File([string]$Path, [string]$Content) {
    $Parent = Split-Path -Parent $Path
    if (-not (Test-Path -LiteralPath $Parent)) {
        New-Item -ItemType Directory -Path $Parent -Force | Out-Null
    }
    [System.IO.File]::WriteAllText($Path, $Content, $Utf8NoBom)
}

function Strip-Frontmatter([string]$Text) {
    $Trimmed = $Text.Trim()
    if ($Trimmed.StartsWith("---")) {
        $Parts = [regex]::Split($Trimmed, "(?m)^---\s*$")
        if ($Parts.Count -ge 3) {
            return ($Parts[2..($Parts.Count - 1)] -join "---").Trim()
        }
    }
    return $Trimmed
}

function Normalize-Week([string]$Raw) {
    if ($Raw -notmatch "^(?i)w?0*([1-9]|[1-4][0-9]|5[0-2])$") {
        throw "Invalid week code: '$Raw' (expected e.g. w03, w12)"
    }
    $Num = [int]$Matches[1]
    $CodeStr = ("w{0:D2}" -f $Num)
    return @($CodeStr, $Num)
}

function Build-GemInstructions {
    $GeminiMd = (Read-Utf8File (Join-Path $RepoRoot "GEMINI.md")).Trim()
    $LearnMd  = Strip-Frontmatter (Read-Utf8File (Join-Path $RepoRoot ".agents\skills\study-learn\SKILL.md"))
    $PrepMd   = Strip-Frontmatter (Read-Utf8File (Join-Path $RepoRoot ".agents\skills\study-prep\SKILL.md"))
    $RcaMd    = Strip-Frontmatter (Read-Utf8File (Join-Path $RepoRoot ".agents\skills\study-rca\SKILL.md"))

    $BridgeSpec = @'
# 웹 Gemini 스킬(Skills) 운영 및 로컬 동기화 규칙 (필수 준수)

웹 Gemini는 로컬 디스크를 직접 읽거나 쓸 수 없으므로 반드시 아래 규칙으로 동작한다.

## 1. 기준 문서(Single Source of Truth) 확인 규칙
1. 사용자가 대화창에 붙여넣은 `[WEB_SYNC_CONTEXT target=wXX]` 블록(내부의 `docs/progress.md`, `roadmap.md` 발췌본, `w03_w12.md` 발췌본, `study/wXX/notes.md`, `troubleshooting.md`, 로컬 소스 코드) 또는 첨부 파일을 **최우선 최신 상태**로 삼는다.
2. 만약 대화 맥락에 대상 주차(`wXX`) 명세나 `progress.md` 정보가 전혀 없다면 추측해 지어내지 말고, `"로컬 터미널에서 powershell -ExecutionPolicy Bypass -File tools/web_sync.ps1 pack wXX -Cmd learn 실행 후 클립보드 내용을 붙여넣어 주십시오"`라고 짧게 안내하고 대기하라.

## 2. 명령어 라우팅
사용자가 아래 명령어(슬래시 `/` 또는 `@스킬명` 유무 무관)를 입력하면 즉시 해당 프로토콜을 수행하라.
- `/learn wXX` (`learn wXX`, `/study-learn wXX`, `/study:learn wXX`) -> **[Protocol A: Study Learn]** 실행
- `/prep wXX` (`prep wXX`, `/study-prep wXX`, `/study:prep wXX`) -> **[Protocol B: Study Prep]** 실행
- `/rca wXX [메모]` (`rca wXX`, `/study-rca wXX`, `/study:rca wXX`) -> **[Protocol C: Study RCA]** 실행
- `/review wXX` -> 붙여넣은 코드에 대해 불변식·수명·동시성·엣지 케이스 중심 **시니어 Red-team 코드 리뷰 및 개선 코드 제시** 수행

## 3. 로컬 자동 저장(`web_sync apply`)을 위한 출력 포맷
아래 두 시점에는 사용자가 로컬 스크립트 한 줄로 파일에 반영할 수 있도록, 응답 맨 마지막에 반드시 4중 백틱(````text) 코드블록 안에 정확한 `<<<WEB_SYNC_FILE ...>>>` 마커로 파일 본문을 출력하라.
1. **5문항 확인 퀴즈 통과(및 오개념 재확인 완료) 시:** `study/<wXX>/notes.md` 전체 본문 출력 (`mode="overwrite"`)
2. **`/rca wXX` 5단 RCA 작성 완료 시:** `troubleshooting.md`에 추가할 새 `## [RCA-wXX-NN] ...` 섹션만 출력 (`mode="append"`)

마커 포맷 예시 (마커 철자 변경 금지; `apply` 자동 저장은 문서 경로 전용이며 소스 코드 파일 작성·수정은 로컬 CLI에서 수행):
````text
<<<WEB_SYNC_FILE path="study/w03/notes.md" mode="overwrite">>>
# [w03] 핵심 학습 노트 ...
...본문...
<<<END_WEB_SYNC_FILE>>>
````
'@

    $Parts = @(
        $GeminiMd,
        '',
        '---',
        '',
        $BridgeSpec,
        '',
        '---',
        '',
        ("# [Protocol A] " + $LearnMd),
        '',
        '---',
        '',
        ("# [Protocol B] " + $PrepMd),
        '',
        '---',
        '',
        ("# [Protocol C] " + $RcaMd),
        ''
    )
    return ($Parts -join "`n")
}

function Extract-RoadmapWeek([string]$RoadmapText, [int]$WeekNum) {
    $Lines = $RoadmapText -split "\r?\n"
    $HeaderLines = @()
    $MatchedRows = @()
    $RowRegex = "^\|\s*\*\*$WeekNum(?!\d)[^*]+\*\*\s*\|\s*Phase\b"

    for ($i = 0; $i -lt $Lines.Count; $i++) {
        $Line = $Lines[$i].Trim()
        if ($Line -match "^\|\s*\S+\s*\|\s*Phase\s*\|" -and ($i + 1) -lt $Lines.Count) {
            $HeaderLines = @($Lines[$i], $Lines[$i + 1])
        }
        if ($Line -match $RowRegex) {
            $MatchedRows += $Lines[$i]
        }
    }
    if ($MatchedRows.Count -eq 0) {
        return "(Week $WeekNum row not found in roadmap.md)"
    }
    return (($HeaderLines + $MatchedRows) -join "`n")
}

function Extract-GuideWeek([string]$GuideText, [string]$WeekCode) {
    $Escaped = [regex]::Escape($WeekCode)
    $Pattern = "(?ms)(^### \[[^\]]*\b$Escaped\b[^\]]*\].*?)(?=^### \[|\z)"
    $Match = [regex]::Match($GuideText, $Pattern)
    if (-not $Match.Success) {
        return "(No dedicated section in w03_w12.md for $WeekCode; use roadmap.md specification.)"
    }
    return $Match.Groups[1].Value.Trim().TrimEnd('-').Trim()
}

function Collect-CodeFiles {
    $Results = @()
    foreach ($RootFile in @("CMakeLists.txt", "CMakePresets.json")) {
        $P = Join-Path $RepoRoot $RootFile
        if ((Test-Path -LiteralPath $P) -and ((Get-Item -LiteralPath $P).Length -le 32768)) {
            $Results += [PSCustomObject]@{ Rel = $RootFile; Body = (Read-Utf8File $P).Trim() }
        }
    }
    $AllowedExts = @(".hpp", ".h", ".cpp", ".c", ".cu", ".cmake", ".txt", ".json")
    foreach ($DirName in @("include", "src", "tests", "apps")) {
        $Base = Join-Path $RepoRoot $DirName
        if (-not (Test-Path -LiteralPath $Base)) { continue }
        $Files = Get-ChildItem -LiteralPath $Base -Recurse -File | Sort-Object FullName
        foreach ($F in $Files) {
            if (($AllowedExts -contains $F.Extension.ToLower()) -and ($F.Length -le 32768)) {
                $Rel = $F.FullName.Substring($RepoRoot.Length + 1).Replace("\", "/")
                $Results += [PSCustomObject]@{ Rel = $Rel; Body = (Read-Utf8File $F.FullName).Trim() }
            }
        }
    }
    return $Results
}

if ($Action -eq "skill" -or $Action -eq "gem") {
    $Content = Build-GemInstructions
    $OutFile = Join-Path $OutDir "SKILL_REQUEST_INSTRUCTIONS.md"
    Write-Utf8File $OutFile $Content
    Write-Output "[OK] Compiled Web Gemini Skill 'Request/Instructions' -> build/web_sync/SKILL_REQUEST_INSTRUCTIONS.md ($($Content.Length) chars)"
    if (-not $NoClip) {
        try {
            Set-Clipboard -Value $Content
            Write-Output "[OK] Copied 'Request/Instructions' body to Windows Clipboard."
        } catch {
            Write-Output "[WARN] Clipboard access unavailable in this shell; open build/web_sync/SKILL_REQUEST_INSTRUCTIONS.md directly."
        }
    }
    exit 0
}

if ($Action -eq "pack") {
    if ([string]::IsNullOrWhiteSpace($Week)) {
        throw "Week argument is required for 'pack' (e.g. .\tools\web_sync.ps1 pack w03 -Cmd learn)"
    }
    $Norm = Normalize-Week $Week
    $WeekCode = $Norm[0]
    $WeekNum  = $Norm[1]

    $ProgressText = (Read-Utf8File (Join-Path $RepoRoot "docs\progress.md")).Trim()
    $RoadmapText  = Read-Utf8File (Join-Path $RepoRoot "docs\roadmap.md")
    $RoadmapSlice = Extract-RoadmapWeek $RoadmapText $WeekNum

    $GuidePath = Join-Path $RepoRoot "docs\guides\w03_w12.md"
    $GuideSlice = if (Test-Path -LiteralPath $GuidePath) {
        Extract-GuideWeek (Read-Utf8File $GuidePath) $WeekCode
    } else {
        "(Guide file not found)"
    }

    $Sections = New-Object System.Collections.Generic.List[string]
    if (-not [string]::IsNullOrWhiteSpace($Cmd)) {
        $Sections.Add("/$Cmd $WeekCode")
    }
    $Sections.Add("[WEB_SYNC_CONTEXT target=$WeekCode]")
    $Sections.Add('## 1. Latest Progress (`docs/progress.md`)' + "`n" + $ProgressText)
    $Sections.Add('## 2. Target Week Master Roadmap (`docs/roadmap.md` excerpt)' + "`n" + $RoadmapSlice)
    $Sections.Add('## 3. Target Week Detailed Guide (`docs/guides/w03_w12.md` excerpt)' + "`n" + $GuideSlice)

    $NotesPath = Join-Path $RepoRoot "study\$WeekCode\notes.md"
    if (Test-Path -LiteralPath $NotesPath) {
        $Sections.Add(('## 4. Existing Study Notes (`study/' + $WeekCode + '/notes.md`)') + "`n" + (Read-Utf8File $NotesPath).Trim())
    } else {
        $Sections.Add(('## 4. Existing Study Notes (`study/' + $WeekCode + '/notes.md`)') + "`n(Not created yet)")
    }

    $TroublePath = Join-Path $RepoRoot "troubleshooting.md"
    if (Test-Path -LiteralPath $TroublePath) {
        $TLines = (Read-Utf8File $TroublePath) -split "\r?\n" | Where-Object { $_.StartsWith("## [RCA-") }
        $Summary = if ($TLines) { $TLines -join "`n" } else { "(No RCA entries yet)" }
        $Sections.Add('## 5. Existing `troubleshooting.md` RCA Index' + "`n" + $Summary)
    } else {
        $Sections.Add('## 5. Existing `troubleshooting.md` RCA Index' + "`n(File not created yet)")
    }

    if ($Code) {
        $CodeFiles = Collect-CodeFiles
        if ($CodeFiles.Count -gt 0) {
            $Rendered = foreach ($Item in $CodeFiles) {
                "### ``$($Item.Rel)```n```````n$($Item.Body)`n``````"
            }
            $Sections.Add("## 6. Current Local Source Snapshot`n" + ($Rendered -join "`n`n"))
        } else {
            $Sections.Add("## 6. Current Local Source Snapshot`n(No C/C++/CMake files found yet)")
        }
    }

    $Sections.Add("[/WEB_SYNC_CONTEXT target=$WeekCode]")
    $Bundle = ($Sections -join "`n`n---`n`n") + "`n"

    $Suffix = if ($Cmd) { "_$Cmd" } else { "" }
    $OutFile = Join-Path $OutDir "context_${WeekCode}${Suffix}.md"
    Write-Utf8File $OutFile $Bundle
    Write-Output "[OK] Generated context bundle -> build/web_sync/context_${WeekCode}${Suffix}.md ($($Bundle.Length) chars)"
    if (-not $NoClip) {
        try {
            Set-Clipboard -Value $Bundle
            Write-Output "[OK] Copied to Windows Clipboard -> Paste (Ctrl+V) straight into Web Gemini!"
        } catch {
            Write-Output "[WARN] Clipboard access unavailable in this shell; open build/web_sync/context_${WeekCode}${Suffix}.md directly."
        }
    }
    exit 0
}

if ($Action -eq "apply") {
    $SourceText = if (-not [string]::IsNullOrWhiteSpace($File)) {
        Read-Utf8File $File
    } else {
        Get-Clipboard -Raw
    }
    if ([string]::IsNullOrWhiteSpace($SourceText)) {
        throw "Clipboard (or input file) is empty."
    }

    $Normalized = $SourceText.Replace("\<", "<").Replace("\>", ">")
    $Pattern = '(?s)<<<WEB_SYNC_FILE\s+path="([^"]+)"\s+mode="(overwrite|append)">>>\s*\r?\n(.*?)\r?\n<<<END_WEB_SYNC_FILE>>>'
    $MatchesList = [regex]::Matches($Normalized, $Pattern)
    if ($MatchesList.Count -eq 0) {
        throw "No <<<WEB_SYNC_FILE ...>>> block found in clipboard. Copy the Web Gemini reply containing the sync block and retry."
    }

    foreach ($M in $MatchesList) {
        $RelPath = $M.Groups[1].Value.Trim().Replace("\", "/").TrimStart("/")
        $Mode    = $M.Groups[2].Value.Trim()
        $Body    = $M.Groups[3].Value.Trim()

        if ($RelPath.Split("/") -contains "..") {
            throw "Blocked path traversal attempt: $RelPath"
        }
        $IsAllowed = (
            $RelPath -eq "troubleshooting.md" -or
            $RelPath -eq "docs/progress.md" -or
            ($RelPath -match "^study/w([0-4][0-9]|5[0-2])/notes\.md$")
        )
        if (-not $IsAllowed) {
            throw "Blocked disallowed target path '$RelPath' (only study/wXX/notes.md, troubleshooting.md, docs/progress.md are permitted)."
        }

        $TargetFull = Join-Path $RepoRoot ($RelPath.Replace("/", "\"))
        if ($DryRun) {
            Write-Output "[DRY-RUN] $RelPath (mode=$Mode, $($Body.Length) chars)"
            continue
        }

        if ($Mode -eq "overwrite") {
            Write-Utf8File $TargetFull ($Body + "`n")
            Write-Output "[OK] Wrote $RelPath ($($Body.Length) chars)"
        } elseif ($Mode -eq "append") {
            $RcaMatch = [regex]::Match($Body, "##\s*\[(RCA-[A-Za-z0-9_-]+)\]")
            if (Test-Path -LiteralPath $TargetFull) {
                $Existing = Read-Utf8File $TargetFull
                if ($RcaMatch.Success -and $Existing.Contains("[$($RcaMatch.Groups[1].Value)]")) {
                    Write-Output "[SKIP] Duplicate RCA ID [$($RcaMatch.Groups[1].Value)] already exists in $RelPath"
                    continue
                }
                $Sep = if ([string]::IsNullOrWhiteSpace($Existing)) { "" } else { "`n`n---`n`n" }
                Write-Utf8File $TargetFull ($Existing.TrimEnd() + $Sep + $Body + "`n")
            } else {
                $Header = "# Troubleshooting & 5-Step RCA Log (``troubleshooting.md``)`n`n---`n`n"
                Write-Utf8File $TargetFull ($Header + $Body + "`n")
            }
            Write-Output "[OK] Appended to $RelPath ($($Body.Length) chars)"
        }
    }
    exit 0
}
