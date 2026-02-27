<div align="center">

# 🤖 Xunfei TTS — iFlytek Voice Synthesis

**Interactive C++ wrapper for iFlytek (讯飞) TTS WebAPI**

[![License: MIT](https://img.shields.io/badge/License-MIT-00FF9C.svg?style=flat-square)](LICENSE)
[![C++](https://img.shields.io/badge/C++-17-00599C?style=flat-square&logo=c%2B%2B&logoColor=white)](https://isocpp.org/)
[![Python](https://img.shields.io/badge/Python-3.8+-3776AB?style=flat-square&logo=python&logoColor=white)](https://www.python.org/)
[![WebSocket](https://img.shields.io/badge/WebSocket-Open-blue?style=flat-square)](https://developer.mozilla.org/en-US/docs/Web/API/WebSocket)

<br>

A cross-platform interactive command-line TTS (Text-to-Speech) client powered by iFlytek's streaming voice synthesis API. Features real-time synthesis, multiple voices, and auto-playback.

[Features](#-features) · [Tech Stack](#-tech-stack) · [Quick Start](#-quick-start) · [Configuration](#-configuration) · [Usage](#-usage) · [License](#-license)

</div>

---

## ✨ Features

<table>
<tr>
<td width="50%">

### 🔊 Voice Synthesis
- **WebSocket streaming** — Real-time audio synthesis
- **Multiple formats** — PCM, MP3, OPUS, SPEEX
- **Multiple sample rates** — 8kHz, 16kHz
- **Auto-playback** — Plays audio immediately after synthesis

</td>
<td width="50%">

### 🎛 Customization
- **Multiple voices** — Chinese, English, Cantonese, dialects
- **Adjustable parameters** — Speed, volume, pitch
- **Interactive CLI** — Change settings on-the-fly
- **Configurable via YAML** — No hardcoded credentials

</td>
</tr>
<tr>
<td width="50%">

### 🔐 Authentication
- **HMAC-SHA256** signature-based auth
- **Secure WebSocket** (wss://) connection
- **Token-based** API access

</td>
<td width="50%">

### 🖥 Cross-Platform
- **Linux** — Full support with aplay/paplay
- **macOS** — Via afplay
- **Windows** — Via wmic/PowerShell

</td>
</tr>
</table>

## 🛠 Tech Stack

| Layer | Technology |
|-------|-----------|
| **Frontend/CLI** | C++17, Interactive command-line |
| **TTS Backend** | Python 3, websocket-client |
| **API** | iFlytek TTS WebAPI v2 |
| **Build System** | CMake |
| **Config** | YAML (yaml-cpp) |

## 🚀 Quick Start

### Prerequisites

```bash
# Ubuntu/Debian
sudo apt-get install -y build-essential cmake libssl-dev libyaml-cpp-dev python3 python3-pip

# Install Python dependencies
pip3 install websocket-client
```

### Build

```bash
# Clone and enter project
cd Xunfei_Web_TTS

# Create build directory
mkdir -p build && cd build

# Configure and build
cmake ..
make
```

### Run

```bash
# Edit config.yaml with your iFlytek credentials
# Get credentials from: https://console.xfyun.cn/

# Run the interactive program
./xunfei_tts_demo config.yaml
```

## ⚙️ Configuration

Edit `config.yaml`:

```yaml
# Authentication - get from https://console.xfyun.cn/
app_id: "your_app_id"
api_key: "your_api_key"
api_secret: "your_api_secret"

# TTS settings
tts:
  voice_name: "x4_xiaoyan"    # Voice: x4_xiaoyan, x4_yezi, aisjiuxu, etc.
  speed: 50                    # [0-100]
  volume: 50                   # [0-100]
  pitch: 50                    # [0-100]
  text_encoding: "UTF8"

# Audio settings
audio:
  format: "raw"                # raw, lame, opus, speex
  sample_rate: 16000           # 8000 or 16000

# Playback settings
playback:
  auto_play: true
  play_command: "aplay -q -f S16_LE -r 16000 -t raw -"
```

## 📖 Usage

### Interactive Commands

```
输入文本              # Synthesize and play
:voice <name>       # Change voice (e.g., :voice x4_yezi)
:speed <0-100>       # Set speech speed
:volume <0-100>     # Set volume
:pitch <0-100>      # Set pitch
:format <format>    # Set audio format (raw/mp3/opus)
:config             # Show current config
:help               # Show help
:quit / :q          # Exit
```

### Example Session

```
╔═══════════════════════════════════════════════════╗
║     讯飞语音合成 (WebAPI) - 交互式TTS程序          ║
╚═══════════════════════════════════════════════════╝

请输入要合成的文本> 你好世界
正在合成: "你好世界"
合成完成!
正在播放...
播放完成

请输入要合成的文本> :voice x4_yezi
发音人已设置为: x4_yezi

请输入要合成的文本> 我想听这个声音
正在合成: "我想听这个声音"
合成完成!
正在播放...
播放完成

请输入要合成的文本> :quit
再见!
```

## 📁 Project Structure

```
Xunfei_Web_TTS/
├── CMakeLists.txt           # 📦 CMake build configuration
├── config.yaml              # ⚙️  Configuration file (credentials, settings)
├── README.md               # 📖 This file
├── LICENSE                 # 📜 MIT License
├── tts_helper.py           # 🐍 Python TTS WebSocket helper
├── include/
│   └── xunfei_tts.h       # 📋 C++ header file
├── src/
│   ├── main.cpp            # 🚀 Interactive CLI program
│   └── xunfei_tts.cpp     # 🔧 Implementation
└── build/                  # 🏗 Build output (generated)
```

## 🔑 Available Voices

| Voice ID | Description |
|----------|-------------|
| `x4_xiaoyan` | 讯飞小燕 (Default female) |
| `x4_yezi` | 讯飞小柚 (Female) |
| `aisjiuxu` | 讯飞许久 (Male) |
| `aisjinger` | 讯飞小婧 (Female) |
| `aisbabyxu` | 讯飞许小宝 (Child) |

More voices available at [iFlytek Console](https://www.xfyun.cn/services/online_tts).

## 🔧 Troubleshooting

| Error | Solution |
|-------|----------|
| `Your IP address is not allowed` | Disable IP whitelist in console or add your IP |
| `HMAC signature does not match` | Check API key/secret are correct |
| `11200 auth no license` | Voice not enabled in console |
| `Audio sounds garbled` | Ensure `tte: UTF8` matches text encoding |

## 🤝 Contributing

1. Fork the repository
2. Create a feature branch (`git checkout -b feature/amazing-feature`)
3. Commit your changes (`git commit -m 'Add amazing feature'`)
4. Push to the branch (`git push origin feature/amazing-feature`)
5. Open a Pull Request

## 📄 License

MIT License — see [LICENSE](LICENSE) for details.

```
MIT License

Copyright (c) 2026 ROYIN

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```

---

<div align="center">

**Built with 🔊 by [ROYIN](https://github.com/JayRoyin)**

<sub>If you found this useful, consider giving it a ⭐</sub>

</div>
