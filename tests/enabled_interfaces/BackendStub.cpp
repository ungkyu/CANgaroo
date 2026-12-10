// SPDX-License-Identifier: GPL-2.0-or-later
// Fork changes (2026-12-11): no physical drivers, I/O or measurement threads in widget tests.
#include "core/Backend.h"
#include "core/BusTrace.h"
#include "driver/BusInterface.h"

Backend::Backend() : QObject(nullptr), _measurementRunning(false), _measurementStartTime(0),
    _setup(this), _trace(nullptr), _logModel(nullptr), _conditionalLoggingManager(nullptr)
{
    connect(&_setup, &MeasurementSetup::onSetupChanged, this, &Backend::onSetupChanged);
}
Backend::~Backend() { qDeleteAll(_drivers); }
MeasurementSetup &Backend::getSetup() { return _setup; }
bool Backend::isMeasurementRunning() const { return _measurementRunning; }
void Backend::addCanDriver(CanDriver &driver) { driver.init(_drivers.size()); _drivers.append(&driver); }
BusInterfaceIdList Backend::getInterfaceList() {
    BusInterfaceIdList ids;
    for (auto *driver : _drivers) ids.append(driver->getInterfaceIds());
    return ids;
}
BusInterface *Backend::getInterfaceById(BusInterfaceId id) {
    auto *driver = _drivers.value(id >> 8);
    return driver ? driver->getInterfaceById(id) : nullptr;
}
QString Backend::getInterfaceName(BusInterfaceId id) {
    auto *intf = getInterfaceById(id); return intf ? intf->getName() : QString();
}
QString Backend::getDriverName(BusInterfaceId id) {
    auto *driver = _drivers.value(id >> 8); return driver ? driver->getName() : QString();
}
BusInterface *Backend::getInterfaceByDriverAndName(QString, QString) { return nullptr; }
pCanDb Backend::loadDbc(QString, QString *) { return {}; }
pLinDb Backend::loadLdf(QString, QString *) { return {}; }
CanDbMessage *Backend::findDbMessage(const BusMessage &msg) const { return _setup.findDbMessage(msg); }
BusTrace *Backend::getTrace() { return nullptr; }
double Backend::currentTimeStamp() const { return 0; }
void Backend::onMessageEnqueued(int) {}
void BusTrace::enqueueMessage(const BusMessage &, bool) {}
BusMessage BusTrace::getMessage(int) { return {}; }
void BusTrace::flushQueue() {}
