# Yvonta Aura

**Yvonta Aura** is an interactive, real-time AI persona client written in C. Built as part of the [Yvonta](https://yvonta.com) ecosystem, Aura brings digital clones to life with real-time audio visualization, FFT spectrum processing, vowel-based lip-syncing, and 3D visual rendering for both Linux desktop and Android.

> **⚠️ Server Requirement:** Aura is a client application and requires **[Yvonta Axon](https://github.com/Yvonta/axon)** running as the backend server to function. Make sure you have Axon set up and running before launching Aura.

---

## ✨ Features

* **Real-Time AI Persona Interaction:** Connects seamlessly to the **[Yvonta Axon](https://github.com/Yvonta/axon)** server over WebSockets (`libwebsockets`).
* **Audio Processing & Lip-Sync:** Built-in FFT processor, ring buffers, audio gain control, and real-time vowel detection for synchronized facial/visual animations.
* **3D & Visual Display:** Powered by [raylib](https://raylib.com) for smooth 3D rendering, audio spectrum visualizers, and dynamic subtitles.
* **Hardware Integration:** Includes support for LCUS USB relay control (`lcusrelay`).
* **Cross-Platform:** Compiles natively for **Linux (x86_64)** (including `.deb` packaging) and **Android (`arm64-v8a`)**.

---

## 🛠️ Prerequisites

### 1. Backend Server
* **[Yvonta Axon](https://github.com/Yvonta/axon):** Required server application that handles the AI persona logic, voice processing, and WebSocket communication.

### 2. Linux (Ubuntu / Debian)
Ensure you have a C11-compatible compiler, CMake (3.22+), and the required development libraries installed:

```bash
sudo apt update
sudo apt install -y build-essential cmake pkg-config git \
    libwebsockets-dev libx11-dev libxrandr-dev libxinerama-dev \
    libxcursor-dev libxi-dev libgl1-mesa-dev libasound2-dev
```

*(Note: Make sure `raylib` is cloned or initialized in the root `raylib/` directory, or installed system-wide.)*

### 3. Android (`arm64-v8a`)
* Android NDK (with `ANDROID_NDK` environment variable configured)
* Prebuilt static libraries (`libcurl.a`, `libwebsockets.a`, `libmbedtls.a`, `libmbedx509.a`, `libmbedcrypto.a`) located in `third_party/android/arm64-v8a/`

---

## 🚀 Building from Source

### 1. Clone the Repository
```bash
git clone --recursive https://github.com
cd aura
```

### 2. Build for Linux
```bash
mkdir -p build && cd build
cmake ..
cmake --build . -j$(nproc)
```
The compiled binary will be output as `aura-bin`.

### 3. Build a `.deb` Package (Ubuntu / Debian)
From inside the `build/` directory, run `cpack` to generate a ready-to-install Debian package:
```bash
cpack
```
The `.deb` file will be generated in the `build-deb/` directory. Install it using:
```bash
sudo apt install ../build-deb/yvonta-aura_*.deb
```

### 4. Build for Android (`arm64-v8a`)
```bash
mkdir -p build-android && cd build-android
cmake .. \
    -DCMAKE_TOOLCHAIN_FILE=$ANDROID_NDK/build/cmake/android.toolchain.cmake \
    -DANDROID_ABI=arm64-v8a \
    -DANDROID_PLATFORM=android-24
cmake --build . -j$(nproc)
```

---

## ⚙️ Configuration & Usage

1. Start your **[Yvonta Axon](https://github.com/Yvonta/axon)** server instance.
2. When installed via the `.deb` package on Linux, configure Aura by editing:
   ```text
   /etc/yvonta/aura.conf
   ```
   Set the WebSocket host/port to match your running Axon server, along with your preferred voice profile and display settings. *(Package updates will preserve your local configuration changes.)*
3. Launch the client via your application menu or by running `aura` in your terminal.

---

## 📁 Project Structure

```text
├── assets/          # Application icons and visual assets
├── config/          # Default configuration files (aura.conf)
├── include/         # C header files
├── packaging/       # Linux desktop entry & AppStream metainfo
├── raylib/          # Raylib graphics library source
├── scripts/         # Wrapper and launch scripts (aura.sh)
├── src/             # Core C source files (audio, FFT, 3D, WebSockets, state machine)
└── third_party/     # Precompiled Android dependencies
```

---

## 📄 License

This project is released under the **CC0 1.0 Universal (Public Domain Dedication)** license. See the [LICENSE](LICENSE) file for details.

---

## 🌐 Links & Contact

* **Website:** [https://yvonta.com](https://yvonta.com)
* **Backend Server:** [https://github.com/Yvonta/axon](https://github.com/Yvonta/axon)
* **Maintainer:** Dirk Jan Buter (<hello@yvonta.com>)
