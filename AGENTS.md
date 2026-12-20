# Project instructions

Windows-only, local voice morphing: a C++20 real-time engine in `engine/` and an offline Python harness (`voiceprof`) in `profiler/`.

## Commands

Run from the repository root in PowerShell. Setup needs any Python with `pip`, and git. `uv` finds or downloads Python 3.12 for `.venv`; 3.14 fails because `pyworld` has no Windows build for it. Visual Studio is not needed.

```powershell
py -m pip install uv
py -m uv sync --python 3.12 --extra dev --extra world --locked
git clone https://github.com/breakfastquay/rubberband.git .cache/rubberband-src
git -C .cache/rubberband-src checkout e4296ac80b1170018a110bc326fd0d45a0eb27d6
git config core.hooksPath .githooks
```

```powershell
.\.venv\Scripts\python scripts\check.py
.\.venv\Scripts\python -m pytest profiler\tests\test_mapping.py
```

`scripts/check.py` is the gate: format, lint, types, strict C++ build, all tests. Run it before reporting done. Full logs are in `build/check/logs/`, and the built programs in `build/check/native/`.

- Old violations are counted in `scripts/check-baseline.json`, and files with old C++ conversion warnings are listed at the end of `CMakeLists.txt`. Both may only shrink. After fixing some, run `scripts\check.py --update-baseline`.
- Without the Rubber Band source the gate prints `SKIPPED` and does not cover the adapter, `morph_raw` or `morph_stream`.
- The gate compiles with Zig's Clang. Only CI compiles with Visual Studio, so check CI after C++ changes.

## Verification beyond the gate

Device routing, sound quality and physical latency need a person: follow the [manual first-run check](docs/native-engine.md#manual-first-run-check). Report these as pending, never as passed, and record results in `docs/live-route-smoke-test.md`.

## Conventions

- Code on the real-time path (`process()` and what it calls) must not allocate, lock, log, throw or touch files. Allocate in `prepare()`. No check catches a violation.
- The DSP graph runs on 48 kHz mono float32. Convert at the device or file boundary.
- Specs: `docs/specs/<id>-<slug>/plan.md`. Lasting decisions: `docs/adr/NNNN-<slug>.md`.
- `ROADMAP.md` keeps code, measurements and listening evidence apart. A passing test is not evidence of sound quality.

## Interfaces that must stay compatible

- `preset.vmp`: written by `profiler/voiceprof/compile.py`, read by `engine/src/compiled_preset.cpp`. A layout change needs a new version number, both sides and `fixtures/synthetic/preset.vmp` in one change.
- `schemas/*.schema.json`: profiles and presets carry `schemaVersion`.

## Gotchas

- Plain `pytest` can fail with `PermissionError` on `pytest-of-<user>` when another Windows account, such as an agent sandbox, created that folder. Add `-p no:cacheprovider --basetemp=build\pytest`; the gate does this itself.
- Building with Zig at ninja's default parallelism can exhaust memory ("The paging file is too small"). Pass `--parallel 8`.

## Manual PowerShell launches

- Rule: Give each manual audio diagnostic as a self-contained single-line command, and tell the user to press Enter after pasting it.
- Why: Pasted commands must work regardless of how the terminal handles newlines or the end of clipboard text.
- How to apply: Quote the absolute executable path and all endpoint IDs. Put arguments inline and avoid variables shared between separate code blocks.
