# MeeterVirtualAudio

Открытый виртуальный аудиодрайвер для Windows 10 (`19041+`, включая `19045`) и Windows 11 (`22000+`), созданный на базе MIT/MS-PL исходников Microsoft **SysVAD** (`VirtualDrivers/Virtual-Audio-Driver`) с **настоящим целочисленным кольцевым буфером loopback в ядре** для шин `B1` и `B2`.

## Создаваемые аудиоустройства (РОВНО 4 штуки!)

**Воспроизведение (`Render`, ТОЛЬКО 2 устройства):**
1. **`Meeter Input`** — виртуальный вход для приложений (Meeter забирает его через WASAPI Loopback; **микрофона в системе не создаётся**).
2. **`Meeter AUX Input`** — второй виртуальный вход (например, для музыки/саундпада/отдельного канала задержки; **микрофона не создаётся**).

**Запись (`Capture`, ТОЛЬКО 2 устройства):**
3. **`Meeter B1`** — читает звук из кольцевого буфера ядра #0 (выбирайте в Discord / VRChat / OBS).
4. **`Meeter B2`** — читает звук из кольцевого буфера ядра #1 (выбирайте в Discord / VRChat / OBS).

Никаких лишних «динамиков для микрофона» (`Meeter B1 Output` / `Meeter B2 Output`) в Windows **вообще не создаётся** — `Meeter.exe` передаёт смешанный PCM напрямую в драйвер через собственный KS-интерфейс **`KSPROPSETID_MeeterLoopback`** (`IOCTL_KS_PROPERTY`).

Поддерживаемые форматы: **Stereo PCM 16 / 24 / 32-bit**, **44.1 kHz и 48 kHz**.  
Внутренний кольцевой буфер (`Source/Utilities/LoopbackBuffer.cpp`) работает полностью на **целых числах (`INT32`)** без floating-point операций на `DISPATCH_LEVEL`, с автоматической подрезкой накопленной задержки (~30–50 мс) и integer linear resampling при несовпадении частот (`44.1 <-> 48 kHz`).

---

## Сборка драйвера (`.sys` / `.inf` / `.cat`)

На текущем ПК не установлен **WDK** (Windows Driver Kit), поэтому есть два штатных варианта:

### Вариант A (рекомендуется): автоматическая сборка в GitHub Actions
1. Создайте публичный репозиторий на GitHub и загрузите туда содержимое папки `MeeterVirtualAudio/`.
2. Откройте вкладку **Actions** → **Build MeeterVirtualAudio Driver** → **Run workflow**.
3. Скачайте готовый артефакт `MeeterVirtualAudio-Release-x64` (`MeeterVirtualAudio.sys`, `MeeterVirtualAudio.inf`, `MeeterVirtualAudio.cat`).

### Вариант B: локальная сборка
1. Установите **Windows 11 WDK** и компонент интеграции с Visual Studio 2022 (`Windows Driver Kit`).
2. Запустите `build.bat` (или откройте `MeeterVirtualAudio.sln` в VS 2022 и соберите `Release | x64`).

---

## Подпись драйвера (важно для VRChat / Easy Anti-Cheat!)

- **Для работы с VRChat (Easy Anti-Cheat) без Test Signing:**  
  Опубликуйте этот открытый MIT/MS-PL репозиторий на GitHub и подайте заявку в бесплатную программу подписи для open-source проектов **[SignPath Foundation](https://signpath.org/)**.  
  После одобрения раскомментируйте шаг `SignPath` в `.github/workflows/build-driver.yml` и добавьте `SIGNPATH_API_TOKEN`, `SIGNPATH_ORG_ID`, `SIGNPATH_PROJECT_SLUG` в Secrets/Variables репозитория.
- **Только для локальной разработки и тестирования (НЕ совместимо с EAC/VRChat):**  
  Можно включить штатный режим разработчика Windows (`bcdedit /set testsigning on`, перезагрузить ПК), подписать `.cat` и `.sys` тестовым сертификатом через `makecert`/`New-SelfSignedCertificate` + `signtool` и установить драйвер через Диспетчер устройств → «Установить старое оборудование» → `MeeterVirtualAudio.inf`.  
  *Важно:* обходить проверку подписи драйверов (DSE) нельзя и этот проект этого не делает.

---

## Установка и удаление (после получения подписанного пакета)

Установка (от имени администратора):
```powershell
pnputil /add-driver .\MeeterVirtualAudio.inf /install
# Для корневого виртуального устройства (ROOT\MeeterVirtualAudio) может понадобиться
# devcon.exe install .\MeeterVirtualAudio.inf ROOT\MeeterVirtualAudio
# либо Диспетчер устройств -> Действие -> Установить старое оборудование -> Диск... -> MeeterVirtualAudio.inf
```

Удаление:
```powershell
pnputil /enum-drivers   # найдите oemXX.inf для MeeterVirtualAudio
pnputil /delete-driver oemXX.inf /uninstall /force
```

## Лицензия
- Свой код и изменения (`LoopbackBuffer.*`, конфигурация `MeeterVirtualAudio`, workflow): **MIT License** (`LICENSE`).
- Код на базе Microsoft Windows Driver Samples (`SysVAD`): **Microsoft Public License (MS-PL)** (`THIRD_PARTY_NOTICES.md`).

---

## Code Signing Policy (SignPath Foundation)

Free code signing provided by [SignPath.io](https://signpath.io/), certificate by [SignPath Foundation](https://signpath.org/).

- **Maintainers & Approvers:** ShinoiroKanashi (`https://github.com/ShinoiroKanashi`)
- **Build System:** Reproducible automated builds from this public repository via GitHub Actions (`.github/workflows/build-driver.yml`).
- **Source Code:** All binaries submitted for signing are built directly from unmodified source code committed to `main` in this repository.

## Privacy Policy

`MeeterVirtualAudio` is a purely local kernel-mode virtual audio driver. It does **not** perform any network communication, collect telemetry, track usage, or transmit personal or audio data outside the user's computer.
