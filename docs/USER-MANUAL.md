# HIT SPEED user manual

## Launch

HIT SPEED is included in [EMUPLER 0.2.0](https://github.com/OSCILLUNE/emupler/releases/tag/v0.2.0). If already installed, simply choose HIT SPEED from the PSX library. For a separate installation:

1. Leave existing saves untouched. Do not install a duplicate CHD or CUE/BIN. Add only `HIT SPEED.chd` to the PSX library, typically `emupler/roms/psx/` on the SD card.
2. Select the game from EMUPLER's PSX library. For a desktop PSX emulator, open the CHD directly if your emulator supports multi-track CHD/CD-DA.
3. Press **Start** or **Cross** to leave the splash. The next press enters driver selection. Sunset Slot keeps playing across both screens; the splash-specific drive-away sound stops as soon as the splash is skipped.

Use current public EMUPLER 0.2.0 or a compatible emulator with multi-track CHD and CD-DA support. The earlier internal EMUPLER build 0.2.0.67 was the tested compatibility baseline; older builds may reject the image outright. Use the emulator's own trusted setup instructions for its requirements. This project does not distribute a firmware image or BIOS and has not certified booting a burned disc on stock hardware.

The project owner reports successful play on ArkOS on R36S-style handhelds and on iPhone and iPad using RetroArch with PCSX ReARMed. These reports do not establish compatibility with every hardware model.

## Menus and controller

| Context | Input | Action |
| --- | --- | --- |
| Title | Start / Cross | Open driver selection |
| Driver | D-pad left / right | Change driver |
| Course | D-pad up / down | Change course |
| Driver / course | Start / Cross | Confirm |
| Driver / course | Circle | Go back |
| Driver / course | Select | View Credits |
| Front-end menus | Triangle | Toggle music mute |
| Racing | D-pad left / right | Steer |
| Racing | Cross or D-pad up | Accelerate |
| Racing | Square or D-pad down | Brake |
| Racing | Circle or R1 | Use the held item |
| Racing | Select | Pause |
| Pause | Up / down; Cross | Choose and apply a pause option |
| Pause audio rows | Left / right or Cross | Adjust Music / SFX independently: 0 off, 1 medium, 2 full |
| Pause | Circle or Select | Resume |
| Results | Start / Cross | Continue |
| Standings | Circle | Return to driver selection |

The left stick steers proportionally in races after a small deadzone and mirrors the D-pad in menus. The D-pad takes priority on a shared axis. In Pause, choose Credits for the OSCILLUNE QR and YouTube handle. Circle returns to Pause without advancing the race.

On an MPC Sample, use the mapping shown by **EMUPLER → Settings → Game Controls → PSX** for the installed build.

## Race flow

Red lights count down, then green and a higher beep signal **GO**. The race clock starts at green. Use the coloured markers on the single progress line to see gaps between you and your rivals. Brake before a tight turn and avoid driving through opponents: rear contact reduces speed and pushes the attacking car back.

Courses 1–4 are timed chases, not finish-line races. The run freezes when time expires, then the departure and standings sequence shows the result. Course 5 (Divine Intervention) has a fixed-distance finish and the actual winning driver celebrates after the race. Its soundtrack restarts for slower runs rather than leaving a long silent finish.

Arrow around pickups, then press **Circle** or **R1** to activate a held item: pulse, mine, oil, turbo or pit crew. The nine OSCILLUNE capsules are separate collectibles. Complete the whole word to unlock the bonus trophy sequence.

## Pause and course unlocks

Select pauses the race clock and rivals. Choose **Resume**, **Restart Race**, **Music / SFX**, or **Exit Race**. Music and effects each default to 2; 0 is silent. Both levels persist throughout the current session. Turning one to 0 does not mute the other. Restart resets the race and countdown; exit returns to selection without unlocking a course.

Ordinarily, courses unlock through progression. For private QA, tap **L1 five times within two seconds** on driver selection, then press Cross to accept **ROOT BABY!** or Circle to dismiss it. Cross again brings up the course list. The cheat is session state, not a public release promise.

## Troubleshooting

- **The CHD is absent:** check that it is under the PSX ROM directory, verify its digest and refresh the library. Do not copy the archival image alongside it.
- **No music anywhere:** check the pause Music level, menu mute (Triangle), and emulator CD-DA audio. Do not change game data or firmware.
- **Different builds behave differently:** identify the source commit or QA version before reporting. Include emulator/core version, course, driver and reproduction steps.
