"""The project gate: format, lint, types, C++ build and all tests. Exits non-zero on any failure."""

from __future__ import annotations

import argparse
import json
import os
import subprocess
import sys
import time
from collections import Counter
from collections.abc import Callable
from concurrent.futures import ThreadPoolExecutor
from dataclasses import dataclass, field
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
TOOLS = Path(sys.executable).parent
WORK = ROOT / "build" / "check"
BASELINE = ROOT / "scripts" / "check-baseline.json"
# Each Zig compiler process is large: ninja's default of one job per core can exhaust memory.
BUILD_JOBS = min(8, os.cpu_count() or 1)
RUBBERBAND = Path(os.environ.get("RUBBERBAND_SOURCE_DIR", ROOT / ".cache" / "rubberband-src")).resolve()
PYTHON_CODE = ["profiler", "scripts"]
NATIVE_TEST = "profiler/tests/test_native_render.py"


class CheckFailed(Exception):
    pass


@dataclass
class Findings:
    """Violations grouped by "path code", the unit the baseline counts."""

    lines: dict[str, list[str]] = field(default_factory=dict)

    def add(self, path: str, code: str, line: str) -> None:
        relative = Path(path)
        if relative.is_absolute():
            relative = relative.relative_to(ROOT)
        self.lines.setdefault(f"{relative.as_posix()} {code}", []).append(line)

    def counts(self) -> Counter[str]:
        return Counter({key: len(lines) for key, lines in self.lines.items()})


def run(name: str, command: list[str | Path], ok: tuple[int, ...] = (0,), env: dict[str, str] | None = None) -> str:
    result = subprocess.run(
        [str(part) for part in command],
        cwd=ROOT,
        env={**os.environ, **(env or {})},
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
        encoding="utf-8",
        errors="replace",
    )
    log = WORK / "logs" / f"{name}.log"
    log.write_text(result.stdout, encoding="utf-8")
    if result.returncode not in ok:
        tail = "\n".join(result.stdout.splitlines()[-40:])
        raise CheckFailed(f"{tail}\n(exit {result.returncode}, full output in {log})")
    return result.stdout


def reported(name: str, command: list[str | Path], parse: Callable[[str], Findings]) -> Findings:
    """Run a tool that exits 1 when it reports violations."""
    output = run(name, command, ok=(0, 1))
    unreadable = CheckFailed(f"{output[:2000]}\n({name} printed output this script could not read)")
    try:
        findings = parse(output)
    except ValueError as error:
        raise unreadable from error
    if not findings.lines and output.strip() not in ("", "[]"):
        raise unreadable
    return findings


def parse_ruff(output: str) -> Findings:
    findings = Findings()
    for item in json.loads(output):
        line = f"{item['filename']}:{item['location']['row']}: {item['code']} {item['message']}"
        findings.add(item["filename"], item["code"], line)
    return findings


def parse_mypy(output: str) -> Findings:
    findings = Findings()
    for text in output.splitlines():
        item = json.loads(text)
        if item["severity"] == "error":
            findings.add(item["file"], item["code"], f"{item['file']}:{item['line']}: {item['message']}")
    return findings


def ruff_format() -> Findings:
    command: list[str | Path] = [
        TOOLS / "ruff",
        "format",
        "--check",
        "--quiet",
        "--output-format",
        "json",
        *PYTHON_CODE,
    ]
    return reported("format", command, parse_ruff)


def ruff_lint() -> Findings:
    return reported("lint", [TOOLS / "ruff", "check", "--quiet", "--output-format", "json", *PYTHON_CODE], parse_ruff)


def mypy() -> Findings:
    command: list[str | Path] = [TOOLS / "mypy", "--output", "json", "--no-error-summary", "--cache-dir", WORK / "mypy"]
    return reported("types", command, parse_mypy)


def pytest(name: str, *arguments: str, env: dict[str, str] | None = None) -> None:
    # A private temp folder and no cache: the shared ones may belong to another Windows account.
    run(
        name,
        [sys.executable, "-m", "pytest", "-q", "-p", "no:cacheprovider", f"--basetemp={WORK / name}", *arguments],
        env=env,
    )


def python_tests() -> None:
    pytest("python-tests", "profiler/tests", f"--ignore={NATIVE_TEST}")


