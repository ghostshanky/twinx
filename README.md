# 🧩 Twinx

Twinx is a local-network, bidirectional remote access system that enables seamless and secure control between a Windows PC and an Android device—without cloud dependency, repeated confirmations, or user interaction on the target device after setup.

**One network. One password. Two devices. Full control.**

## 📦 Distribution Format

Twinx is distributed as native applications:

- 🪟 **Windows PC**: `Twinx.exe`
- 🤖 **Android**: `Twinx.apk`

No browser-based control, no cloud dashboard, no third-party login.

## 🚀 Project Overview

Twinx enables mutual remote access between a PC and an Android phone when both devices are connected to the same local network (LAN/Wi-Fi). Once authenticated using a shared password, either device can fully control the other—including screen, input, files, clipboard, and system actions.

Twinx runs as a background service on both devices, enabling access even when the UI is minimized or closed.

## ✨ Key Highlights

- 🔒 **Local-only** (no cloud, no external servers)
- 🔑 **Single shared password authentication**
- 🔁 **Bidirectional control** (PC ↔ Android)
- ⚡ **No confirmation required** on target device after setup
- 🧠 **Automation-ready architecture**
- 🖥️ **System-level access**
- 📱 **Accessibility-powered Android control**
- 🔐 **End-to-end encrypted communication**
- 📦 **Native EXE & APK builds**

## 🧠 Core Concept

Twinx works by running a native background service on both devices:

- `Twinx.exe` runs as a Windows Service
- `Twinx.apk` runs a Foreground + Accessibility Service

Once both are active on the same network, devices automatically discover each other and establish a secure encrypted session.

```
┌──────────────┐         Encrypted LAN         ┌──────────────┐
│  Windows PC  │  ◀────────────────────────▶  │   Android    │
│  Twinx.exe   │                               │  Twinx.apk  │
└──────────────┘                               └──────────────┘
```

## 🔐 Security Model

Twinx follows a local-first, zero-cloud security model:

- AES-256 encrypted communication
- Password-derived session keys
- Device fingerprint verification
- Local network restriction
- No telemetry
- No data leaves your LAN

Twinx does not require an internet connection to function.

## 🧩 Features

### 🖥️ PC → Android (via Twinx.exe)
- Live Android screen streaming
- Touch simulation (tap, swipe, scroll)
- Hardware button control (Back, Home, Recents)
- App launch & termination
- File browsing & transfer
- Clipboard sync
- Media control
- Optional shell execution (Shizuku)

### 📱 Android → PC (via Twinx.apk)
- Live PC screen streaming
- Mouse & keyboard control
- File system access
- File transfer
- Clipboard sync
- Media & volume control
- CMD/PowerShell execution
- Screenshots & screen recording

### 🤖 Automation (Planned)
- Cross-device automation rules
- Macro recording
- Task scheduling
- Background triggers
- Voice assistant integration (future)
- AI-based command execution (future)

## 🛠️ Tech Stack

### 🪟 Windows (Twinx.exe)
- **Language**: C++
- **Service Type**: Windows Service
- **UI**: Electron/Tauri
- **Screen Capture**: DXGI/GDI
- **Input Control**: WinAPI hooks
- **Networking**: TCP + UDP
- **Encryption**: OpenSSL/libsodium

### 🤖 Android (Twinx.apk)
- **Language**: Kotlin
- **Screen Capture**: MediaProjection API
- **Input Control**: Accessibility Service
- **Background Execution**: Foreground Service
- **Networking**: Secure sockets
- **Encryption**: AES + PBKDF2
- **Optional Advanced**: Shizuku/Root (not mandatory)

## 🌐 Network Architecture

### Device Discovery
- UDP broadcast on local network
- Automatic device listing
- No IP or port entry required

### Connection Flow
1. `Twinx.exe` and `Twinx.apk` start
2. Devices auto-discover on LAN
3. User selects device
4. Shared password authentication
5. Secure encrypted session established
6. Full remote access enabled

## 📁 Project Structure

```
twinx/
├── pc/
│   ├── core/          # C++ Windows Service
│   ├── ui/            # Desktop UI
│   ├── network/       # Encryption & sockets
│   └── input/         # Mouse & keyboard control
│
├── android/
│   ├── app/
│   ├── services/
│   ├── accessibility/
│   └── network/
│
├── protocol/
│   ├── message_spec.md
│   └── encryption.md
│
├── docs/
│   ├── architecture.md
│   ├── permissions.md
│   └── roadmap.md
│
└── README.md
```

## 🔧 Permissions & Requirements

### Android (Twinx.apk)
- Accessibility Service
- Screen capture permission
- Foreground service permission
- Storage access

After initial setup, no user action is required on the controlled device.

## 🧪 Use Cases
- Control PC from phone
- Control phone from PC
- Wireless file transfer
- Automation between devices
- Secure personal remote access
- Developer testing & debugging

## ⚠️ Disclaimer

Twinx must only be used on devices you own or have explicit permission to access. This project is intended for personal, educational, and research use.

## 🛣️ Roadmap

- [ ] LAN discovery engine
- [ ] Secure authentication protocol
- [ ] Screen streaming (PC → Android)
- [ ] Screen streaming (Android → PC)
- [ ] Input control engine
- [ ] File manager
- [ ] Automation rules
- [ ] Voice control
- [ ] AI command layer

## 📥 Installation

1. Download the latest releases:
   - [Twinx.exe for Windows](https://github.com/your-repo/twinx/releases) (placeholder link)
   - [Twinx.apk for Android](https://github.com/your-repo/twinx/releases) (placeholder link)

2. Install `Twinx.exe` on your Windows PC.
3. Install `Twinx.apk` on your Android device.
4. Ensure both devices are on the same local network.
5. Launch the applications and follow the on-screen setup.

## 🤝 Contributing

We welcome contributions! Please follow these steps:

1. Fork the repository.
2. Create a feature branch (`git checkout -b feature/your-feature`).
3. Commit your changes (`git commit -am 'Add your feature'`).
4. Push to the branch (`git push origin feature/your-feature`).
5. Open a Pull Request.

For major changes, please open an issue first to discuss.

## 📄 License

This project is licensed under the MIT License - see the [LICENSE](LICENSE) file for details.

## 👤 Author

**Kunal Sable**  
System Automation | Full-Stack Development | Native App Engineering

## ⭐ Why Twinx?

Most remote tools are cloud-based, paid, and privacy-invasive. Twinx is native, local, fast, and private.
