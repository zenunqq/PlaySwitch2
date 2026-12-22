# Cross-building the native core for PS5

PlaySwitch2's native core (`src/Native`) cross-compiles for the PS5 (FreeBSD/Prospero,
x86_64) against the open-source [PS5 Payload SDK](https://github.com/ps5-payload-dev/sdk)
by John Törnblom, pinned here as `third_party/ps5-payload-sdk`. That SDK targets
already-exploited consoles; it does not provide, and this repository does not include,
anything that gains that access in the first place.

This produces `libplayswitch2native.so` for the PS5 only — the library that backs
`list`/`setup`/`mods`/`export`/`import`/`launch`/`buttons`/`update`/`trim-cache`. It does
not build a PS5 app, and it does not touch the emulator core itself (`third_party/Eglantine`),
which needs its own PS5 port (renderer, audio, input, packaging) on top of this.

## One-time setup

```console
$ git submodule update --init third_party/ps5-payload-sdk
$ sudo apt-get install bash clang-18 lld-18 wget cmake ninja-build
$ cd third_party/ps5-payload-sdk
$ sudo make DESTDIR=/opt/ps5-payload-sdk install
$ export PS5_PAYLOAD_SDK=/opt/ps5-payload-sdk
$ sudo -E ./libcxx.sh   # fetches and builds libc++ for Prospero; needs network access
```

## Building

```console
$ export PS5_PAYLOAD_SDK=/opt/ps5-payload-sdk
$ cmake --preset ps5
$ cmake --build --preset ps5
```

The result is `BuildPS5/Output/libplayswitch2native.so`, an x86_64 FreeBSD ELF shared
object. Verified in CI by cross-compiling it on every push (`.github/workflows/build.yml`);
CI does not run it, since that needs a PS5.

## What's still missing for a real PS5 app

- A PS5 renderer/audio/input layer for the emulator core itself, and a packaged app
  (eboot, param.sfo, icons) that loads this library in-process rather than spawning it,
  all of which need the PS5 SDK's app-packaging pieces and a real console to test on.
- The jailbreak/elevation/mounting layer that gets a console into a state where any of
  this can run at all. That is out of scope here; bring your own, as EglantinePS5 does.
