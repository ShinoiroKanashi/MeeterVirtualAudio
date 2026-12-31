# MeeterVirtualAudio

Lightweight, open-source Windows kernel-mode virtual audio driver for Windows 10 (build 19041+) and Windows 11, derived from Microsoft Windows Driver Samples (`SysVAD`) and `VirtualDrivers/Virtual-Audio-Driver`.

## Audio Endpoints (4 Total)

**Playback (`Render`, 2 endpoints):**
- **`Meeter Input`** — virtual playback sink captured by user-mode audio mixers via WASAPI Loopback.
- **`Meeter AUX Input`** — secondary virtual playback sink captured via WASAPI Loopback.

**Recording (`Capture`, 2 endpoints):**
- **`Meeter B1`** — virtual microphone fed by kernel loopback ring buffer #0.
- **`Meeter B2`** — virtual microphone fed by kernel loopback ring buffer #1.

No extra speaker endpoints are created for `B1`/`B2`. Host applications stream PCM audio directly into the driver's loopback ring buffers via the custom KS property set `KSPROPSETID_MeeterLoopback` (`IOCTL_KS_PROPERTY`).

### Technical Details
- **Supported Formats:** Stereo PCM, 16 / 24 / 32-bit, 44.1 kHz and 48 kHz.
- **Loopback Buffer:** Pure-integer (`INT32`) circular ring buffer (`Source/Utilities/LoopbackBuffer.cpp`) safe for `DISPATCH_LEVEL`, with zero floating-point operations, automatic drift trimming, and fixed-point linear sample-rate conversion (`44.1 kHz <-> 48 kHz`).
- **Hardware ID:** `ROOT\MeeterVirtualAudio`
- **Supported Architectures:** x64

## Building

### GitHub Actions (Recommended)
1. Push or fork this repository on GitHub.
2. Open **Actions** → **Build MeeterVirtualAudio Driver** → **Run workflow**.
3. Download the `MeeterVirtualAudio-Release-x64` artifact (`MeeterVirtualAudio.sys`, `MeeterVirtualAudio.inf`, `MeeterVirtualAudio.cat`).

### Local Build
Requires Visual Studio 2022 and the Windows Driver Kit (WDK) 10/11:
```bat
build.bat
```
Or open `MeeterVirtualAudio.sln` in Visual Studio 2022 and build `Release | x64`.

## Installation & Removal

Install (from an elevated prompt, using a signed driver package):
```powershell
pnputil /add-driver .\MeeterVirtualAudio.inf /install
```
Or install manually via **Device Manager → Action → Add legacy hardware → Have Disk... → `MeeterVirtualAudio.inf`**.

Uninstall:
```powershell
pnputil /enum-drivers
pnputil /delete-driver oemXX.inf /uninstall /force
```

## Downloads & Code Signing Policy

Free code signing provided by [SignPath.io](https://signpath.io/), certificate by [SignPath Foundation](https://signpath.org/).

- **Maintainers & Approvers:** [ShinoiroKanashi](https://github.com/ShinoiroKanashi)
- **Build System:** Reproducible automated builds from this public repository via GitHub Actions (`.github/workflows/build-driver.yml`).
- **Source Code:** All binaries submitted for signing are built directly from unmodified source code committed to `main` in this repository.

## Privacy Policy

`MeeterVirtualAudio` is a strictly local kernel-mode virtual audio driver. It does not perform any network communication, collect telemetry, track usage, or transmit personal or audio data outside the user's computer.

## License

- Original code and modifications (`LoopbackBuffer.*`, `MeeterVirtualAudio` configuration, CI workflow): **MIT License** — see [LICENSE](LICENSE).
- Code derived from Microsoft Windows Driver Samples (`SysVAD`): **Microsoft Public License (MS-PL)** — see [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
