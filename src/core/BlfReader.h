// SPDX-License-Identifier: GPL-2.0-or-later
// Fork changes (2026-12-10): native BLF replay input.
#pragma once

#include "BusMessage.h"
#include <QIODevice>
#include <QVector>

namespace BlfReader {
struct Frame {
    BusMessage message;
    quint16 channel;
};
// Transactional: on failure frames is empty and error explains the failure.
bool read(QIODevice &input, QVector<Frame> &frames, QString &error);
}
