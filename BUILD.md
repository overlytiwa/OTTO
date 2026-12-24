# Build OTTO 0.3.0

For the packaged Windows version, extract the ZIP and open `OTTO.exe`. P controls power and F1 opens the hidden developer window. One deliberate tap while awake activates the microphone, including in the default local mock. The video uses simulated input.

Run build commands from the extracted source root. Use CMake 3.22 or later, C++17 and a C compiler. CMake downloads SHA-256-pinned SDL 2.32.10 and LVGL 9.2.2 on the first desktop configure. For an offline rebuild, append `-DFETCHCONTENT_SOURCE_DIR_SDL2=/absolute/path/to/SDL2-2.32.10 -DFETCHCONTENT_SOURCE_DIR_LVGL=/absolute/path/to/lvgl-9.2.2` to the configure command.

## Windows x64

Use Visual Studio 2022 with Desktop development with C++ and the Windows SDK.

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc --parallel 6
ctest --preset windows-msvc
.\build\windows-msvc\Release\OTTO.exe
.\scripts\package-windows.ps1
```

## Linux and automated checks

Install Ninja, the libcurl development package 7.85 or newer, Python 3 and OpenSSL. For an interactive window and microphone, install X11 or Wayland and ALSA development packages before configuring, or use an installed SDL2 development package with `-DOTTO_SYSTEM_SDL=ON`. The tests can run headlessly.

```sh
cmake --preset linux-release
cmake --build --preset linux-release --parallel 6
ctest --preset linux-release
cmake --build build/linux-release --target otto_https_check
python3 tests/https_fixture.py build/linux-release/otto_https_check
./build/linux-release/OTTO
```

The first five commands are also covered by `./scripts/verify.sh linux-release`. The loopback HTTPS test uses a temporary certificate. Run `./scripts/verify.sh linux-core` to test just the shared logic and unconfigured board with CMake, Ninja and the compilers.

## Cross-build and package

Add the LLVM-MinGW x64 UCRT toolchain and Ninja to PATH on Linux. This builds the Windows executable without running it.

```sh
./scripts/build-windows-cross.sh
python3 scripts/package.py --windows build/windows-cross/OTTO.exe
python3 scripts/package.py
```

## Silent screen replay

```sh
./build/linux-release/OTTO --film | ffmpeg -f rawvideo -framerate 30 -pixel_format bgra -video_size 320x480 -i - -an -c:v libx264 -crf 13 -pix_fmt yuv420p -movflags +faststart OTTO-Preview-0.3.0.mp4
```

`--smoke` checks the SDL event queue and actual framebuffer. `--still` writes one neutral BGRA frame. All replay modes bypass real capture and ignore the configured service.

## ESP32-S3

In a configured ESP-IDF 5.3 or later shell run `./scripts/build-esp32s3.sh`. This targets the board adapter project under `ports/esp_idf`. The supplied stub safely declines initialization. A real board needs drivers and validation before flashing.
