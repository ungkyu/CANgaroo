// SPDX-License-Identifier: GPL-2.0-or-later
// Fork changes (2026-12-10): native BLF replay input.
#include "BlfReader.h"
#include <QtEndian>
#include <algorithm>
#include <limits>
#include <zlib.h>

namespace {
constexpr quint32 Limit = 64 * 1024 * 1024;
quint16 u16(const char *p) { return qFromLittleEndian<quint16>(p); }
quint32 u32(const char *p) { return qFromLittleEndian<quint32>(p); }
quint64 u64(const char *p) { return qFromLittleEndian<quint64>(p); }
quint8 byte(const char *p) { return static_cast<quint8>(*p); }
constexpr int lengths[] = {0,1,2,3,4,5,6,7,8,12,16,20,24,32,48,64};

bool decode(const QByteArray &object, QVector<BlfReader::Frame> &frames, QString &error)
{
    const char *p = object.constData();
    const auto type = u32(p + 12);
    if (type != 1 && type != 86 && type != 73 && type != 100 && type != 101)
        return true; // Non-CAN events do not participate in replay.
    const auto version = u16(p + 6), header = u16(p + 4);
    if ((version != 1 && version != 2) || header < (version == 1 ? 32 : 40)) {
        error = QStringLiteral("Unsupported CAN object header version/size."); return false;
    }
    const auto clock = u32(p + 16);
    const auto ticks = u64(p + 24);
    if (clock != 1 && clock != 2) {
        error = QStringLiteral("Unsupported BLF timestamp unit."); return false;
    }
    if (clock == 1 && ticks > quint64(std::numeric_limits<qint64>::max() / 10)) {
        error = QStringLiteral("BLF timestamp overflow."); return false;
    }
    const qint64 us = clock == 1 ? qint64(ticks * 10) : qint64(ticks / 1000);
    const int size = object.size() - header;
    p += header;
    const int minimum = type == 100 ? 84 : type == 101 ? 40 : type == 73 ? 32 : 16;
    if (size < minimum) { error = QStringLiteral("Truncated CAN object."); return false; }
    quint16 channel = type == 101 ? byte(p) : u16(p);
    quint32 id = 0;
    int dlc = 0, valid = 0, dataOffset = 0, available = 0;
    bool fd = false, brs = false, esi = false, rtr = false, rx = true;
    if (type == 101) {
        dlc = byte(p + 1); valid = byte(p + 2); id = u32(p + 4);
        const auto flags = u32(p + 12);
        fd = flags & 0x1000; brs = flags & 0x2000; esi = flags & 0x4000;
        rtr = flags & 0x10; rx = !byte(p + 34); dataOffset = 40;
        const int end = byte(p + 35) ? byte(p + 35) - header : size;
        if (end < dataOffset || end > size) { error = QStringLiteral("Invalid FD extension offset."); return false; }
        available = end - dataOffset;
    } else if (type == 73) {
        dlc = byte(p + 10); id = u32(p + 16); valid = dlc; dataOffset = 24; available = 8;
    } else {
        const auto flags = byte(p + 2);
        dlc = byte(p + 3); id = u32(p + 4); rx = !(flags & 1); rtr = flags & 0x80;
        if (type == 100) {
            const auto flagsFd = byte(p + 13);
            fd = flagsFd & 1; brs = flagsFd & 2; esi = flagsFd & 4;
            valid = byte(p + 14); dataOffset = 20; available = 64;
        } else { valid = std::min(dlc, 8); dataOffset = 8; available = 8; }
    }
    if (dlc > 15 || valid > (fd ? 64 : 8) || (!fd && (brs || esi)) || (fd && rtr)) {
        error = QStringLiteral("Invalid CAN DLC/flags/payload length."); return false;
    }
    const int length = fd ? lengths[dlc] : std::min(dlc, 8);
    if (valid > length || channel == 0) { error = QStringLiteral("Invalid CAN channel/payload length."); return false; }
    BusMessage message;
    message.setId(id & 0x1fffffff); message.setExtended(id & 0x80000000);
    message.setFD(fd); message.setBRS(brs); message.setESI(esi);
    message.setRTR(rtr); message.setRX(rx); message.setLength(length);
    message.setTimestamp_us(us);
    if (type == 73) { message.setErrorFrame(true); message.setErrorFlag(BusError::Generic); }
    for (int i = 0; i < length; ++i)
        message.setByte(i, !rtr && i < valid && i < available ? byte(p + dataOffset + i) : 0);
    frames.append({message, channel});
    return true;
}
}

