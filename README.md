# SubMaker

A small GUI for whisper.cpp. Pick one or more videos and get a `.srt` subtitle file next to each one.

`Friends.1x06.avi` produces `Friends.1x06.en.srt`, which [EchoDrill](https://github.com/tojoon884-gif/echodrill) loads automatically as the English track.

## Download

Ready-made builds are on the [latest release](https://github.com/tojoon884-gif/submaker/releases/latest):

- **Windows 10/11 (recommended):** download `SubMaker-Setup-<version>.exe` and run it. It installs SubMaker together with whisper.cpp and ffmpeg, so there is nothing else to set up. During setup you can choose:
  - **NVIDIA GPU acceleration:** about 5× faster on an NVIDIA card from the GTX 16 or RTX 20 series or newer, with driver 580 or later. Without it, or on older cards, whisper runs on the CPU.
  - **Models**, downloaded during setup: `large-v3-turbo` (574 MB, every language, ticked on PCs with an NVIDIA card), `small.en` (466 MB, ticked on other PCs) and `medium.en` (1.5 GB).

  The installer isn't signed, so if Windows says "Windows protected your PC", click **More info → Run anyway**.
- **Windows 10/11, SubMaker only:** download `SubMaker-windows-x64.zip` if you already have whisper.cpp and ffmpeg. See [Use the zip or your own whisper.cpp](#use-the-zip-or-your-own-whispercpp).
- **Linux Mint 22 / Ubuntu 24.04:** download `submaker_<version>_amd64.deb`, then run `sudo apt install ./submaker_*.deb`. You also need ffmpeg and whisper.cpp, as described under [Build](#build).

## Build

```bash
cd ~/project/english_practice/SubMaker
cmake -B build -DCMAKE_PREFIX_PATH=$HOME/Qt/6.12.1/gcc_64   # or leave this out to use the system Qt
cmake --build build -j
./build/submaker                      # or: ./build/submaker ../videos/*.avi
```

You also need:
- `ffmpeg`: `sudo apt install ffmpeg`
- whisper.cpp, built in `~/project/english_practice/whisper.cpp` (`cmake -B build && cmake --build build -j`)
- at least one model: `./models/download-ggml-model.sh small.en`

## Use

1. **Add videos…**, or drop video files or a whole folder onto the window.
2. Check the **whisper.cpp folder**. SubMaker finds `build/bin/whisper-cli` there and lists the models in `models/`.
3. Pick a **model**. SubMaker picks `large-v3-turbo-q5_0` if it is in `models/` (else `small.en`):
   - `large-v3-turbo-q5_0` is the most accurate and still fast: large-v3 accuracy at roughly medium speed, in a
     574 MB file. It understands every language. Get it with `download-ggml-model large-v3-turbo-q5_0`.
   - `small.en` is a good balance of speed and accuracy on slower computers.
   - `medium.en` is more accurate but about 3× slower.
   - `*.en` models only understand English. Pick a multilingual model (for example `small`) for other languages.
4. Click **Generate subtitles**. Transcribed lines appear in the log as whisper works.

Each file takes two steps:
- ffmpeg extracts the audio as 16 kHz mono WAV into a temporary folder, which is deleted afterwards.
- `whisper-cli` transcribes it and writes `<video name>.<language>.srt`.

Existing `.srt` files are skipped unless you tick **Overwrite**. **Cancel** stops the current file. Your settings are remembered.

## Icon and menu entry

The icon is built into the program (`icons/`). To add SubMaker to the Linux Mint menu with its icon, run `sudo cmake --install build`.

## Windows

### Install

Run `SubMaker-Setup-<version>.exe` from the [latest release](https://github.com/tojoon884-gif/submaker/releases/latest). Setup asks for administrator rights, then installs to `C:\Program Files\SubMaker`:

| Part | Where | Component in setup |
|---|---|---|
| SubMaker and Qt | `submaker.exe` and DLLs | always |
| ffmpeg | `ffmpeg.exe` | always |
| whisper.cpp for the CPU | `whisper\whisper-cli.exe` and `ggml-cpu-*.dll` (the best one for your processor is picked automatically) | always |
| NVIDIA GPU acceleration (650 MB) | `whisper\ggml-cuda.dll` and the CUDA 13 runtime | **NVIDIA GPU acceleration**, ticked when an NVIDIA driver is installed |
| Models | `whisper\models\ggml-large-v3-turbo-q5_0.bin`, `ggml-small.en.bin`, `ggml-medium.en.bin` | **large-v3-turbo** (574 MB, ticked when an NVIDIA driver is installed), **small.en** (466 MB, ticked otherwise) and **medium.en** (1.5 GB), downloaded during setup |

Setup points SubMaker's **whisper.cpp folder** at `C:\Program Files\SubMaker\whisper`, so you can start right away: open SubMaker from the Start menu, add videos, and click **Generate subtitles**. If SubMaker was already set up with a working whisper.cpp folder of your own, setup keeps that setting.

- **The SmartScreen warning:** the installer isn't signed, so Windows may say "Windows protected your PC". Click **More info → Run anyway**.
- **NVIDIA:** whisper uses the GPU when the card and driver support it, and the CPU otherwise. You need a GTX 16 or RTX 20 series card or newer, and an NVIDIA driver of version 580 or later. Older cards (GTX 900 and GTX 10 series) run whisper on the CPU. The GPU part is about 5× faster than the CPU.
- **More models:** download another `ggml-*.bin` from [Hugging Face](https://huggingface.co/ggerganov/whisper.cpp) into `C:\Program Files\SubMaker\whisper\models` (this needs administrator rights), then click **Rescan** in SubMaker. You can also run setup again and tick another model.
- **Changing or removing it:** run setup again to add or remove parts, or uninstall SubMaker in **Settings → Apps**. Uninstalling deletes the `models` folder, including models you added yourself, but keeps your settings.

### Use the zip or your own whisper.cpp

`SubMaker-windows-x64.zip` contains SubMaker only. To use it, or a SubMaker you built yourself:

1. Install ffmpeg: `winget install Gyan.FFmpeg`. Or put `ffmpeg.exe` next to `submaker.exe` or in the whisper.cpp folder.
2. Get whisper.cpp: download `whisper-bin-x64.zip` from https://github.com/ggml-org/whisper.cpp/releases and unzip it. Or build it with `cmake -B build && cmake --build build --config Release`.
3. Download a model into its `models\` folder: `models\download-ggml-model.cmd small.en`. Or download `ggml-small.en.bin` from https://huggingface.co/ggerganov/whisper.cpp and put it in `models\`.
4. SubMaker looks in `C:\whisper.cpp` by default. If yours is elsewhere, set **whisper.cpp folder** to the folder
   that has `whisper-cli.exe` and `models\`.

### Build from source

1. Install Qt 6 (MSVC 2022 64-bit) with the Qt Online Installer, plus Visual Studio 2022 Build Tools and CMake.
2. Build SubMaker in the "x64 Native Tools Command Prompt for VS 2022":

```bat
cmake -B build -DCMAKE_PREFIX_PATH=C:\Qt\6.8.3\msvc2022_64
cmake --build build --config Release
C:\Qt\6.8.3\msvc2022_64\bin\windeployqt.exe build\Release\submaker.exe
build\Release\submaker.exe
```

Then set up ffmpeg, whisper.cpp and a model as in [Use the zip or your own whisper.cpp](#use-the-zip-or-your-own-whispercpp).

### Build the installer

The installer is built in two steps. You need:
- Visual Studio 2022 Build Tools with C++ and CMake
- the NVIDIA CUDA Toolkit **13.x** (`build-whisper.cmd` and `make-installer.ps1` default to 13.5)
- [Inno Setup](https://jrsoftware.org/isinfo.php) (`winget install JRSoftware.InnoSetup`)

1. Build whisper.cpp so it runs on any PC:

   ```powershell
   installer\build-whisper.cmd <whisper.cpp source folder>
   ```

   - **Output:** the result goes to `<whisper.cpp source folder>\build-dist\bin`.
   - **What it builds:** a `ggml-cpu-*.dll` for each processor generation, and CUDA code for NVIDIA cards from the GTX 16 and RTX 20 series to the RTX 50 series. Newer cards compile that CUDA code for themselves the first time it runs. CUDA 13 can't build for GTX 900 and GTX 10 series cards, so those run whisper on the CPU.
   - **Time:** compiling the CUDA part takes one to two hours.
2. Collect everything and compile `installer\SubMaker.iss`:

   ```powershell
   .\installer\make-installer.ps1 -SubMakerDir <unzipped release>\SubMaker -WhisperSrc <whisper.cpp source folder> -Version 0.2
   ```

   It takes ffmpeg from `winget install Gyan.FFmpeg` and the CUDA runtime from the CUDA Toolkit. The script's header lists everything it needs.

The result is `installer\Output\SubMaker-Setup-<version>.exe`. Upload it to the release with `gh release upload v<version> installer\Output\SubMaker-Setup-<version>.exe`.

