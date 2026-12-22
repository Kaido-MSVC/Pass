$ErrorActionPreference = 'Stop'
Set-Location -LiteralPath $PSScriptRoot
if (!(Test-Path -LiteralPath 'build\Pass.exe')) { throw 'Run build.cmd first.' }
$qtBin = 'D:\qt\6.12.1\msvc2022_64\bin'

# The version comes only from project(VERSION) in CMakeLists.txt.
$projectLine = Select-String -LiteralPath 'CMakeLists.txt' -Pattern '^\s*project\(Pass VERSION (\d+\.\d+\.\d+)' | Select-Object -First 1
if (!$projectLine) { throw 'Could not read the project version from CMakeLists.txt.' }
$version = $projectLine.Matches[0].Groups[1].Value
$tag = "$version-Plus"
if ((Get-Item -LiteralPath 'build\Pass.exe').VersionInfo.ProductVersion -ne "$version Plus") { throw "build\Pass.exe is not version $version Plus. Run build.cmd first." }

# The runtime must not be older than the MSVC 14.52 toolset that builds Pass.
$redistBase = 'C:\Program Files\Microsoft Visual Studio\18\Community\VC\Redist\MSVC'
$minimum = [version]'14.52'
$redist = Get-ChildItem -LiteralPath $redistBase -Directory |
    Where-Object { $_.Name -match '^\d+\.\d+\.\d+$' -and [version]$_.Name -ge $minimum } |
    Sort-Object { [version]$_.Name } -Descending |
    ForEach-Object { Join-Path $_.FullName 'vc_redist.x64.exe' } |
    Where-Object { Test-Path -LiteralPath $_ } |
    Select-Object -First 1
if (!$redist) { throw "No vc_redist.x64.exe $minimum or newer under $redistBase." }
$redistVersion = (Get-Item -LiteralPath $redist).VersionInfo
if ([version]::new($redistVersion.FileMajorPart, $redistVersion.FileMinorPart) -lt $minimum) { throw "$redist is older than $minimum." }
Write-Output "VC++ runtime installer: $redist"

$portable = Join-Path $PSScriptRoot "dist\portable-v$tag"
# Start from an empty folder so files removed from the project (or from windeployqt output) don't linger in the ZIP/installer.
if (Test-Path -LiteralPath $portable) { Remove-Item -LiteralPath $portable -Recurse -Force }
New-Item -ItemType Directory -Path $portable, 'dist\installer' -Force | Out-Null
Copy-Item -LiteralPath 'build\Pass.exe' -Destination $portable
$originalPath = $env:PATH
$env:PATH = "$qtBin;$originalPath"
# Qt Widgets draws in software, so no OpenGL fallback or D3D compiler is needed.
# TLS, network and touch plugins are unused; ICO and SVG are the only image formats kept.
& "$qtBin\windeployqt.exe" --release --no-translations --no-compiler-runtime `
    --no-opengl-sw --no-system-d3d-compiler `
    --skip-plugin-types tls,networkinformation,generic `
    --exclude-plugins qgif,qicns,qjpeg,qpdf,qtga,qtiff,qwbmp,qwebp `
    --dir $portable 'build\Pass.exe'
if ($LASTEXITCODE -ne 0) { throw 'windeployqt failed.' }
Copy-Item -LiteralPath 'LICENSE.txt','README.md','PLUS.md','THIRD_PARTY_NOTICES.md','RELEASE-NOTES.md' -Destination $portable
Copy-Item -LiteralPath 'LICENSES' -Destination $portable -Recurse -Force

# The portable folder must start on its own: hide every Qt installation from it.
$saved = @{}
foreach ($name in 'QT_PLUGIN_PATH','QT_QPA_PLATFORM_PLUGIN_PATH','QT_QPA_PLATFORM') {
    $saved[$name] = [Environment]::GetEnvironmentVariable($name)
    [Environment]::SetEnvironmentVariable($name, $null)
}
$env:PATH = "$env:SystemRoot\System32;$env:SystemRoot"
try {
    $smoke = Start-Process -FilePath (Join-Path $portable 'Pass.exe') -ArgumentList '--smoke-test' -WorkingDirectory $portable -PassThru
    $null = $smoke.Handle
    if (!$smoke.WaitForExit(30000)) { $smoke.Kill(); throw 'Portable smoke test timed out.' }
    if ($smoke.ExitCode -ne 0) { throw "Portable smoke test failed (exit $($smoke.ExitCode))." }
} finally {
    $env:PATH = $originalPath
    foreach ($name in $saved.Keys) { [Environment]::SetEnvironmentVariable($name, $saved[$name]) }
}
Write-Output 'Portable smoke test passed.'

$payload = @(Get-ChildItem -LiteralPath $portable -File -Recurse | ForEach-Object { $_.FullName.Substring($portable.Length + 1) })
# An upgrade deletes the retired files, so none of them may be shipped again.
$retired = @(Select-String -LiteralPath 'installer\legacy-files.nsh' -Pattern '^\s*Delete "\$INSTDIR\\(.+)"' | ForEach-Object { $_.Matches[0].Groups[1].Value })
$conflict = @($retired | Where-Object { $_ -in $payload })
if (!$retired -or $conflict) { throw "installer\legacy-files.nsh is empty or lists shipped files: $($conflict -join ', ')" }
$uninstall = @($payload | ForEach-Object { 'Delete "$INSTDIR\' + $_ + '"' })
foreach ($dir in Get-ChildItem -LiteralPath $portable -Directory -Recurse | Sort-Object { $_.FullName.Length } -Descending) {
    $uninstall += 'RMDir "$INSTDIR\' + $dir.FullName.Substring($portable.Length + 1) + '"'
}
[IO.File]::WriteAllLines((Join-Path $PSScriptRoot 'installer\uninstall-files.nsh'), [string[]]$uninstall, [Text.UTF8Encoding]::new($true))
& 'C:\Program Files (x86)\NSIS\makensis.exe' /INPUTCHARSET UTF8 /V2 "/DPASS_VERSION=$version" "/DVC_REDIST=$redist" installer\pass.nsi
if ($LASTEXITCODE -ne 0) { throw 'NSIS failed.' }
Compress-Archive -Path "$portable\*" -DestinationPath "dist\Pass-$tag-win64-portable.zip" -Force

# A separate list per version keeps the checksums of earlier releases untouched.
$sums = foreach ($file in "dist\Pass-$tag-win64-portable.zip", "dist\installer\Pass-$tag-win64-setup.exe") {
    (Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash.ToLowerInvariant() + '  ' + (Split-Path -Leaf $file)
}
[IO.File]::WriteAllLines((Join-Path $PSScriptRoot "dist\SHA256SUMS-v$tag.txt"), [string[]]$sums, [Text.UTF8Encoding]::new($false))
$sums
Write-Output 'Portable ZIP and installer are ready in dist.'
