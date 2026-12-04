$ErrorActionPreference = 'Stop'

try {
    $stdin = [Console]::In.ReadToEnd()
    $payload = $stdin | ConvertFrom-Json
} catch {
    exit 0
}

if ($payload.tool_name -ne 'Write') { exit 0 }

$filePath = $payload.tool_input.file_path
if (-not $filePath) { $filePath = $payload.tool_response.filePath }
if (-not $filePath -or $filePath -notmatch '\.html?$') { exit 0 }

try {
    $content = Get-Content -LiteralPath $filePath -Raw -ErrorAction Stop
} catch {
    exit 0
}

$blocking = New-Object System.Collections.Generic.List[string]
$warnings = New-Object System.Collections.Generic.List[string]

# Rule: single self-contained file (no external CDN scripts/stylesheets)
if ($content -match '<script[^>]+src\s*=\s*["'']https?://' -or $content -match '<link[^>]+href\s*=\s*["'']https?://') {
    $blocking.Add('외부 CDN 스크립트/스타일시트(<script src="http...">, <link href="http...">)를 참조하고 있습니다. CSS/JS를 파일에 인라인으로 내장하세요 (단일 자족 .html 파일 규칙).')
}

# Rule: at least one inline SVG (sequence diagram requirement, heuristic)
if ($content -notmatch '<svg[\s>]') {
    $blocking.Add('인라인 SVG가 하나도 없습니다. 최소 1개의 시퀀스 다이어그램(SVG)을 포함해야 합니다.')
}

# Rule: table of contents / left sidebar with anchor links
$hasAnchorLinks = $content -match 'href\s*=\s*["'']#'
$hasNavOrSidebar = ($content -match '<nav[\s>]') -or ($content -match 'class\s*=\s*["''][^"'']*(sidebar|toc)[^"'']*["'']')
if (-not $hasAnchorLinks -or -not $hasNavOrSidebar) {
    $blocking.Add('목차(사이드바) 앵커 링크가 감지되지 않습니다. <nav> 또는 sidebar/toc 클래스를 가진 요소 안에 href="#섹션id" 형태의 목차 링크를 포함하세요.')
}

# Rule: light background only (heuristic, warn-only)
$darkBg = $content -match 'background(-color)?\s*:\s*#(000|111|1a1a1a|121212|181818|202020|222)\b'
$hasDarkModeGuard = $content -match 'prefers-color-scheme\s*:\s*dark'
if ($darkBg -and -not $hasDarkModeGuard) {
    $warnings.Add('다크 배경색이 감지되었는데 prefers-color-scheme 가드 없이 기본값으로 쓰인 것으로 보입니다. 사용자가 명시적으로 다크모드를 요청하지 않았다면 라이트 배경(흰색/연한 회색)을 기본값으로 사용하세요.')
}

if ($warnings.Count -gt 0) {
    [Console]::Error.WriteLine("[HTML 문서 규칙 경고]`n- " + ($warnings -join "`n- "))
}

if ($blocking.Count -gt 0) {
    [Console]::Error.WriteLine("[HTML 문서 산출 규칙 위반] 다음 항목을 수정한 뒤 마무리하세요:`n- " + ($blocking -join "`n- "))
    exit 2
}

exit 0
