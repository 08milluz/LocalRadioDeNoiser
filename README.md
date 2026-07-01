# Denoise RF Signal

Qt 6 desktop application scaffold for low-latency RF audio denoising.

The first pass provides:

- Audio input selection through Qt Multimedia.
- Audio output selection through Qt Multimedia.
- Live audio passthrough from selected input to selected output.
- A noise-reduction toggle.
- A model selector wired through a small processor factory.
- A denoiser interface with a bypass implementation.
- Local RNNoise speech denoising for human voice audio.

RNNoise support is enabled by default. CMake downloads the pinned RNNoise source and default model into the build directory, then compiles them into the app as a static library.

The model selector remains available while streaming. Changing the selected model automatically stops the current stream, switches the processor, and resumes with the same input and output devices.

## Build

Install Qt 6.5 or newer with the Widgets and Multimedia modules, then configure with CMake:

```powershell
cmake -S . -B build
cmake --build build
```

Run the built `DenoiseRfSignalApp` executable from the build directory.

On macOS, build the app bundle so the included microphone permission description is applied.

## Build in VS Code

Recommended VS Code extensions:

- CMake Tools: `ms-vscode.cmake-tools`
- C/C++: `ms-vscode.cpptools`
- CMake language support: `twxs.cmake`

The Qt VS Code extension is optional for this project. The app uses Qt Widgets and CMake, so CMake Tools is the main integration point.

After opening this folder in VS Code:

1. Install the recommended extensions when VS Code prompts you.
2. Select the `Local Qt MinGW Debug` CMake preset from the CMake Tools status bar.
3. If CMake Tools asks for a kit, choose the MinGW kit under `C:\Qt\Tools\mingw1310_64`.
4. Run `CMake: Build` from the command palette, or use `Terminal > Run Build Task`.
5. Press `F5` and choose `Run Denoise RF Signal` to launch the debug build.

This repository also includes `Local Qt MinGW Release`, which uses the same Qt installation discovered at `C:\Qt\6.11.1\mingw_64`.

If you install Qt somewhere else, set `QT_ROOT` to your Qt kit directory and use the `Debug with QT_ROOT` or `Release with QT_ROOT` preset.

Example for the current PowerShell terminal:

```powershell
$env:QT_ROOT="C:\Qt\6.8.0\msvc2022_64"
cmake --preset debug-qt-root
cmake --build --preset debug-qt-root
```

To persist the variable for future VS Code sessions:

```powershell
setx QT_ROOT "C:\Qt\6.8.0\msvc2022_64"
```

Restart VS Code after using `setx`.

## Initial Audio Design

The app prefers 48 kHz mono 16-bit PCM when both selected devices support it. RNNoise requires that format and processes 480-sample frames, which is 10 ms at 48 kHz. The app buffers partial input until a complete RNNoise frame is available.

If the selected devices do not share that format, the audio controller falls back through a short list of common formats. The chosen format is shown in the UI once streaming starts.

The denoiser API is defined in `src/denoise/INoiseReducer.h`. Add new processors to `src/denoise/NoiseReducerFactory.cpp` so they appear in the model selector. Implementations should do all model loading outside the live `process()` callback and keep callback work bounded and allocation-light.

To build without RNNoise:

```powershell
cmake -S . -B build-no-rnnoise -DDENOISE_ENABLE_RNNOISE=OFF
cmake --build build-no-rnnoise
```
