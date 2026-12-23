<div align="center">

<img src="media/hit-speed-cover.jpeg" alt="HIT SPEED and HIT X over a sunset racing scene" width="860">

<a href="https://oscillune.github.io/"><img src="media/oscillune-home.svg" alt="OSCILLUNE · Studio home" width="172" height="32"></a>

# HIT SPEED

**A native PlayStation homebrew arcade racer. Four drivers. Five courses. Nine on the grid.**

`LOW-POLY RACING` · `TIMED CHASES` · `ARCADE ITEMS` · `ORIGINAL SOUNDTRACK`

**HIT SPEED 5.19 · PlayStation disc image for use with EMUPLER**

[User manual](docs/USER-MANUAL.md) · [Downloads](DOWNLOADS.md) · [Download CHD](https://github.com/OSCILLUNE/hit-speed/releases/download/v5.19/HIT.SPEED.chd) · [Build guide](docs/BUILD.md) · [Changelog](CHANGELOG.md)

[Install](#installation) · [Screenshots](#screenshots) · [Controls](#controls) · [Download](#download) · [ROM license](ROM-LICENSE.md) · [Credits and licensing](LICENSING.md)

**Support OSCILLUNE:** [Ko-fi](https://ko-fi.com/oscillune) · [GitHub Sponsors](https://github.com/sponsors/OSCILLUNE) · [YouTube](https://www.youtube.com/@OSCILLUNE)

</div>

---

## What it is

Pick a driver, fight through a pack of eight rivals and use arcade items to make room. The first four courses are timed chases; **Divine Intervention** is a point-to-point race with a finish line. Look for nine letter pickups spelling **OSCILLUNE** for the bonus trophy sequence.

| Driver | Vehicle | Specialty |
| --- | --- | --- |
| ArpeggiGator | Bombardino GT | Rotator engine |
| SampleTERM | ROOT CLI | Heavy payload |
| EMUPLER | HEADCOMPAT | EMU launch |
| Magaretto | Sucker-2 | Dust-free turbo |

## Courses

1. **Muddy Horizon** — a golden-hour timed chase with “Last Boss.”
2. **Rain in the Neon City** — a faster night run with “Over the Redline.”
3. **White Line** — icy stretches, snow and intermittent whiteouts, scored by “Twilight Glide.”
4. **Barefoot Inferno** — tropical palms, shoreline and a volcano, with loose sand spilling from the right onto the road.
5. **Divine Intervention** — a finish-line race through Moon Heaven and Vaporwave Heaven. “Azure Pursuit” loops on longer runs.

## Screenshots

All images below are 320×240 gameplay captures from the 5.19 CHD running on ARM PCSX-ReARMed.

<p align="center">
  <img src="media/gameplay/showroom-bombardino.png" width="320" alt="Vehicle select: ArpeggiGator's Bombardino GT">
  <img src="media/gameplay/showroom-root-cli.png" width="320" alt="Vehicle select: SampleTERM's ROOT CLI">
  <img src="media/gameplay/showroom-headcompat.png" width="320" alt="Vehicle select: EMUPLER's HEADCOMPAT">
  <img src="media/gameplay/showroom-sucker-2.png" width="320" alt="Vehicle select: Magaretto's SUCKER-2">
</p>

<p align="center">
  <img src="media/gameplay/muddy-horizon.png" width="320" alt="Racing on Muddy Horizon">
  <img src="media/gameplay/rain-in-the-neon-city.png" width="320" alt="City race in the rain">
  <img src="media/gameplay/white-line.png" width="320" alt="White Line snowy road">
  <img src="media/gameplay/barefoot-inferno.png" width="320" alt="Barefoot Inferno beach sand drifts">
  <img src="media/gameplay/divine-intervention.png" width="320" alt="Vaporwave Heaven in Divine Intervention">
</p>

The title and selection menus play “Sunset Slot.” The disc carries all six pieces as 44.1 kHz, 16-bit stereo CD audio. The cover and five race tracks were generated with Gemini. “Sunset Slot” is separately credited to the Petarda V1 synthesizer project. See [provenance and limitations](LICENSING.md).

## Installation

HIT SPEED is already included in [EMUPLER 0.2.0](https://github.com/OSCILLUNE/emupler/releases/tag/v0.2.0). If installed, select the game from the PSX library; no extra download is needed.

For a separate installation:

1. Download the [5.19 CHD](https://github.com/OSCILLUNE/hit-speed/releases/download/v5.19/HIT.SPEED.chd) and check its [SHA-256](docs/evidence/5.19-disc-sha256.txt).
2. On EMUPLER, copy it into `emupler/roms/psx/` on the SD card. Do not install a duplicate CHD or CUE/BIN and do not overwrite existing saves, then select **HIT SPEED**.
3. On a desktop, open the CHD with a PSX emulator that supports multi-track CHD and CD-DA.

**Handheld compatibility:** The project owner reports that HIT SPEED runs well on ArkOS on the R36S and compatible R36S-style handhelds.

**Apple mobile compatibility:** The project owner reports that HIT SPEED runs on iPhone and iPad using RetroArch with the PCSX ReARMed core.

## Controls

| During play | Control |
| --- | --- |
| Steer | D-pad left / right or the left analog stick |
| Throttle | Cross or D-pad up |
| Brake | Square or D-pad down |
| Use held item | Circle or R1 |
| Pause and open race options | Select |
| Adjust Music or SFX level in Pause | Left / right or Cross |

See the [user manual](docs/USER-MANUAL.md) for menu controls, race modes and decoding the progress bar. No Sony BIOS, commercial game image, emulator executable or console firmware is included. This is an independent project, not an official Sony or AKAI product.

## Download

**[HIT SPEED 5.19 (.chd, 59.34 MB)](https://github.com/OSCILLUNE/hit-speed/releases/download/v5.19/HIT.SPEED.chd)** is the ready-to-play disc image. The [ROM license](ROM-LICENSE.md) allows free use and redistribution of the unmodified disc as part of or for use with EMUPLER with the notices retained. The source is provided for inspection; the audio masters are not included, so a standalone rebuild of the exact CHD is not possible from this checkout alone. See [Downloads](DOWNLOADS.md) for the license pack and checksums.

## More from OSCILLUNE

<table align="center">
<tr>
<td align="center" width="50%"><a href="https://oscillune.github.io/emupler/"><img src="https://raw.githubusercontent.com/OSCILLUNE/emupler/main/media/emupler-catalog-cover.png" height="180" alt="EMUPLER"></a></td>
<td align="center" width="50%"><a href="https://oscillune.github.io/SampleTERM/"><img src="https://raw.githubusercontent.com/OSCILLUNE/SampleTERM/main/docs/assets/sampleterm-banner.webp" height="180" alt="SampleTERM"></a></td>
</tr>
<tr>
<td align="center">Retro game launcher and media tools for the AKAI MPC Sample. Load ROMs directly from your SD card.</td>
<td align="center">A real Bash shell and on-device SampleCHECK diagnostics for the AKAI MPC Sample.</td>
</tr>
<tr>
<td align="center"><a href="https://oscillune.github.io/emupler/">Website ↗</a></td>
<td align="center"><a href="https://oscillune.github.io/SampleTERM/">Website ↗</a></td>
</tr>
<tr>
<td align="center"><a href="https://github.com/OSCILLUNE/emupler">GitHub ↗</a></td>
<td align="center"><a href="https://github.com/OSCILLUNE/SampleTERM">GitHub ↗</a></td>
</tr>
</table>

[ArpeggiGator](https://oscillune.github.io/ArpeggiGator/) · [Antonio](https://github.com/OSCILLUNE/atb#readme)

[Write to OSCILLUNE](https://github.com/OSCILLUNE/hit-speed/issues/new) via GitHub Issues. Do not include private device or account details.

[Source and asset terms](LICENSING.md) · [Third-party notices](THIRD-PARTY-NOTICES.md)
