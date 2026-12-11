# SubMaker

A small GUI for whisper.cpp. Pick one or more videos and get a `.srt` subtitle file next to each one.

`Friends.1x06.avi` produces `Friends.1x06.en.srt`, which [EchoDrill](https://github.com/tojoon884-gif/echodrill) loads automatically as the English track.

## Download

Ready-made builds are on the [latest release](https://github.com/tojoon884-gif/submaker/releases/latest):

- **Windows 10/11 (recommended):** download `SubMaker-Setup-<version>.exe` and run it. It installs SubMaker together with whisper.cpp and ffmpeg, so there is nothing else to set up. During setup you can choose:
  - **NVIDIA GPU acceleration:** about 5× faster on an NVIDIA card from the GTX 900 series or newer, with driver 560 or later. Without it, whisper runs on the CPU.
  - **Models**, downloaded during setup: `small.en` (466 MB, ticked by default) and `medium.en` (1.5 GB).

  The installer isn't signed, so if Windows says "Windows protected your PC", click **More info → Run anyway**.
- **Windows 10/11, SubMaker only:** download `SubMaker-windows-x64.zip` if you already have whisper.cpp and ffmpeg. See [Windows](#windows).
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
3. Pick a **model**:
   - `small.en` is a good balance of speed and accuracy.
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

SubMaker builds and runs on Windows 10/11 with the same code.

1. Install Qt 6 (MSVC 2022 64-bit) with the Qt Online Installer, plus Visual Studio 2022 Build Tools and CMake.
2. Install ffmpeg: `winget install Gyan.FFmpeg`. Or put `ffmpeg.exe` next to `submaker.exe` or in the whisper.cpp folder.
3. Get whisper.cpp: download `whisper-bin-x64.zip` from https://github.com/ggml-org/whisper.cpp/releases and unzip it. Or build it with `cmake -B build && cmake --build build --config Release`.
4. Download a model into its `models\` folder: `models\download-ggml-model.cmd small.en`. Or download `ggml-small.en.bin` from https://huggingface.co/ggerganov/whisper.cpp and put it in `models\`.
5. Build SubMaker in the "x64 Native Tools Command Prompt for VS 2022":

```bat
cmake -B build -DCMAKE_PREFIX_PATH=C:\Qt\6.8.3\msvc2022_64
cmake --build build --config Release
C:\Qt\6.8.3\msvc2022_64\bin\windeployqt.exe build\Release\submaker.exe
build\Release\submaker.exe
```

In SubMaker, set **whisper.cpp folder** to the folder that has `whisper-cli.exe` and `models\`.

**Windows installer:** `installer\build-whisper.cmd` builds whisper.cpp so it runs on any PC (all CPU variants plus CUDA 12 for NVIDIA cards), and `installer\make-installer.ps1` builds `SubMaker-Setup-<version>.exe` with Inno Setup. The script's header lists what to download first.

