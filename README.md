<h1 align="center"><img src="docs/sunshine.svg" alt="SunshineGarage" width="100%"></h1>

<p align="center">
  <a href="CHANGELOG.md"><img src="docs/buttons/version.svg" alt="v1.1.0-rc.3 changelog"></a>
  <a href="#getting-started"><img src="docs/buttons/platform.svg" alt="PS5 requirements"></a>
  <a href="LICENSE"><img src="docs/buttons/license.svg" alt="GPL v3"></a>
</p>

**SunshineGarage puts your garage on the in-game phone.** Browse your vehicles, compare their specs and request a pickup. I built it to make choosing a car feel like part of the game.

<p align="center">
  <a href="https://github.com/Xyon-FS/SunshineGarage/releases/latest"><img src="docs/buttons/download.svg" alt="Download latest stable release"></a>
  <a href="https://xyon-fs.github.io/SunshineGarage/SunshineGarage.mp4"><img src="docs/buttons/watch.svg" alt="Watch demo"></a>
  <a href="https://xyon-fs.github.io/SunshineGarage/"><img src="docs/buttons/try.svg" alt="Try interactive demo"></a>
  <a href="https://github.com/Xyon-FS/SunshineGarage/issues/new?template=bug_report.yml"><img src="docs/buttons/bug.svg" alt="Report a bug"></a>
  <a href="https://github.com/Xyon-FS/SunshineGarage/issues/new?template=feature_request.yml"><img src="docs/buttons/feature.svg" alt="Suggest a feature"></a>
  <a href="https://buymeacoffee.com/whatidotoday"><img src="https://cdn.buymeacoffee.com/buttons/v2/default-red.png" alt="Buy me a coffee" width="137" height="38"></a>
</p>

<p align="center">
  <a href="#getting-started">Getting started</a> &nbsp;&middot;&nbsp;
  <a href="#compatibility">Compatibility</a> &nbsp;&middot;&nbsp;
  <a href="#controls">Controls</a> &nbsp;&middot;&nbsp;
  <a href="#interactive-demo">Interactive demo</a> &nbsp;&middot;&nbsp;
  <a href="#faq">FAQ</a> &nbsp;&middot;&nbsp;
  <a href="BUILD.md">Build from source</a>
</p>

## In-game preview

<p align="center">
  <a href="https://xyon-fs.github.io/SunshineGarage/SunshineGarage.mp4"><img src="docs/sunshine.gif" width="360" alt="Changing vehicles, opening Specs and checking My Stats on the in-game phone"></a><br>
  <a href="https://xyon-fs.github.io/SunshineGarage/SunshineGarage.mp4"><strong>&#9654; Watch the full trailer with sound</strong></a> &middot; 22 seconds &middot; MP4<br>
  <sub><a href="docs/SunshineGarage.mp4">View the video file on GitHub</a></sub>
</p>

<details>
<summary>View four full-size screenshots</summary>

| Garage | Specs | My Stats | Personal photo |
| :---: | :---: | :---: | :---: |
| [![Garage showing the Zombie Bobber](docs/screenshots/garage.jpg)](docs/screenshots/garage.jpg) | [![Dominator performance bars](docs/screenshots/specs.jpg)](docs/screenshots/specs.jpg) | [![Dominator Buggy driving records](docs/screenshots/stats.jpg)](docs/screenshots/stats.jpg) | [![Dominator with a custom photo](docs/screenshots/photo.jpg)](docs/screenshots/photo.jpg) |

Select a screenshot to see it at full size. The footage and screenshots show an earlier build.

</details>

## Interactive demo