bool BlfReader::read(QIODevice &input, QVector<Frame> &frames, QString &error)
{
    frames.clear(); error.clear();
    QVector<Frame> parsed;
    auto fail = [&](const QString &why) { error = why; return false; };
    char header[8];
    if (input.read(header, 8) != 8 || QByteArrayView(header, 4) != "LOGG") return fail(QStringLiteral("Invalid BLF file header."));
    const auto headerSize = u32(header + 4);
    if (headerSize < 72 || headerSize > Limit || input.read(headerSize - 8).size() != headerSize - 8)
        return fail(QStringLiteral("Truncated/invalid BLF file header."));
    QByteArray pending;
    while (!input.atEnd()) {
        char base[16];
        if (input.read(base, 16) != 16 || QByteArrayView(base, 4) != "LOBJ") return fail(QStringLiteral("Invalid BLF object header."));
        const auto size = u32(base + 8), type = u32(base + 12);
        const auto hsize = u16(base + 4);
        if (size < 16 || size > Limit || hsize < 16 || hsize > size)
            return fail(QStringLiteral("Invalid BLF object size (maximum 64 MiB)."));
        auto body = input.read(size - 16);
        if (body.size() != size - 16 || input.read(size % 4).size() != size % 4)
            return fail(QStringLiteral("Truncated BLF object."));
        if (type != 10) continue;
        const int offset = hsize - 16;
        if (body.size() < offset + 16) return fail(QStringLiteral("Truncated BLF container."));
        const char *p = body.constData() + offset;
        const auto method = u16(p);
        const auto expected = u32(p + 8);
        if (expected > Limit) return fail(QStringLiteral("BLF container exceeds 64 MiB."));
        auto data = body.mid(offset + 16);
        if (method == 2) {
            QByteArray expanded(expected ? expected : 1, '\0');
            uLongf actual = expanded.size();
            if (uncompress(reinterpret_cast<Bytef *>(expanded.data()), &actual,
                           reinterpret_cast<const Bytef *>(data.constData()), data.size()) != Z_OK || actual != expected)
                return fail(QStringLiteral("Invalid compressed BLF container."));
            expanded.resize(expected); data = expanded;
        } else if (method != 0) return fail(QStringLiteral("Unsupported BLF compression method: %1").arg(method));
        if (data.size() != expected) return fail(QStringLiteral("BLF container size mismatch."));
        pending += data;
        qsizetype pos = 0;
        while (pos < pending.size()) {
            // BLF object padding varies by type; accept up to three zero bytes.
            int padding = 0;
            while (pos < pending.size() && pending[pos] == '\0' && padding < 3) { ++pos; ++padding; }
            if (pending.size() - pos < 16) break;
            const char *o = pending.constData() + pos;
            if (QByteArrayView(o, 4) != "LOBJ") return fail(QStringLiteral("Invalid object in BLF container."));
            const auto objectSize = u32(o + 8);
            if (objectSize < 16 || objectSize > Limit || u16(o + 4) < 16 || u16(o + 4) > objectSize)
                return fail(QStringLiteral("Invalid CAN object size."));
            if (pending.size() - pos < objectSize) break;
            if (!decode(pending.mid(pos, objectSize), parsed, error)) return false;
            pos += objectSize;
        }
        pending.remove(0, pos);
        if (pending.size() > Limit) return fail(QStringLiteral("BLF object exceeds 64 MiB."));
    }
    if (!pending.isEmpty()) return fail(QStringLiteral("Truncated final BLF object."));
    std::stable_sort(parsed.begin(), parsed.end(), [](const Frame &a, const Frame &b) {
        return a.message.getTimestamp_us() < b.message.getTimestamp_us();
    });
    frames = std::move(parsed);
    return true;
}
