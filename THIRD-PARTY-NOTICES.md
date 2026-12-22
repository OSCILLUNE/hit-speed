# Third-party notices

This tree does not bundle a compiler, proprietary PlayStation SDK, Nintendo/Sony BIOS, emulator core, commercial game, font library or standalone font.

- LLVM/Clang, LLD and LLVM objcopy, Python 3, FFmpeg/ffprobe and Node.js are separately installed tools used to build or verify the project. Pillow is optional for the splash conversion script. These tools are not in the runtime image or this source staging area.
- Native and ARM QA uses an externally supplied libretro PSX core. No core executable is included or licensed here.
- The in-game font is an inline fixed glyph bitmap, with provenance tracked in LICENSING.md. Do not equate absence of a font package with proven glyph ownership.
- Generated art and owner-supplied music are inventoried in [Licensing and credits](LICENSING.md). Use of an AI service is not on its own a public distribution clearance.