[Try SunshineGarage in your browser](https://xyon-fs.github.io/SunshineGarage/). Browse three cars, preview a pickup, try a photo and restore the catalog image. Open **Vehicle details** to compare specifications and see sample driving records where available. Photos stay in your browser tab. The demo never connects to your console. You can also open `docs/index.html` from your local clone.

Use the arrows to switch cars and select **Specs** or **My Stats**. On a keyboard, use **Left / Right** to change cars and **Up / Down** to choose an action, **Enter** to select, **Esc** to go back, **T** to refresh and **Q / E** to switch detail tabs.

## Getting started

Check [compatibility](#compatibility) and back up your save before trying the mod.

The **Download** button opens the [latest stable release](https://github.com/Xyon-FS/SunshineGarage/releases/latest). For **v1.1.0-rc.3**, look for the matching pre-release on the [Releases page](https://github.com/Xyon-FS/SunshineGarage/releases).

**What's new in RC3** &mdash; If two vehicles share a garage position, SunshineGarage can now show your vehicle list after a complete scan. You can browse as usual and [choose the vehicle manually in Scooter Bros](#when-scooter-bros-asks-you-to-choose-a-vehicle).

1. Download **SunshineGarage.elf** and **SHA256SUMS.txt** from the same release. Compare the ELF's SHA-256 checksum with the one in the text file.
2. With GTA VI closed, load **SunshineGarage.elf** on your PS5. Keep the ELF loader running on local port `9021`. SunshineGarage includes its own phone runtime.
3. Start GTA VI. Once SunshineGarage is ready, open the in-game phone and select the **Sunshine Garage** sunset icon.

<details>
<summary>How to check the download on Windows or Linux</summary>

Save both files in the same folder and open a terminal there. On Windows, run `Get-FileHash .\SunshineGarage.elf -Algorithm SHA256` in PowerShell and compare the hash with the one in `SHA256SUMS.txt`. On Linux, run `sha256sum -c SHA256SUMS.txt`. If the hashes differ, download both files again from the same release before loading the ELF.

</details>

> **Photo requirements**
>
> Check the in-game gallery before you select **Take or replace photo**. Your album needs **at least one photo and two free slots** (1–30 photos out of 32). If it's empty, take a regular photo with the in-game camera first.

## Compatibility

### GTA VI on PS5 (PPSA38500)

| GTA VI version | Compatibility |
| --- | --- |
| `01.002.001` | Supported |
| `01.002.002` | Unsupported |
| `01.003.001` | Experimental, unverified on hardware |

RC3 recognizes only `PPSA38500`. RC3 does not support `PPSA01547` or PS5 firmware `14.23`. On `01.003.001`, SunshineGarage stops at startup if its compatibility checks fail. See [issue #3](https://github.com/Xyon-FS/SunshineGarage/issues/3) for updates.

### Using other payloads

These results come from earlier Sunshine Garage builds on GTA VI `01.002.001`.

| Other payload | Compatibility | Order of execution |
| --- | --- | --- |
| Leonida Enhanced Edition | Compatible | Leonida EE &rarr; Sunshine Garage &rarr; GTA VI |
| Miami YTRadio v2.1 | Compatible (streaming unverified) | Sunshine Garage &rarr; Miami YTRadio &rarr; GTA VI |
| Standalone FruitBasket | Incompatible | &mdash; |

**Run one phone runtime at a time.** SunshineGarage includes its own customized FruitBasket runtime. Stop standalone FruitBasket (`phoned`) and any previous SunshineGarage instance before loading the ELF. Both runtimes use local UDP port `9120` and share control files under `/data/fruitbasket/phoned`. Starting one while the other is running can prevent startup or interrupt the existing session.

Keep the **ELF loader** running on port `9021`. If you see **Port busy or service already running**, check for a second phone runtime or another service using UDP `9120`. Keep your photo folders intact.

Other mods that change the in-game phone, Scooter Bros, camera or gallery may interfere with SunshineGarage. If you see missing icons, incorrect photos or unexpected navigation, try a fresh GTA session with those mods disabled.

## What you can do

- **Retrieve vehicle** opens the game's own quote for active, impounded and garaged vehicles. Review the fee before you confirm. If Sunshine cannot verify the selection, choose the vehicle in Scooter Bros. The game may decline retrieval if the vehicle is too close. Scooter Bros is unavailable while you have a wanted level.
- **Take or replace photo** opens the in-game camera. Take one shot and wait for the camera to close. The photo belongs to that individual vehicle. **Restore photo** brings back its catalog image.
- **Vehicle details** opens **Specs**. Compare speed, acceleration, road handling, off-road handling and strength. Press **L1** or **R1** to see **My Stats**, including your top speed, distance and driving time where available. GTA VI records these by model, so two cars of the same model share a driving history.

### When Scooter Bros asks you to choose a vehicle

**Shared garage position.** If the game lists multiple vehicles at one position, RC3 shows the vehicles in local order. While the order is uncertain, **Retrieve vehicle** asks you to select the vehicle in Scooter Bros, even for cars with different names. If you [report this issue](CONTRIBUTING.md#diagnostic-files), include the `[SG-POS-01]` line from `garagename.log` if available.

**Same name.** SunshineGarage can usually tell two cars apart when they appear in different sections. If the selection is uncertain, it shows **Choose in Scooter Bros**. Switching characters can reverse the order of the active cars. If you cannot tell them apart, back out before confirming payment.

## Controls

| Button | Garage | Vehicle details |
| --- | --- | --- |
| Left / Right | Change vehicle | Change vehicle |
| L1 / R1 | Change vehicle | Switch between Specs and My Stats |
| Up / Down | Highlight an action | |
| Cross | Select or confirm | |
| Circle | Cancel or go back | Return to the garage |
| Triangle | Refresh the vehicle list | |

## FAQ

<details>
<summary>Do I need to install FruitBasket separately?</summary>

No. SunshineGarage includes a customized FruitBasket runtime that accepts only the Sunshine Garage app. To use other FruitBasket apps, stop SunshineGarage before starting standalone FruitBasket. See [Using other payloads](#using-other-payloads).

</details>

<details>
<summary>What if Sunshine asks me to restart GTA?</summary>

Note the exact message, close GTA VI completely and start it again. If the problem returns, [report a bug](https://github.com/Xyon-FS/SunshineGarage/issues/new?template=bug_report.yml). Include your SunshineGarage version, game build and the order in which you started the payloads. See [which diagnostic files to use](CONTRIBUTING.md#diagnostic-files).

</details>

<details>
<summary>Why can't I take a photo?</summary>

Check the in-game gallery. You need at least one existing photo and two free slots. If the album is empty, take a regular photo first. The camera counter can lag behind the gallery.

</details>

<details>
<summary>Where are my personal photos stored?</summary>

SunshineGarage keeps a separate copy on the console in <code>/data/fruitbasket/apps/garagefoto/photos/</code>. Back up this folder before changing versions. The app shows a centered crop in the vehicle panel.

</details>

<details>
<summary>Can I restore the original vehicle photo?</summary>

Yes. Highlight the vehicle, choose **Restore photo** and confirm with **Cross**. Press **Circle** to cancel.

</details>

<details>
<summary>What do the colored dots mean?</summary>

Green means **Active** and red means **Impounded**. Stored vehicles have no badge.

</details>

<details>
<summary>Why do two vehicles have the same driving records?</summary>

GTA VI tracks driving records by model. The first lookup can take a moment after the game starts. SunshineGarage remembers the results until you leave the app.

</details>

<details>
<summary>How do I update SunshineGarage?</summary>

Back up your save and personal photos. Read the [notes for your chosen release](https://github.com/Xyon-FS/SunshineGarage/releases), stop the previous instance and follow [Getting started](#getting-started) with the new ELF. Check its checksum against the file from the same release.

</details>

## Build from source

See the [build guide](BUILD.md) for developer requirements and instructions. Players can use the ELF from the release directly.

## Contributing

Use `main` for stable releases. Development and release candidate testing happen on [`dev`](https://github.com/Xyon-FS/SunshineGarage/tree/dev). Please target **`dev`** when opening a pull request.

Read the [contribution guide](CONTRIBUTING.md) to report bugs, suggest features or submit a pull request. Please remove personal information before sharing screenshots or log excerpts.

## Support my work

SunshineGarage is free and open source. If you enjoy my work, you can buy me a coffee to fuel my next late-night coding session. Thanks for your support!

<a href="https://buymeacoffee.com/whatidotoday"><img src="https://cdn.buymeacoffee.com/buttons/v2/default-red.png" alt="Buy me a coffee" width="217" height="60"></a>

## Project information

[Changelog](CHANGELOG.md) · [Credits](CREDITS.md) · [Third-party notices](THIRD_PARTY_NOTICES.md) · [GPL v3](LICENSE)

The project code is licensed under GNU GPL version 3, subject to the notices in individual files. Game imagery and third-party marks remain with their respective owners. SunshineGarage is unaffiliated with Rockstar Games, Take-Two Interactive or Sony Interactive Entertainment.
