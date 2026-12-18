# Collects SubMaker, whisper.cpp, ffmpeg and the CUDA runtime into installer\stage,
# then compiles SubMaker.iss with Inno Setup into installer\Output\SubMaker-Setup-<version>.exe.
#
# Before running it:
#   1. Download SubMaker-windows-x64.zip (GitHub release or Actions run) and unzip it.
#   2. Build whisper.cpp with build-whisper.cmd (CPU variants + CUDA).
#   3. winget install Gyan.FFmpeg   and   winget install JRSoftware.InnoSetup
#
# Example:
#   .\make-installer.ps1 -SubMakerDir F:\project\english_practice\SubMaker-windows-x64\SubMaker `
#                        -WhisperSrc F:\Whisper.cpp\whisper.cpp-1.9.6 -Version 0.1

param(
    [Parameter(Mandatory)] [string] $SubMakerDir,   # unzipped SubMaker-windows-x64\SubMaker
    [Parameter(Mandatory)] [string] $WhisperSrc,    # whisper.cpp source with build-dist\ from build-whisper.cmd
    [string] $FfmpegDir = (Get-ChildItem "$env:LOCALAPPDATA\Microsoft\WinGet\Packages\Gyan.FFmpeg*\ffmpeg-*" -Directory |
                           Sort-Object Name | Select-Object -Last 1).FullName,
    [string] $CudaDir = "C:\Program Files\NVIDIA GPU Computing Toolkit\CUDA\v13.5",
    [string] $Version = "0.2"
)
$ErrorActionPreference = "Stop"
$here = $PSScriptRoot
$stage = Join-Path $here "stage"
$whisperBin = Join-Path $WhisperSrc "build-dist\bin"
# CUDA 13 keeps its DLLs in bin\x64, CUDA 12 in bin
$cudaBin = @("$CudaDir\bin\x64", "$CudaDir\bin") | Where-Object { Test-Path "$_\cudart64_13.dll" } | Select-Object -First 1
if (-not $cudaBin) { $cudaBin = "$CudaDir\bin" }

function Assert-Path($p, $what) { if (-not (Test-Path $p)) { throw "$what not found: $p" } }
Assert-Path "$SubMakerDir\submaker.exe" "SubMaker"
Assert-Path "$whisperBin\whisper-cli.exe" "whisper.cpp build (run build-whisper.cmd)"
Assert-Path "$whisperBin\ggml-cuda.dll" "whisper.cpp CUDA backend"
Assert-Path "$FfmpegDir\bin\ffmpeg.exe" "ffmpeg (winget install Gyan.FFmpeg)"
Assert-Path "$cudaBin\cudart64_13.dll" "CUDA 13 runtime"
Assert-Path "$CudaDir\LICENSE" "CUDA license (NVIDIA EULA)"

if (Test-Path $stage) { Remove-Item $stage -Recurse -Force }
$null = New-Item -ItemType Directory "$stage\app", "$stage\whisper", "$stage\whisper-cuda", "$stage\licenses"

# SubMaker + Qt (vc_redist is run by setup, not installed)
Copy-Item "$SubMakerDir\*" "$stage\app" -Recurse -Exclude "vc_redist.x64.exe"
Copy-Item "$SubMakerDir\vc_redist.x64.exe" $stage
Copy-Item "$FfmpegDir\bin\ffmpeg.exe" "$stage\app"

# whisper.cpp: CLI, core libraries and every CPU variant; CUDA backend separately
Copy-Item "$whisperBin\whisper-cli.exe", "$whisperBin\whisper.dll", "$whisperBin\ggml.dll", "$whisperBin\ggml-base.dll" "$stage\whisper"
Copy-Item "$whisperBin\ggml-cpu-*.dll" "$stage\whisper"
Copy-Item "$whisperBin\ggml-cuda.dll" "$stage\whisper-cuda"
Copy-Item "$cudaBin\cudart64_13.dll", "$cudaBin\cublas64_13.dll", "$cudaBin\cublasLt64_13.dll" "$stage\whisper-cuda"

# Licenses
Copy-Item "$here\THIRD-PARTY-NOTICES.txt" "$stage\licenses"
Copy-Item "$WhisperSrc\LICENSE" "$stage\licenses\whisper.cpp-LICENSE.txt"
Copy-Item "$FfmpegDir\LICENSE" "$stage\licenses\ffmpeg-LICENSE.txt"
Copy-Item "$CudaDir\LICENSE" "$stage\licenses\NVIDIA-CUDA-EULA.txt"

# Remove "downloaded from the internet" marks so the installed files don't warn
Get-ChildItem $stage -Recurse -File | Unblock-File

$iscc = @("$env:LOCALAPPDATA\Programs\Inno Setup 6\ISCC.exe", "${env:ProgramFiles(x86)}\Inno Setup 6\ISCC.exe") |
        Where-Object { Test-Path $_ } | Select-Object -First 1
if (-not $iscc) { throw "Inno Setup not found: winget install JRSoftware.InnoSetup" }
& $iscc "/DAppVersion=$Version" (Join-Path $here "SubMaker.iss")
if ($LASTEXITCODE -ne 0) { throw "Inno Setup failed ($LASTEXITCODE)" }
Get-Item (Join-Path $here "Output\SubMaker-Setup-$Version.exe")
