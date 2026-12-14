# Tone_Tab packaging script (called by package.bat).
# Output:
#   release\Tone_Tab-v<version>.zip
#     standalone app + assets + presets/settings + docs + licenses + source
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.IO.Compression.FileSystem

$root = Split-Path -Parent $MyInvocation.MyCommand.Path
$cmake = Get-Content (Join-Path $root 'CMakeLists.txt') -Raw -Encoding UTF8
$ver = if ($cmake -match 'project\(Tone_Tab VERSION ([0-9.]+)') { $Matches[1] } else { '0.0.0' }

$outDir  = Join-Path $root 'release'
$name    = "Tone_Tab-v$ver"
$stage   = Join-Path $outDir $name
$tmp     = Join-Path $outDir '_tmp'
$zipFile = Join-Path $outDir "$name.zip"

foreach ($p in @($stage, $tmp, $zipFile)) { if (Test-Path $p) { Remove-Item $p -Recurse -Force } }
New-Item -ItemType Directory -Force $stage | Out-Null
New-Item -ItemType Directory -Force $tmp | Out-Null

Write-Host "[1/5] Copying app, plug-in and tone assets..."
# Package the freshest build: the Release output if it is newer than the copy
# next to this script (build.bat refreshes that copy; a plain CMake build does not).
$exe = Join-Path $root 'Tone_Tab.exe'
$built = Join-Path $root 'build\Tone_Tab_artefacts\Release\Tone_Tab.exe'
if ((Test-Path $built) -and ((-not (Test-Path $exe)) -or (Get-Item $built).LastWriteTime -gt (Get-Item $exe).LastWriteTime)) { $exe = $built }
Write-Host "        app: $exe"
Copy-Item $exe (Join-Path $stage 'Tone_Tab.exe')

$vst3 = Join-Path $root 'build\Tone_TabPlugin_artefacts\Release\VST3\Tone_Tab.vst3'
if (Test-Path $vst3) {
    New-Item -ItemType Directory -Force (Join-Path $stage 'VST3') | Out-Null
    Copy-Item $vst3 (Join-Path $stage 'VST3') -Recurse
    Write-Host "        VST3: VST3\Tone_Tab.vst3"
} else {
    Write-Host "  note: VST3 not found (build with TONE_BUILD_PLUGIN=ON)" -ForegroundColor Yellow
}

$assets = Join-Path $root 'assets'
if (Test-Path $assets) { Copy-Item $assets (Join-Path $stage 'assets') -Recurse }
else { New-Item -ItemType Directory (Join-Path $stage 'assets') | Out-Null }

$gvDir = Join-Path $assets 'gervana'
if (Test-Path $gvDir) {
    $gvCount = (Get-ChildItem $gvDir -Include *.png,*.jpg -Recurse -File).Count
    if ($gvCount -lt 6) {
        Write-Host "  note: assets\gervana has only $gvCount artwork files (6 expected)" -ForegroundColor Yellow
    }
}

