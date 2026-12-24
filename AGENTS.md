# piDrum agent notes

## Layout and build

- Native C++/POSIX Raspberry Pi audio application. Entry point: `src/main.cpp`; serial UI: `src/UNO/`; audio/EQ logic: `src/CORE/`; POSIX support: `framework/src/`; synthesis dependency: `lib/STK/stk`.
- The root `makefile` recursively discovers C++ sources under `src/` and `framework/src/`; build flags and libraries are in `Def.mak`.
- From the repository root, run `make` for Release or `make BUILD=debug` for Debug. Outputs are `bin/Release/piDrum` and `bin/Debug/piDrum`; the root `piDrum` symlink always targets Release.
- The root build does not build STK. Ensure the gitlinked `lib/STK/stk` contents are present and `lib/STK/stk/src/libstk.a` exists; if needed, run `make -C lib/STK/stk/src` first. Link dependencies include ALSA, libsndfile, RtMidi, and pigpio.
- `make clean` removes all of `bin/`, including both build configurations.

## Verification and runtime

- No automated test or CI configuration is present; use a build plus a hardware smoke test when the Pi is available.
- Run `./piDrum` from the repository root: `config/drumkits.xml` and `snds/` are relative paths. Audio uses ALSA `hw:0,0`; serial defaults are `/dev/ttyACM0` for the IHM and `/dev/ttyAMA0` for MIDI. Startup waits for IHM configuration before opening audio.
- CLI options are `./piDrum [-t] [-portIhm ttyName] [-portPiezo ttyName]`. Pass bare tty names such as `ttyACM0`, not full `/dev/...` paths.
- UI save actions can rewrite `config/drumkits.xml`; inspect the diff after hardware runs. Loaded samples must be WAV files with one or two channels.

## Device-only scripts

- Do not use `startup.sh` or `shutdown.sh` as smoke tests: startup remounts `/` read-write, changes mixer settings, and sets real-time scheduling; shutdown force-kills `piDrum` processes. `update.sh` deploys files to `/opt/piDrum/`.
- `preparePiDrum.sh` is not standalone: it sources external scripts from `~/cirrusUseCases/`.
- `config/make_links.sh` is Python 2 and deletes/recreates `snds/links`; do not run it as a routine build step.
