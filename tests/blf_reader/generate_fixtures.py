# SPDX-License-Identifier: GPL-2.0-or-later
# Fork changes (2026-12-10): independent python-can BLF interoperability fixtures.
"""Run with python-can==4.6.1 installed; not required to build/run CANgaroo."""
from pathlib import Path
import can

assert can.__version__ == "4.6.1"
directory = Path(__file__).parent / "fixtures"
directory.mkdir(exist_ok=True)
messages = [
    can.Message(timestamp=1700000000, arbitration_id=0x123, is_extended_id=False,
                channel=0, data=[0x12, 0x34], is_rx=True),
    can.Message(timestamp=1700000000.125, arbitration_id=0x18DAF110,
                channel=1, is_fd=True, bitrate_switch=True, error_state_indicator=True,
                data=bytes(range(64)), is_rx=False),
    can.Message(timestamp=1700000000.25, arbitration_id=0x456, is_extended_id=False,
                channel=0, is_remote_frame=True, dlc=8),
    can.Message(timestamp=1700000000.5, channel=0, is_error_frame=True, data=[0]),
]
for name, compression in [("python-can-raw.blf", 0), ("python-can-zlib.blf", 6)]:
    with can.BLFWriter(directory / name, compression_level=compression,
                       max_container_size=128) as writer:
        for message in messages:
            writer.on_message_received(message)
    with can.BLFReader(directory / name) as reader:
        assert len(list(reader)) == 4
