# Read It Desktop

This is a cross-platform C++ desktop version of Read It, built with Qt Widgets and Qt TextToSpeech.

## Requirements

- CMake 3.21 or newer
- A C++17 compiler
- Qt 6.6 or newer, including the Widgets and TextToSpeech modules
- A speech engine and voices supported by the operating system

## Build

Configure with the Qt installation directory as `CMAKE_PREFIX_PATH` when Qt is not already on `CMAKE_PREFIX_PATH`:

```powershell
cmake -S desktop -B desktop\build -DCMAKE_PREFIX_PATH=C:\Qt\6.8.3\msvc2022_64
cmake --build desktop\build --config Release
```

Run `ReadItDesktop` from the generated build output. On Windows, use the Qt kit that matches the compiler used to build the app.

Speech engines and available voices depend on the platform and installed system voices. Word and sentence highlighting also requires a speech engine that reports word-by-word progress. The app saves its draft and preferences using Qt's platform-specific settings storage.
