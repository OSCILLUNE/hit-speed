# 5.19 QA and provenance limits

Exact ARM EMUPLER .67 routed and played the 5.19 CHD, completed all five courses, and verified save/load with restored RAM and stereo output. CHD verify and byte-identical BIN/CUE extraction passed. The six CD audio payloads are byte-identical to 5.18.

- [CHD, BIN and CUE digests](evidence/5.19-disc-sha256.txt)
- [Exact ARM launcher route](evidence/5.19-arm-route.log)
- [Five-course ARM run and 19 FPS sampled winter frames](evidence/5.19-arm-races.log)
- [ARM save/load](evidence/5.19-arm-save.log)
- [CHD verification](evidence/5.19-chd-verify.log)
- [LCD tree motion and spacing analysis](evidence/5.19-lcd-tree-model.log)

WHITE LINE pines are deterministic, staggered and no longer repeated as identical pairs. The tested schedule samples ARM frames nominally at 19 FPS and is not a measurement of the actual MPC LCD. Presentation gaps of up to five simulation ticks avoid the original same-side ambiguity at maximum boost; longer gaps may still alias. Older emulator save states are preserved but compatibility across images is not guaranteed.

OSCILLUNE approved the [limited ROM permissions](../ROM-LICENSE.md). The pre-publication audit found no hard blocker to sharing the exact HIT SPEED 5.19 disc with the disclosed caveats. This is not a guarantee of rights in Gemini output or clearance for other uses. The cover and five race tracks are disclosed as Gemini-generated; the audio masters are not included, preventing a standalone exact rebuild. The owner confirmed that audio as their Gemini generation on 2026-12-22; see [the provenance record](evidence/5.18-beach-audio-provenance.md). Exact chat and terms remain unverified. The owner separately [confirmed no third-party recording, sample or stem uploads for Gemini-generated music](evidence/5.19-gemini-audio-input-attestation.md); this is not blanket clearance. [Derived PCM hashes](evidence/5.18-CDDA-PCM.json) prove file identity, not ownership or licensing. Do not publish private tracks, commercial images, BIOSes, or unrelated project files.
