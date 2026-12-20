# 0003 — Direct WASAPI, 48 kHz mono float32 inside

**Date:** 2026-12-20 (recorded from the design and the existing code)
**Status:** accepted

## Context

The first target is Windows. The signal processing needs one fixed format, while devices differ.

## Decision

The engine calls WASAPI directly, in shared event-driven mode. The processing graph always runs on 48 kHz mono float32, and conversion belongs at the device or file boundary.

## Rejected

- No alternative is recorded as rejected. The design names miniaudio as a suitable wrapper and ASIO as a later option; the reason the code calls WASAPI directly is not documented.

## Consequences

No audio library dependency, but the project owns device handling. The diagnostic stream accepts only 48 kHz float32 devices with one or two channels; it does not resample yet.

## Revisit when

Another platform, ASIO or devices at other sample rates are needed.

## Sources

- [Technical design](../technical-design.md), sections 38 and 40 (read 2026-12-20)
- [Native engine](../native-engine.md) (read 2026-12-20)
