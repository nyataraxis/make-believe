# 0002 — Rubber Band Live as a replaceable baseline

**Date:** 2026-12-20 (recorded; decided in the technical design v0.1)
**Status:** accepted

## Context

The project needs a working pitch and formant shifter before it can judge a custom one. Rubber Band Live offers independent pitch and formant control, but is GPL unless a commercial licence is bought.

## Decision

Rubber Band Live is the first backend, behind `IMorphEngine`. It stays optional: the core builds without it, and its source is fetched separately at a pinned commit, not stored here.

## Rejected

- **Depending on Rubber Band directly:** its licence and latency could then not be escaped without a redesign.

## Consequences

Distributing a program that links it brings GPL obligations or needs a commercial licence. Its reported startup delay (44 to 60 ms at the measured ratios) exceeds the design's latency goals at large pitch shifts.

## Revisit when

A custom backend improves quality, latency and stability together, or the program is about to be distributed.

## Sources

- [Technical design](../technical-design.md), section 20 (read 2026-12-20)
- [Native engine measurements](../native-engine.md) (read 2026-12-20)
