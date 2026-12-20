# 0001 — Deterministic native audio path, Python offline only

**Date:** 2026-12-20 (recorded; decided in the technical design v0.1)
**Status:** accepted

## Context

Live speech and singing need low, predictable latency. Analysis and fitting need heavy numerical libraries and have no time limit.

## Decision

The live path is deterministic signal processing in C++20, built with CMake. It does not allocate, lock, use files or the network, or run Python or machine learning. Python (NumPy, SciPy, Praat-Parselmouth, WORLD) is used only offline. The two sides meet in a compiled preset file.

## Rejected

- **Neural voice conversion in v1:** it solves a different problem and would obscure evaluation of the signal processing core.

## Consequences

Presets must be compiled before live use, and their format is an interface between two languages.

## Revisit when

Testing shows that the signal processing approach cannot reach the quality goals.

## Sources

- [Technical design](../technical-design.md), sections 1, 3, 44, 61 and 63 (read 2026-12-20)
