# Changelog

## 5.19 · Winter pines
- WHITE LINE pines are spaced and staggered separately on the left and right, with modest fixed offset and height variations to reduce apparent backward motion on a 19 FPS LCD.
- Existing lane markings, scenery beyond the pines, audio, physics, routes, controls and race timing are unchanged. Physical LCD acceptance is separate from tests.

## 5.18 · LCD road marking QA
- WHITE LINE retains dashed markings with longer spacing to prevent apparent reversal under normal LCD sampling and occasional frame gaps.
- No other gameplay, audio, timing or course changes from 5.17.
- Exact ARM .67 launcher and compatible lossless CHD verified. Physical 5.18 LCD acceptance is separate.

## 5.17 · Audio and surface QA
- Calibrated pursuit lengths to audible track endings. Outrun audio fades through departure; the finale loops for longer runs without a gap between on-disc passes.
- Local beach-sand traction, external van mirrors and Magaretto's SUCKER-2 sport detail.

## 5.16 · Five courses
- Added winter WHITE LINE between city and coast; moved Twilight Glide to winter.
- Added beach audio; changed road grip on local mud, wet city road, ice and sand.


## 5.5 — private QA baseline

- Added a native startup splash with Start/Cross skip and no accidental menu confirmation.
- Verified loading, countdown audio, all four courses, Moon Heaven transitions and deterministic image output in native emulator QA.
- Added the approved refreshed cover to the repository documentation separately from the 5.5 in-game splash.

## 5.4

- Preserved colour on cars and pickups in Moon Heaven while desaturating the scenery.
- Retained the original four-course structure, timed chases, nine-driver grid and the fixed-distance Hell Escape finale.

## 5.3

- Added Magaretto and the pink **Sucker-1**, with unique voice lines, vehicle audio and winner animation.

## 5.2

- Added starting lights, countdown beeps, a green GO cue and frozen race timing until the start.

## 5.1

- Added **Azure Pursuit**, timed Vaporwave Heaven, the flying EMU banner and post-finish winner celebration.

## 5.0

- Expanded to four courses, with stronger racing AI, collision response, item pickups and the OSCILLUNE trophy sequence.

## 5.9 — private QA candidate

- Five stereo 44.1 kHz CD-DA tracks. Sunset Slot uses the original deterministic synth; the four race tracks retain their best verified source.
- Select pause menu: resume, restart, independent music mute and exit without unlock.
- Balanced vehicle/effects volume, more roadside spectators, devils confined to Hell, and irregular sand from Volcano Coast’s right beach.
- Keeps the four-course race structure, start countdown, Moon Heaven selective grayscale, Vaporwave Heaven finale and optional ROOT BABY! course unlock.
- Exact ARM .67 disc probe, all four races, five stereo arrangements and pause QA recorded in docs/evidence.

## 5.10–5.12 — splash, mixer, and approved artwork

- 5.10 starts Sunset Slot during the splash without restarting it at either confirmation. An independent, synthesized three-second vehicle drive-away is cancelled on skip.
- 5.11 adds independent Music and SFX levels 0/1/2 to Pause. Both default to 2 and persist across resume, restart and course selection.
- 5.12 replaces the splash with the full approved 4:3 HIT SPEED / HIT X composition, downsampled directly to native 320×240 RGB555 with no duplicate overlay text. Exact original JPEG preserved as the README cover.

## 5.13 — controls and credits

- R1 also uses a held item; left analog input mirrors D-pad directions after a small deadzone.
- Credits from SELECT on either selection screen or from Pause; includes a direct OSCILLUNE home-page QR.
- Stabilized the Root Van roof and terminal logo with a single convex roof pod and fixed rear inlay.

## 5.14–5.15 — steering, Credits and showroom

- The left analog stick steers proportionally in a race after a center deadzone. Full deflection matches D-pad steering.
- Credits show the central GAME_VERSION value. SampleTERM's roof was simplified in 5.14; its vehicle is named ROOT CLI in 5.15.
- All four drivers appear in the selection showroom. HEADCOMPAT has a taller, wider EMU head, and the longer SUCKER-1 keeps its name and pink paint with four wheels and a contrasting hose.
- Cache the static driver showroom background in VRAM for steadier render spacing without changing the race renderer.
