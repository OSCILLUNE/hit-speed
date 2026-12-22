# Build and verify 5.19

HIT SPEED is freestanding C plus MIPS assembly. It uses no proprietary PlayStation SDK, bundled BIOS, emulator, or commercial game data. Build tools: LLVM Clang with MIPS I, LLVM objcopy, LLD and Python 3; paths can be overridden with CLANG, OBJCOPY, LLD and PYTHON. CHD tooling: MAME chdman, validated with 0.289 using CD LZMA/zlib/FLAC without Zstandard.

The repository includes inspectable source and a prebuilt CHD, but the six required audio masters are not distributed. An exact rebuild is not possible from this repository alone. To reproduce the validated package independently, obtain the six privately approved 44.1 kHz stereo s16le source PCM inputs, track02.pcm through track07.pcm. Check them against the final disc PCM hashes in [the audio build evidence](evidence/5.18-CDDA-PCM.json). To reproduce those private derivatives from the earlier six *pre-trim, pre-loop* 5.16 PCM masters, run `python3 make_race_audio.py /absolute/path/to/5.16-PCM-masters` from src, which checks no authorization itself and is not for unrelated assets.

From this repository:

```sh
cd src
sh build.sh
chdman createcd -i 'HIT SPEED.cue' -o 'HIT SPEED.chd' -c cdlz,cdzl,cdfl
chdman verify -i 'HIT SPEED.chd'
shasum -a 256 -c ../docs/evidence/5.19-disc-sha256.txt
```

This creates one Mode 2 Form 1 data track and six stereo CD-DA tracks. CHD is the distribution image; BIN and CUE are archival masters and are not included. Verified with exact ARM .67 launcher routing and PCSX-ReARMed. Compare readback from `chdman extractcd` byte for byte with the original BIN/CUE. Do not commit generated disc images, private audio or raw capture files.
