// SPDX-License-Identifier: GPL-2.0-or-later
// Fork changes (2026-12-10): exercise native BLF input independently of hardware.
#include <QtTest>
#include <QBuffer>
#include <QFile>
#include <QtEndian>
#include "core/BlfReader.h"

namespace {
void put16(QByteArray &b, int at, quint16 v) { qToLittleEndian(v, b.data() + at); }
void put32(QByteArray &b, int at, quint32 v) { qToLittleEndian(v, b.data() + at); }
QByteArray object(quint32 type, QByteArray body, quint64 ticks = 1234567890, int version = 1, int clock = 2) {
    QByteArray h(version == 2 ? 40 : 32, '\0');
    h.replace(0, 4, "LOBJ"); put16(h, 4, h.size()); put16(h, 6, version);
    put32(h, 8, h.size() + body.size()); put32(h, 12, type); put32(h, 16, clock);
    qToLittleEndian(ticks, h.data() + 24); return h + body;
}
QByteArray container(QByteArray data, int method = 2) {
    QByteArray b(16, '\0'); put16(b, 0, method); put32(b, 8, data.size());
    b += method == 2 ? qCompress(data).mid(4) : data;
    QByteArray h(16, '\0'); h.replace(0, 4, "LOBJ"); put16(h, 4, 16);
    put32(h, 8, 16 + b.size()); put32(h, 12, 10);
    auto all = h + b; all += QByteArray(all.size() % 4, '\0'); return all;
}
QByteArray file(QByteArray containers) {
    QByteArray h(144, '\0'); h.replace(0, 4, "LOGG"); put32(h, 4, 144); return h + containers;
}
QByteArray classic(int channel = 1, int flags = 0, int dlc = 2) {
    QByteArray b(16, '\0'); put16(b, 0, channel); b[2] = flags; b[3] = dlc;
    put32(b, 4, 0x80012345); b[8] = '\x12'; b[9] = '\x34'; return b;
}
bool read(QByteArray b, QVector<BlfReader::Frame> &frames, QString &error) {
    QBuffer buffer(&b); buffer.open(QIODevice::ReadOnly); return BlfReader::read(buffer, frames, error);
}
}
class BlfReaderTest : public QObject {
    Q_OBJECT
private slots:
    void pythonCanFixtures() {
        for (const auto &name : {"fixtures/python-can-raw.blf", "fixtures/python-can-zlib.blf"}) {
            QFile input(QFINDTESTDATA(name)); QVERIFY(input.open(QIODevice::ReadOnly));
            QVector<BlfReader::Frame> frames; QString error;
            QVERIFY2(BlfReader::read(input, frames, error), qPrintable(error));
            QCOMPARE(frames.size(), 4); QCOMPARE(frames[0].channel, 1);
            QCOMPARE(frames[0].message.getId(), 0x123u); QVERIFY(!frames[0].message.isExtended());
            QCOMPARE(frames[0].message.getByte(1), 0x34);
            const auto &fd = frames[1].message;
            QCOMPARE(frames[1].channel, 2); QCOMPARE(fd.getId(), 0x18DAF110u);
            QVERIFY(fd.isExtended()); QVERIFY(fd.isFD()); QVERIFY(fd.isBRS()); QVERIFY(fd.isESI());
            QVERIFY(!fd.isRX()); QCOMPARE(fd.getLength(), 64); QCOMPARE(fd.getByte(63), 63);
            QCOMPARE(fd.getTimestamp_us(), 125000); QVERIFY(frames[2].message.isRTR());
            QCOMPARE(frames[3].message.getTimestamp_us(), 500000); QVERIFY(frames[3].message.isErrorFrame());
        }
    }
    void classicAndContainers() {
        for (int method : {0, 2}) {
            auto objects = object(1, classic()) + object(86, classic(2, 1), 1000, 2, 1);
            // The second object crosses the container boundary.
            auto bytes = file(container(objects.left(57), method) + container(objects.mid(57), method));
            QVector<BlfReader::Frame> frames; QString error;
            QVERIFY2(read(bytes, frames, error), qPrintable(error)); QCOMPARE(frames.size(), 2);
            QCOMPARE(frames[0].channel, 2); QCOMPARE(frames[0].message.getTimestamp_us(), 10000);
            QVERIFY(!frames[0].message.isRX());
            const auto &m = frames[1].message;
            QCOMPARE(m.getTimestamp_us(), 1234567); QCOMPARE(m.getId(), 0x12345u);
            QVERIFY(m.isExtended()); QCOMPARE(m.getLength(), 2); QCOMPARE(m.getByte(1), 0x34);
        }
    }
    void fdVariants() {
        for (bool is64 : {false, true}) {
            QByteArray b(is64 ? 52 : 84, '\0');
            if (is64) {
                b[0] = 3; b[1] = 9; b[2] = 12; b[34] = 1;
                put32(b, 4, 0x123); put32(b, 12, 0x7000); b[40] = '\x55';
            } else {
                put16(b, 0, 3); b[2] = 1; b[3] = 9; put32(b, 4, 0x123);
                b[13] = 7; b[14] = 12; b[20] = '\x55';
            }
            QVector<BlfReader::Frame> frames; QString error;
            QVERIFY2(read(file(container(object(is64 ? 101 : 100, b))), frames, error), qPrintable(error));
            QCOMPARE(frames.size(), 1); QCOMPARE(frames[0].channel, 3);
            const auto &m = frames[0].message;
            QVERIFY(m.isFD()); QVERIFY(m.isBRS()); QVERIFY(m.isESI()); QVERIFY(!m.isRX());
            QCOMPARE(m.getLength(), 12); QCOMPARE(m.getByte(0), 0x55);
            if (is64) {
                // Some CANoe captures declare valid bytes beyond the stored data.
                b.resize(41);
                QVERIFY2(read(file(container(object(101, b))), frames, error), qPrintable(error));
                QCOMPARE(frames[0].message.getByte(0), 0x55);
                QCOMPARE(frames[0].message.getByte(11), 0);
                b[35] = 1; // Extension offset may not point inside the header.
                QVERIFY(!read(file(container(object(101, b))), frames, error));
                QVERIFY(frames.isEmpty());
            }
        }
    }
    void remoteErrorAndUnknown() {
        QByteArray errorBody(32, '\0'); put16(errorBody, 0, 1);
        auto data = object(999, QByteArray(5, '\0')) + QByteArray(3, '\0')
                  + object(1, classic(1, 0x80, 8)) + object(73, errorBody);
        QVector<BlfReader::Frame> frames; QString error;
        QVERIFY2(read(file(container(data)), frames, error), qPrintable(error));
        QCOMPARE(frames.size(), 2); QVERIFY(frames[0].message.isRTR());
        QCOMPARE(frames[0].message.getByte(0), 0); QVERIFY(frames[1].message.isErrorFrame());
    }
    void rejectsCorruption() {
        auto valid = file(container(object(1, classic())));
        QList<QByteArray> bad = {QByteArray("invalid"), valid.left(100), valid.chopped(1),
            file(container(object(1, classic()).chopped(1))),
            file(container(object(1, classic()), 99)), file(container(object(1, QByteArray(2, '\0')))),
            file(container(object(1, classic(), 0, 3))), file(container(object(1, classic(0)))),
            file(container(object(1, classic(), 0, 1, 7)))};
        auto corrupt = valid; corrupt[corrupt.size() - 6] ^= 0x7f; bad.append(corrupt);
        auto oversized = valid; put32(oversized, 144 + 8, 0xffffffffu); bad.append(oversized);
        auto hugeContainer = container(object(1, classic()), 0);
        put32(hugeContainer, 24, 0xffffffffu); bad.append(file(hugeContainer));
        // A valid first message must not survive a failure later in the file.
        bad.append(file(container(object(1, classic()) + object(1, QByteArray(2, '\0')))));
        for (const auto &b : bad) {
            QVector<BlfReader::Frame> frames{{BusMessage(), 1}}; QString error;
            QVERIFY(!read(b, frames, error)); QVERIFY(frames.isEmpty()); QVERIFY(!error.isEmpty());
        }
    }
};
QTEST_GUILESS_MAIN(BlfReaderTest)
#include "BlfReaderTest.moc"
