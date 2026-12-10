# ArpeSynthVST Pro

**A free wavetable synthesizer with a built-in arpeggiator and 5,000 presets, as a VST3 instrument and a Standalone application for Windows.**

[![Download](https://img.shields.io/badge/Download-1.0.0-ffb347)](https://github.com/MetaGLSL3/ArpeSynthVSTPro/releases/latest)
![Format](https://img.shields.io/badge/Format-VST3%20%7C%20Standalone-5bc8ff)
![Price](https://img.shields.io/badge/Price-Free-b8f26b)

![ArpeSynthVST Pro](docs/images/main_window.png)

## Features

**Sound**
- Two wavetable oscillators with 32 tables, FM, sync, phase distortion and bend warps
- Unison up to 16 voices per oscillator, sub oscillator and noise source
- Two multimode filters, serial or parallel
- 3 envelopes, 4 LFOs, a 16-slot modulation matrix and 4 macros
- Distortion, chorus, delay and reverb
- 32-voice polyphony, mono and legato modes with glide

**Arpeggiator**
- Six modes, a 16-step pattern with velocity and ties, swing and latch

**Library**
- 5,000 factory presets in 9 categories
- Instant search, tags, favorites, ratings, preview and smart random

## Screenshots

![Browser](docs/images/browser.png)
The browser finds a sound by category, tag, rating or name.

![Modulation](docs/images/modulation.png)
Four LFOs, sixteen modulation slots and four macros.

![Effects](docs/images/effects.png)
Four effects with their own panels.

![Arpeggiator](docs/images/arpeggiator.png)
A sixteen-step arpeggiator.

![Wavetable view](docs/images/wavetable_view.png)
Both wavetables with their live position and the output scope.

## Download and install

1. Download `ArpeSynthVSTPro-1.0.0-Setup.exe` from the [latest release](https://github.com/MetaGLSL3/ArpeSynthVSTPro/releases/latest).
2. Run it, accept the license and click **Install**. **Options** lets you choose the components and the folder.
3. Open your DAW, or start **ArpeSynthVST Pro** from the Start menu.

| Component | Location |
|---|---|
| Standalone | `C:\Program Files\MetaGLSL\ArpeSynthVST Pro\` |
| VST3 | `C:\Program Files\Common Files\VST3\ArpeSynthVST Pro.vst3` |
| Your presets and favorites | `Documents\ArpeSynthVST Pro\` |

**Windows SmartScreen.** The installer is not signed. If Windows shows a warning, click **More info**, then **Run anyway**.

**Check the download.** Compare the SHA-256 published with the release:

```powershell
Get-FileHash .\ArpeSynthVSTPro-1.0.0-Setup.exe -Algorithm SHA256
```

## System requirements

| Item | Requirement |
|---|---|
| System | Windows 10 version 1607 or later, 64-bit |
| Plug-in host | Any 64-bit host that supports VST3 |
| Graphics | OpenGL 3.2 for the View page only |
| Audio (Standalone) | Windows Audio or DirectSound |

## Quick start

**In a DAW:** add ArpeSynthVST Pro on an instrument track, open the **Browser** page, pick a preset and play.

**Standalone:** click **Options**, **Audio/MIDI Settings**, select your output and MIDI keyboard, then play. Without a MIDI keyboard, use the computer keyboard or the on-screen keys.

## Documentation

- [User manual](docs/UserManual.md)
- [DAW setup](docs/DawSetup.md)
- [Changelog](CHANGELOG.md)

## Free of charge

ArpeSynthVST Pro is free. There is no activation, trial or license key. Music you create with it is yours.

## License

ArpeSynthVST Pro is distributed under the ArpeSynthVST Pro Free Source-Available License: free use and free sharing, with attribution; it may not be sold. See [LICENSE](LICENSE) and [NOTICE](NOTICE).

VST is a registered trademark of Steinberg Media Technologies GmbH.

## Building from source

Requirements: Visual Studio 2026 with C++, CMake 3.22 or later, Python 3 with Pillow, Git, and WiX Toolset 7 for the installer. JUCE and Catch2 are downloaded by CMake.

```powershell
cmake --preset release
cmake --build --preset release
ctest --preset release
```

Quality checks:

```powershell
python Scripts/check_comments.py
build\release\Release\ASMTests.exe "[.benchmark]"
build\release\Release\ASMTests.exe "[.soak]"
cmake --preset asan
cmake --build --preset asan --target ASMTests
ctest --preset asan
python Scripts/validate_plugin.py --vst3-sdk <path to vst3sdk>
```

Installer:

```powershell
python Scripts/generate_installer_assets.py
wix build -wx -arch x64 Installer/Package.wxs -o build/installer/Package.msi
wix build -wx -arch x64 -ext WixToolset.BootstrapperApplications.wixext Installer/Bundle.wxs -o dist/ArpeSynthVSTPro-1.0.0-Setup.exe
wix msi validate build/installer/Package.msi
```

Building or distributing the software requires complying with the [JUCE license](https://juce.com/legal/juce-9-licence/) that applies to you.

Copyright (c) 2026 Patrick JAILLET - MetaGLSL
