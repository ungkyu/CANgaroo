# Enabled-interface regression tests

Build enabled_interfaces.pro with Qt Widgets/Test/XML and zlib; run with
QT_QPA_PLATFORM=offscreen when no display is available.

Exercise the actual MeasurementSetup, status, Tx Generator, RawTx, Replay and
Gateway widgets against fake discovered interfaces. BackendStub supplies no
physical adapters, USB transfers or listener threads. Discovery intentionally
includes unchecked and unconfigured devices, so tests detect accidentally using
the discovery list for runtime choices.

Cover checkbox changes, no enabled interfaces, duplicate/invalid references,
preserving an enabled selection, no implicit rerouting, preventing additions
with an empty selection, Replay Trace-only fallback, and saving/re-enabling a
disabled Gateway destination.

The stub supplies no BusTrace instance; Gateway's unused trace connection emits
a Qt warning in these tests. This does not exercise actual forwarding or hardware.

SPDX-License-Identifier: GPL-2.0-or-later
Fork changes: 2026-12-11.
