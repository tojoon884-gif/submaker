@echo off
rem Builds whisper.cpp for the SubMaker installer, so it runs on any 64-bit Windows PC:
rem  - GGML_BACKEND_DL + GGML_CPU_ALL_VARIANTS: one ggml-cpu-*.dll per CPU generation,
rem    the best one for the PC is picked at run time (no AVX2-only crash on old CPUs).
rem  - GGML_CUDA: ggml-cuda.dll for NVIDIA GPUs. It is loaded only when it works,
rem    otherwise whisper falls back to the CPU.
rem    Built with CUDA 13.x for 75 Turing (GTX 16xx/RTX 20xx), 86 Ampere (RTX 30xx), 89 Ada (RTX 40xx)
rem    and 120 Blackwell (RTX 50xx) + PTX, so newer cards JIT-compile it. CUDA 13 can't build for
rem    Maxwell (GTX 9xx) or Pascal (GTX 10xx): on those cards whisper runs on the CPU.
rem
rem Usage: build-whisper.cmd <whisper.cpp source folder>
rem Output: <source>\build-dist\bin

setlocal
set "SRC=%~1"
if "%SRC%"=="" set "SRC=C:\whisper.cpp"
if not defined CUDA_PATH set "CUDA_PATH=C:\Program Files\NVIDIA GPU Computing Toolkit\CUDA\v13.5"
set "VS=C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools"
set "CMAKE=C:\Program Files\CMake\bin\cmake.exe"

call "%VS%\VC\Auxiliary\Build\vcvars64.bat" >nul || exit /b 1
set "PATH=%VS%\Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja;%CUDA_PATH%\bin;%PATH%"

cd /d "%SRC%" || exit /b 1
"%CMAKE%" -B build-dist -G Ninja -DCMAKE_BUILD_TYPE=Release ^
  -DBUILD_SHARED_LIBS=ON -DGGML_NATIVE=OFF -DGGML_BACKEND_DL=ON -DGGML_CPU_ALL_VARIANTS=ON ^
  -DGGML_CUDA=ON "-DCMAKE_CUDA_ARCHITECTURES=75-real;86-real;89-real;120" ^
  -DWHISPER_BUILD_TESTS=OFF -DWHISPER_BUILD_SERVER=OFF || exit /b 1
"%CMAKE%" --build build-dist -j 4 || exit /b 1
echo BUILD OK