# Windows' built-in unzip fails with "Path too long" (0x80010135) when the
# extracted path exceeds MAX_PATH. A few community captures have very long
# file names; shorten them in the package only, keeping the original name as
# display metadata so the browser still shows it.
Write-Host "      Shortening long capture file names (Windows path limit)..."
$namDir   = Join-Path (Join-Path $stage 'assets') 'nam'
$shortened = 0
if (Test-Path $namDir)
{
    $indexPath = Join-Path $namDir 'index.json'
    if (Test-Path $indexPath)
    {
        $index = Get-Content $indexPath -Raw -Encoding UTF8 | ConvertFrom-Json
        $index = @($index)
        $renames = @{}
        $mapRows = @()
        foreach ($item in $index)
        {
            $rel = [string]$item.file
            if (-not $rel) { continue }
            $base = [IO.Path]::GetFileName($rel)
            if ($base.Length -le 100) { continue }

            $dir  = [IO.Path]::GetDirectoryName($rel)
            $stem = [IO.Path]::GetFileNameWithoutExtension($base)
            $sha  = [Security.Cryptography.SHA256]::Create()
            $hash = ([BitConverter]::ToString($sha.ComputeHash([Text.Encoding]::UTF8.GetBytes($rel.ToLowerInvariant())))).Replace('-', '').Substring(0, 8).ToLowerInvariant()
            $sha.Dispose()
            $trimmed = $stem.Substring(0, [Math]::Min(60, $stem.Length)).TrimEnd(' ', '.', '_')
            $newBase = "$trimmed`_$hash.nam"
            $newRel  = if ($dir) { Join-Path $dir $newBase } else { $newBase }
            $src = Join-Path $namDir $rel
            $dst = Join-Path $namDir $newRel
            if (-not (Test-Path -LiteralPath $src)) { throw "Index entry not found: $rel" }
            if (Test-Path -LiteralPath $dst) { throw "Shortened name collision: $newRel" }
            Move-Item -LiteralPath $src -Destination $dst

            $oldKey = $rel.Replace('\', '/')
            $newKey = $newRel.Replace('\', '/')
            if ($null -eq $item.metadata)
            {
                $item | Add-Member -NotePropertyName metadata -NotePropertyValue ([pscustomobject]@{ name = $stem })
            }
            elseif ([string]::IsNullOrEmpty([string]$item.metadata.name))
            {
                $item.metadata.name = $stem
            }
            $item.file = $newKey
            $renames[$oldKey] = $newKey
            $mapRows += [pscustomobject]@{ original = $oldKey; packaged = $newKey; display_name = $stem }
            $shortened++
        }

        if ($shortened -gt 0)
        {
            $json = ConvertTo-Json -InputObject $index -Depth 16
            [IO.File]::WriteAllText($indexPath, $json, (New-Object Text.UTF8Encoding($false)))
            $mapRows | Export-Csv (Join-Path $namDir 'PACKAGED_NAME_MAP.csv') -NoTypeInformation -Encoding UTF8

            Get-ChildItem (Join-Path $stage 'presets') -Filter *.xml -File -ErrorAction SilentlyContinue | ForEach-Object {
                $text = Get-Content $_.FullName -Raw -Encoding UTF8
                $updated = $text
                foreach ($k in $renames.Keys) { $updated = $updated.Replace($k, $renames[$k]) }
                if ($updated -ne $text) { [IO.File]::WriteAllText($_.FullName, $updated, (New-Object Text.UTF8Encoding($false))) }
            }
        }
        Write-Host ("        shortened: {0} of {1} models" -f $shortened, $index.Count)

        $missing = @($index | Where-Object { -not (Test-Path -LiteralPath (Join-Path $namDir ([string]$_.file))) })
        if ($missing.Count -gt 0) { throw ("Catalog points at {0} missing model file(s), e.g. {1}" -f $missing.Count, $missing[0].file) }
    }
}

Write-Host "      Bundling presets and settings..."
$myPresets = Join-Path ([Environment]::GetFolderPath('MyDocuments')) 'Tone_Tab\presets'
if (Test-Path $myPresets) {
    Copy-Item $myPresets (Join-Path $stage 'presets') -Recurse
    Write-Host ("        presets: {0}" -f (Get-ChildItem (Join-Path $stage 'presets') -Filter *.xml).Count)
}

$mySettings = Join-Path $env:APPDATA 'Tone_Tab\settings.xml'
if (Test-Path $mySettings) {
    [xml]$x = Get-Content $mySettings -Raw -Encoding UTF8
    $drop = @('audioDevice', 'guitarChannel', 'knownPlugins', 'tabRecent', 'tabLastFile', 'tabLastFolder',
              'tabWatchFolder', 'judgeCalibrationMs', 'defaultPresetsVersion', 'bundledPresetsStamp',
              'library.root', 'recording.root')
    foreach ($v in @($x.PROPERTIES.VALUE)) { if ($drop -contains $v.GetAttribute('name')) { [void]$x.PROPERTIES.RemoveChild($v) } }
    $setDir = New-Item -ItemType Directory (Join-Path $stage 'defaults')
    $x.Save((Join-Path $setDir.FullName 'settings.xml'))
    $cur = @($x.PROPERTIES.VALUE | Where-Object { $_.GetAttribute('name') -eq 'currentPreset' })
    if ($cur.Count -gt 0) { Write-Host ("        startup preset: {0}" -f $cur[0].GetAttribute('val')) }
}

$scores = New-Item -ItemType Directory (Join-Path $stage 'scores')
Set-Content (Join-Path $scores.FullName 'PUT_SCORES_HERE.txt') -Encoding UTF8 -Value @(
    'Put Guitar Pro files (.gp3 .gp4 .gp5 .gpx .gp) in this folder.',
    'The practice view opens here by default. You can also drag score files onto the window.')

Copy-Item (Join-Path $root 'licenses') (Join-Path $stage 'licenses') -Recurse
Copy-Item (Join-Path $root 'README.md') $stage
$docs = Join-Path $root 'docs'
if (Test-Path $docs) { Copy-Item $docs (Join-Path $stage 'docs') -Recurse }

Write-Host "[2/5] Bundling source (AGPLv3)..."
$src = Join-Path $tmp 'Tone_Tab-source'
New-Item -ItemType Directory $src | Out-Null
foreach ($item in @('Source', 'tests', 'tools', 'licenses', 'docs', 'CMakeLists.txt', 'CMakePresets.json',
                    'build.bat', 'package.bat', 'package.ps1', 'README.md', 'PLAN.md',
                    'NAMING.md', 'LICENSE', '.gitignore')) {
    $p = Join-Path $root $item
    if (Test-Path $p) { Copy-Item $p (Join-Path $src $item) -Recurse }
}
New-Item -ItemType Directory (Join-Path $src 'third_party') | Out-Null
foreach ($z in @('JUCE-9.0.4.zip', 'NAM-core.zip')) {
    $p = Join-Path $root "third_party\$z"
    if (Test-Path $p) { Copy-Item $p (Join-Path $src 'third_party') }
}
[IO.Compression.ZipFile]::CreateFromDirectory($src, (Join-Path $stage 'source.zip'),
    [IO.Compression.CompressionLevel]::Optimal, $true, [Text.Encoding]::UTF8)

Write-Host "[3/5] Creating archive..."
[IO.Compression.ZipFile]::CreateFromDirectory($stage, $zipFile,
    [IO.Compression.CompressionLevel]::Optimal, $true, [Text.Encoding]::UTF8)

Write-Host "[4/5] Cleaning temporary files..."
Remove-Item $tmp -Recurse -Force

$mb = [math]::Round((Get-Item $zipFile).Length / 1MB, 1)
Write-Host ""
Write-Host "Created: $zipFile ($mb MB)"
Write-Host "Staged:  $stage"
