# SPDX-License-Identifier: GPL-2.0-or-later
# Fork changes (2026-12-11): enabled interface selection/status regression tests.
TARGET = enabled_interfaces_test
include(../common.pri)
QT += widgets xml
LIBS += -lz
HEADERS += $$SRC_DIR/core/Backend.h $$SRC_DIR/core/BusTrace.h \
    $$SRC_DIR/core/MeasurementSetup.h $$SRC_DIR/core/ConfigurableWidget.h \
    $$SRC_DIR/driver/BusInterface.h
include($$SRC_DIR/window/CanStatusWindow/CanStatusWindow.pri)
include($$SRC_DIR/window/RawTxWindow/RawTxWindow.pri)
include($$SRC_DIR/window/ReplayWindow/ReplayWindow.pri)
include($$SRC_DIR/window/GatewayWindow/GatewayWindow.pri)
include($$SRC_DIR/window/TxGeneratorWindow/TxGeneratorWindow.pri)
SOURCES += EnabledInterfacesTest.cpp BackendStub.cpp ../support/LogStub.cpp \
    $$SRC_DIR/core/MeasurementSetup.cpp $$SRC_DIR/core/MeasurementNetwork.cpp \
    $$SRC_DIR/core/MeasurementInterface.cpp $$SRC_DIR/core/ConfigurableWidget.cpp \
    $$SRC_DIR/core/BusMessage.cpp $$SRC_DIR/core/BlfReader.cpp $$SRC_DIR/core/TraceLineFormat.cpp \
    $$SRC_DIR/driver/CanDriver.cpp $$SRC_DIR/driver/BusInterface.cpp $$SRC_DIR/driver/CanTiming.cpp \
    $$SRC_DIR/db/dbc/DbcParser.cpp $$SRC_DIR/db/dbc/DbcTokens.cpp \
    $$SRC_DIR/db/model/CanDb.cpp $$SRC_DIR/db/model/CanDbMessage.cpp \
    $$SRC_DIR/db/model/CanDbNode.cpp $$SRC_DIR/db/model/CanDbSignal.cpp \
    $$SRC_DIR/db/model/LinDb.cpp $$SRC_DIR/db/model/LinFrame.cpp $$SRC_DIR/db/model/LinSignal.cpp
