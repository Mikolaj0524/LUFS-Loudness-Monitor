<div align="center">

<img src="./preview/brand.svg" alt="LUFS Loudness Monitor" width="440">

### Loudness stats and auto level for every audio source in OBS Studio

<br>

![OBS Third-Party Plugin](https://img.shields.io/badge/OBS%20Studio-third--party%20plugin-6256A5?style=flat-square&logo=obsstudio&logoColor=white)
![C++20](https://img.shields.io/badge/C%2B%2B-20-00599C?style=flat-square&logo=cplusplus&logoColor=white)
![Qt 6](https://img.shields.io/badge/Qt-6-41CD52?style=flat-square&logo=qt&logoColor=white)
![CMake](https://img.shields.io/badge/CMake-build-064F8C?style=flat-square&logo=cmake&logoColor=white)
![License](https://img.shields.io/badge/License-GPL%20v2%2B-F59E0B?style=flat-square)

![Windows](https://img.shields.io/badge/Windows-x64-0078D6?style=flat-square&logo=windows&logoColor=white)
![Linux](https://img.shields.io/badge/Linux-x64-FCC624?style=flat-square&logo=linux&logoColor=black)
![macOS](https://img.shields.io/badge/macOS-untested-6B7280?style=flat-square&logo=apple&logoColor=white)

<br>

<img src="./preview/1.png" alt="Mixer with LUFS cards" width="800">

<br><br>

[❓About](#-about) · [🔰 Why C++](#-why-c-and-not-c) · [🚀 Usage](#-usage) · [📊 Stats](#-stats) · [💎 Screenshots](#-screenshots) · [📦 Installation](#-installation) · [🛠️ Building](#️-building) · [📏 Accuracy](#-accuracy) · [📄 License](#-license)

<br>

<hr>
<br>

## ❓ About

I created this plugin because I had trouble adjusting the volume of my sources using the default meters.

The result is a card with LUFS and other meters under each channel.

I also added an **AUTO** function that adjusts the fader automatically.

There's also an easy-to-read badge that shows how loud the source really is:

<br>

<p>

`🟨 LOW` - Below the minimum

`🟩 OK`- Inside the range

`🟥 HIGH` - Above the maximum

`🟧 SILENT` - No signal

`⬜ MUTE` - Source is muted
</p>

<br>

> **AI disclosure:** ChatGPT, Gemini and Claude were used while building this project.
>
> I used them when I was stuck on something and for debugging.
>
> Content of README.md was created using AI and then refactored by me.

<br>
<hr>
<br>

## 🔰 Why C++ and not C

Usually OBS plugins are written in C, but this one is written in C++ because it uses Qt for the UI.

The plugin injects the card directly into the mixer.

It still uses the C API for audio.

<br><br>

<hr>
<br>

## 🚀 Usage

Right-click a card to pick which stats you want to see.

<img src="./preview/2.png" alt="Context menu" width="800">

<br>


The loudness range is under **LUFS Target** in the same menu and is shared by all sources.

<br>
<img src="./preview/3.png" alt="LUFS Faders dialog" width="340">

<br><br>

| Usage | 🟨 Min | 🟩 Target | 🟥 Max |
|:---:|:---:|:---:|:---:|
| `Default` | `-18` | `-15.5` | `-13` |
| `YouTube` | `-16` | `-14` | `-12` |
| `Streaming` | `-16` | `-14` | `-12` |
| `Podcast` | `-18` | `-16` | `-14` |

<br><br>

<hr>
<br>

## 📊 Stats

| ♦️ Label | ♣️ Name | ❓ What it is |
|:---:|:---:|:---|
| `LUFS` | Loudness Units Full Scale | How loud the source sounds to a person, not just how strong the signal is. The standard unit for streaming and video. Closer to 0 is louder, e.g. -14 is louder than -20. |
| `RMS` | Root mean square | The average strength of the signal, in dB. Simpler than LUFS and ignores how the ear hears. |
| `PEAK` | Sample peak | The highest single sample, in dBFS. 0 is the maximum, anything above it distorts. |
| `TP` | True peak | Estimated peak between samples, which can be higher than `PEAK`. It shows what may clip after encoding. |
| `LRA` | Loudness range | How much the loudness changes over the last 30 seconds, in LU. Low means steady, high means jumpy. |
| `CF` | Crest factor | The gap between peak and RMS, in dB. A high value means sharp spikes, like drums or a clap. |
| `NF` | Noise floor | The background noise of the input in quiet moments. The lower the better. |
| `CORR` | Correlation | How the left and right channels relate, from -1 to +1. Near 1 is healthy, below 0 may sound thin in mono. |
| `DC` | DC offset | A constant shift of the signal away from zero. It wastes headroom and can cause clicks. |
| `CLIP` | Clipping | The number of samples that hit the maximum level and got cut off. |
| `SIL` | Silence | How long the source has been silent, or `ACT` when it is active. |
| `IN` | Input | Loudness and peak before the fader, so you can see the raw signal. |

<br>
<hr>
<br>

## 💎 Screenshots


<img src="./preview/4.png" alt="Horizontal layout" width="800">

<br><br>

<img src="./preview/5.png" alt="Horizontal layout, second view" width="800">

<br><br>

<img src="./preview/6.png" alt="Vertical layout" width="800">

<br><br>

<img src="./preview/7.png" alt="Vertical layout, second view" width="800">

<br><br>

<img src="./preview/8.png" alt="Vertical layout, third view" width="800">

<br>
<hr>
<br>

## 📦 Installation

Close OBS first, then pick one of the two ways.

### ⬇️ Option 1: download a release

1. Open the [Releases](../../releases) page and download the file for your system.
2. Copy it to the folder from the table below.
3. Start OBS.

### 🛠️ Option 2: build it yourself

Follow [Building](#️-building). The CMake build copies the file to the right folder for you.

### 📁 Where the file goes

| System | File | Folder |
|:---:|:---:|:---|
| Windows | `lufs-loudness-monitor.dll` | `C:\ProgramData\obs-studio\plugins\lufs-loudness-monitor\` |
| Linux | `lufs-loudness-monitor.so` | `~/.config/obs-studio/plugins/lufs-loudness-monitor/bin/64bit/` |

### ✅ Check that it works

The cards should show up in the Audio Mixer.<br>

<br>

<hr>
<br>

## 🛠️ Building

This is based on [obs-plugintemplate](https://github.com/obsproject/obs-plugintemplate), so the build uses CMake presets.<br>
There is no default one, you have to pick it with `--preset`.
<br>

| Preset | System | Generator |
|:---:|:---:|:---:|
| `windows-x64` | Windows | Visual Studio 2022 |
| `ubuntu-x86_64` | Linux | Ninja |
| `macos` | macOS (untested) | Xcode |

A preset only works on its own system. On any other one CMake says the preset is disabled.

### Windows

**You need:** Visual Studio 2022 (with the C++ desktop workload) and CMake 3.28 or newer.
</div>

```powershell
cmake --preset windows-x64
cmake --build --preset windows-x64
```
<div align="center">

The first configure downloads the OBS and Qt dependencies, so it takes a while.<br>
The DLL ends up in `build_x64\RelWithDebInfo\`.

### Linux (Ubuntu 24.04)

**Install the dependencies:**
</div>

```bash
sudo add-apt-repository ppa:obsproject/obs-studio
sudo apt install build-essential cmake ninja-build pkg-config obs-studio \
qt6-base-dev qt6-base-private-dev libsimde-dev
```
<div align="center">

**Then build:**
</div>

```bash
cmake --preset ubuntu-x86_64
cmake --build --preset ubuntu-x86_64
```
<div align="center">

The `.so` ends up in `build_x86_64/`.

### macOS

Not tested.

<br>

<hr>
<br>

## 📏 Accuracy

Treat the numbers as a guide, not as exact values. Not everything is 100% accurate: there is no K-weighting or gating, true peak is only estimated,<br>
and some other readings (LRA, noise floor, correlation) are approximations, so this is not a certified BS.1770 / EBU R128 meter.

<br>

<hr>
<br>

## 📄 License

Licensed under the GNU General Public License v2.0 or later.<br>
See the [LICENSE](LICENSE) file for the full text.

</div>