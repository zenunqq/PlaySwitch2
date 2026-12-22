# Third-party notices

PlaySwitch2's own code (`src/`) is original. It builds against and, when run, launches
the following third-party projects, pinned as git submodules under `third_party/` rather
than copied in, so their history, authorship and license terms stay with upstream:

- **[Eglantine](https://github.com/Djihads80/Eglantine)** (`third_party/Eglantine`), a
  Switch 2 fork of the [Eden](https://git.eden-emu.dev/eden-emu/eden) emulator. GPL-3.0-or-later.
- **[PS5 Payload SDK](https://github.com/ps5-payload-dev/sdk)** (`third_party/ps5-payload-sdk`)
  by John Törnblom, used to cross-compile `src/Native` for PS5. GPL-3.0-or-later. See
  `docs/PS5_BUILD.md`.

Both projects' own licenses and notices apply to their code in full; nothing here
relicenses or claims authorship of either.
