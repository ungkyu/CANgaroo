# SPDX-License-Identifier: GPL-2.0-or-later
# Fork changes (2026-12-10): BLF reader regression tests.
TARGET = blf_reader_test
include(../common.pri)
LIBS += -lz
SOURCES += BlfReaderTest.cpp $$SRC_DIR/core/BlfReader.cpp $$SRC_DIR/core/BusMessage.cpp
