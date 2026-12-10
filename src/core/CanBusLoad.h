// SPDX-License-Identifier: GPL-2.0-or-later
// Fork changes (2026-12-10): estimate observed CAN frame occupancy for statistics.
#pragma once
#include "BusMessage.h"
#include <optional>

namespace CanBusLoad {
// Conservative estimate, not wire-level measurement: stuffing is approximated.
// Errors/retries not delivered by the adapter cannot be included.
inline quint32 estimatedBits(const BusMessage &message)
{
    if (message.isErrorFrame()) return 0;
    const auto payload = message.isRTR() ? 0u : quint32(message.getLength()) * 8;
    quint32 bits = 47 + payload + (message.isExtended() ? 20 : 0) + (message.isFD() ? 20 : 0);
    return bits + bits / 5;
}

inline std::optional<quint64> durationNs(const BusMessage &message, unsigned nominalRate, unsigned dataRate)
{
    if (!nominalRate) return std::nullopt;
    const auto total = estimatedBits(message);
    if (!total) return 0;
    if (!message.isFD() || !message.isBRS())
        return quint64(total) * 1000000000ULL / nominalRate;
    if (!dataRate) return std::nullopt;
    // SOF through BRS: 17 bits (base ID), 36 bits (extended ID).
    // Keep CRC delimiter, ACK, EOF and intermission in the nominal phase.
    // Treat the BRS/CRC-delimiter transition bits as nominal conservatively.
    const quint32 arbitration = message.isExtended() ? 36 : 17;
    const quint32 nominalBits = arbitration + arbitration / 5 + 13;
    const quint32 dataBits = total - nominalBits;
    return quint64(nominalBits) * 1000000000ULL / nominalRate
         + quint64(dataBits) * 1000000000ULL / dataRate;
}

inline double percent(quint64 current, quint64 previous, qint64 elapsedMs)
{
    if (elapsedMs <= 0 || current < previous) return 0.0;
    return qMin(100.0, double(current - previous) / (double(elapsedMs) * 10000.0));
}
}