def native(with_adapter: bool) -> None:
    zig = TOOLS.parent / "Lib" / "site-packages" / "ziglang" / "zig.exe"
    build = WORK / "native"
    build.mkdir(exist_ok=True)
    for tool in ("ar", "ranlib"):
        (WORK / f"zig-{tool}.cmd").write_text(f'@"{zig}" {tool} %*\n', encoding="utf-8")
    cache = {"ZIG_GLOBAL_CACHE_DIR": str(WORK / "zig-global"), "ZIG_LOCAL_CACHE_DIR": str(WORK / "zig-local")}
    configure: list[str | Path] = [TOOLS / "cmake", "-S", ROOT, "-B", build, "-G", "Ninja"]
    definitions = {
        "CMAKE_MAKE_PROGRAM": (TOOLS / "ninja.exe").as_posix(),
        "CMAKE_BUILD_TYPE": "Release",
        "CMAKE_CXX_COMPILER": f"{zig.as_posix()};c++",
        "CMAKE_AR": (WORK / "zig-ar.cmd").as_posix(),
        "CMAKE_RANLIB": (WORK / "zig-ranlib.cmd").as_posix(),
        "STRICT_WARNINGS": "ON",
        "BUILD_BENCHMARKS": "ON" if with_adapter else "OFF",
        "RUBBERBAND_SOURCE_DIR": RUBBERBAND.as_posix() if with_adapter else "",
    }
    run("native-configure", [*configure, *(f"-D{key}={value}" for key, value in definitions.items())], env=cache)
    run("native-build", [TOOLS / "cmake", "--build", build, "--parallel", str(BUILD_JOBS)], env=cache)
    run("native-tests", [TOOLS / "ctest", "--test-dir", build, "--output-on-failure", "--no-tests=error", "-j", "4"])
    if with_adapter:
        pytest("native-render-test", NATIVE_TEST, env={"MORPH_RAW_EXECUTABLE": str(build / "morph_raw.exe")})


def compare(name: str, findings: Findings, allowed: dict[str, int]) -> str | None:
    counts = findings.counts()
    problems = []
    for key in sorted(counts):
        if counts[key] > allowed.get(key, 0):
            problems.append(f"{key}: {counts[key]} found, {allowed.get(key, 0)} allowed")
            problems.extend(f"    {line}" for line in findings.lines[key])
    if problems:
        return "\n".join(problems)
    if any(counts[key] < count for key, count in allowed.items()):
        return f"Fewer {name} violations than recorded. Lock that in: scripts/check.py --update-baseline"
    return None


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--update-baseline", action="store_true", help="record fewer existing violations; refuses to record more"
    )
    arguments = parser.parse_args()
    if sys.platform != "win32":
        sys.exit("scripts/check.py supports Windows only, like the live audio code it builds.")
    if not (TOOLS / "mypy.exe").exists():
        sys.exit("Run this with the project's .venv Python. To set it up, see Commands in AGENTS.md")
    (WORK / "logs").mkdir(parents=True, exist_ok=True)

    counted: dict[str, Callable[[], Findings | None]] = {"format": ruff_format, "lint": ruff_lint, "types": mypy}
    with_adapter = (RUBBERBAND / "single" / "RubberBandSingle.cpp").exists()
    plain: dict[str, Callable[[], Findings | None]] = {
        "python tests": python_tests,
        "native": lambda: native(with_adapter),
    }
    recorded: dict[str, dict[str, int]] = json.loads(BASELINE.read_text("utf-8")) if BASELINE.exists() else {}
    updated: dict[str, dict[str, int]] = {}

    def timed(stage: Callable[[], Findings | None]) -> tuple[Findings | None, str | None, float]:
        start = time.monotonic()
        try:
            return stage(), None, time.monotonic() - start
        except CheckFailed as failure:
            return None, str(failure), time.monotonic() - start

    failed = False
    started = time.monotonic()
    with ThreadPoolExecutor() as pool:
        stages = {**counted, **({} if arguments.update_baseline else plain)}
        futures = {name: pool.submit(timed, stage) for name, stage in stages.items()}
        for name, future in futures.items():
            findings, problem, seconds = future.result()
            if findings is not None:
                allowed = recorded.get(name, {})
                problem = compare(name, findings, allowed)
                updated[name] = dict(sorted(findings.counts().items()))
                grew = any(count > allowed.get(key, 0) for key, count in updated[name].items())
                if arguments.update_baseline and (not grew or not BASELINE.exists()):
                    problem = None
            print(f"{'FAIL' if problem else 'ok':4}  {name} ({seconds:.1f}s)", flush=True)
            if problem:
                failed = True
                print(problem, flush=True)

    if arguments.update_baseline and not failed:
        BASELINE.write_text(json.dumps(updated, indent=2) + "\n", encoding="utf-8", newline="\n")
        print(f"Recorded {sum(sum(counts.values()) for counts in updated.values())} existing violations.")
    if not with_adapter and not arguments.update_baseline:
        print(f"SKIPPED  Rubber Band adapter and native rendering: no source in {RUBBERBAND}. See AGENTS.md.")
    print(f"{'FAILED' if failed else 'passed'} in {time.monotonic() - started:.1f}s")
    return int(failed)


if __name__ == "__main__":
    sys.exit(main())
