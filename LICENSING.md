# Licensing and credits

HIT SPEED is an independent homebrew developed by OSCILLUNE. The [approved ROM license](ROM-LICENSE.md) allows free use and redistribution of the identified unmodified disc as part of or for use with EMUPLER. The [repository license](LICENSE) reserves all other rights; this is not an open-source grant. Publication and licensing are separate; permissions are limited to the exact disc identified in the ROM license.

| Component | Evidence and scope |
| --- | --- |
| Game code, vehicle/track geometry, UI and vehicle effects | Freestanding project source and generators are in src/. No proprietary runtime SDK is packaged. The in-game splash is derived from the approved artwork documented below. |
| In-game pixel lettering | Fixed 5×7 glyph masks in game.c; no standalone font file, font library, or system font is loaded by the shipped game. All 43 masks from the preserved 4.0 project source are byte-for-byte identical to the first 43 masks of 5.19; 30 later masks are inline in the same table. This verifies project lineage and implementation, not independent original authorship; no external font source or license is asserted. See [build and font evidence](docs/evidence/5.19-runtime-font.txt). |
| In-game splash | Full-frame 320×240 native derivative of the approved owner-supplied Gemini output. No extra lettering was added by the game. |
| Repository cover | The exact Gemini JPEG supplied and approved by the owner on 2026-12-22 is preserved as media/hit-speed-cover.jpeg. See [art provenance](docs/evidence/5.12-art-provenance.txt). |
| Sunset Slot | Petarda V1 original deterministic synth; direct 44.1 kHz stereo render matched the prior MP3, sample-for-sample in duration and alignment. The synthesis source and recovery evidence are held privately. |
| Last Boss, Over the Redline, Twilight Glide, Azure Pursuit | Owner attested that these four original music files were generated in Gemini. Matching source hashes and audio checks are recorded; individual generation-thread attribution and the applicable output rights have not been independently verified in this source checkout. |
| Barefoot Inferno beach soundtrack | On 2026-12-22 at 18:55:20 CET, the owner confirmed the audio in the supplied video.mp4 was theirs and generated in Gemini. The exact video and derived PCM are identified in the [private provenance record](docs/evidence/5.18-beach-audio-provenance.md). The generation conversation and applicable redistribution terms were not independently verified. |
| OSCILLUNE branding and characters | Retained under the project’s private rights notice; no separate reuse permission is conveyed. |

On 2026-12-22 at 19:20:16 CET the owner confirmed that they did not upload another person’s recordings, samples or stems when generating the Gemini music. See the [scoped input attestation](docs/evidence/5.19-gemini-audio-input-attestation.md). This does not cover the artwork or separately sourced Petarda V1 menu track.

## Disc audio manifest

| CD track | Composition | Scene | Input used |
| --- | --- | --- | --- |
| 02 | Sunset Slot (Petarda V1) | Title and selection | Original synthesizer, not the reference MP3 |
| 03 | Last Boss | Muddy Horizon | Original available 192 kb/s Gemini MP3 |
| 04 | Over the Redline | Rain in the Neon City | Original available 192 kb/s Gemini MP3 |
| 05 | Twilight Glide | White Line | Original available 192 kb/s Gemini MP3 |
| 06 | Beach soundtrack | Barefoot Inferno | Owner-confirmed Gemini-generated audio from private video.mp4; decoded without additional lossy encoding |
| 07 | Azure Pursuit | Divine Intervention | Original available 192 kb/s Gemini MP3 |

All six audio tracks are 44.1 kHz 16-bit stereo PCM on disc. Decoding the four MP3 sources and the video AAC to PCM introduced no further lossy encoding; it does not restore fidelity lost in the input compression. See [verified source and PCM checksums](docs/evidence/CDDA-media-provenance.json) and [final PCM checksums](docs/evidence/5.18-CDDA-PCM.json).

## Service terms and publication status

- [Google Terms of Service](https://policies.google.com/terms?hl=en) say Google does not claim ownership of original content generated using services that offer generation. Google’s own and third-party material remain distinct; this is not a blanket grant for third-party rights.
- [Gemini Apps Help — generate music with Lyria](https://support.google.com/gemini/answer/16901237?hl=en-gb) documents saving outputs as MP3 or MP4 and sharing them. This establishes normal product features, not the exact generation process, recording date or clearance of any specific track.
- The [OpenAI Europe Terms of Use](https://openai.com/en-GB/policies/eu-terms-of-use/) address ownership of Output as between the user and OpenAI, to the extent permitted by law, and distinguish third-party output. They do not prove exclusive ownership or replace independent clearance. Sunset Slot is identified in project records as Petarda V1’s original deterministic synthesis; its exact approval/source evidence is distinct from Gemini music.
- The approved [ROM license](ROM-LICENSE.md) records only the owner’s permissions. Output provenance and third-party rights caveats remain. The exact Gemini generation threads have not been independently reviewed; no exclusive ownership or unrestricted asset reuse is asserted. The six required audio masters are not included.

Sony, PlayStation, AKAI and MPC Sample are names of their respective owners; compatibility descriptions do not imply endorsement. See [Third-party notices](THIRD-PARTY-NOTICES.md).
