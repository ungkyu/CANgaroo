// SPDX-License-Identifier: GPL-2.0-or-later
// Fork changes (2026-12-11): unchecked interfaces disappear from runtime widgets.
#include <QtTest>
#include <QComboBox>
#include <QTreeWidget>
#include <QTableWidget>
#include <QTemporaryFile>
#include <QLineEdit>
#include <QPushButton>
#include "core/Backend.h"
#include "core/MeasurementNetwork.h"
#include "core/MeasurementInterface.h"
#include "driver/BusInterface.h"
#include "window/CanStatusWindow/CanStatusWindow.h"
#include "window/RawTxWindow/RawTxWindow.h"
#include "window/ReplayWindow/ReplayWindow.h"
#include "window/GatewayWindow/GatewayWindow.h"
#include "window/TxGeneratorWindow/TxGeneratorWindow.h"

class TestInterface : public BusInterface {
public:
    TestInterface(CanDriver *driver, QString name) : BusInterface(driver), _name(name) {}
    QString getName() const override { return _name; }
    void applyConfig(const MeasurementInterface &) override {}
    unsigned getBitrate() override { return 500000; }
    uint32_t getState() override { return state_stopped; }
    int getNumRxFrames() override { return 0; }
    int getNumRxErrors() override { return 0; }
    int getNumTxFrames() override { return 0; }
    int getNumTxErrors() override { return 0; }
    int getNumRxOverruns() override { return 0; }
    int getNumTxDropped() override { return 0; }
    void sendMessage(const BusMessage &) override {}
    bool readMessage(QList<BusMessage> &, unsigned) override { return false; }
private:
    QString _name;
};
class TestDriver : public CanDriver {
public:
    explicit TestDriver(Backend &backend) : CanDriver(backend) {}
    ~TestDriver() override { deleteAllInterfaces(); }
    QString getName() const override { return "Test driver"; }
    bool update() override { return true; }
};
struct Rig {
    Backend backend;
    MeasurementInterface *first, *second;
    Rig() {
        auto *driver = new TestDriver(backend);
        backend.addCanDriver(*driver);
        driver->addInterface(new TestInterface(driver, "CAN0"));
        driver->addInterface(new TestInterface(driver, "CAN1"));
        driver->addInterface(new TestInterface(driver, "UNCONFIGURED"));
        auto *network = backend.getSetup().createNetwork(); network->setName("Network");
        first = network->addBusInterface(0); first->setEnabled(true);
        second = network->addBusInterface(1); second->setEnabled(false);
    }
    void notify() { emit backend.onSetupChanged(); }
};
class EnabledInterfacesTest : public QObject {
    Q_OBJECT
private slots:
    void enabledIdsFollowCheckboxes() {
        Rig rig;
        QCOMPARE(rig.backend.getInterfaceList(), (BusInterfaceIdList{0,1,2}));
        QCOMPARE(rig.backend.getSetup().getEnabledBusInterfaces(), (BusInterfaceIdList{0}));
        auto *other = rig.backend.getSetup().createNetwork();
        other->addBusInterface(0); // Duplicate enabled reference is listed once.
        other->addBusInterface(InvalidBusInterfaceId);
        rig.second->setEnabled(true);
        QCOMPARE(rig.backend.getSetup().getEnabledBusInterfaces(), (BusInterfaceIdList{0,1}));
        rig.first->setEnabled(false);
        QCOMPARE(rig.backend.getSetup().getEnabledBusInterfaces(), (BusInterfaceIdList{1,0}));
        other->interfaces().first()->setEnabled(false);
        QCOMPARE(rig.backend.getSetup().getEnabledBusInterfaces(), (BusInterfaceIdList{1}));
    }
    void statusRebuildsWhileStopped() {
        Rig rig; CanStatusWindow status(nullptr, rig.backend);
        rig.notify();
        auto *tree = status.findChild<QTreeWidget *>(); QVERIFY(tree);
        QCOMPARE(tree->topLevelItemCount(), 1);
        QCOMPARE(tree->topLevelItem(0)->childCount(), 1);
        QCOMPARE(tree->topLevelItem(0)->child(0)->text(0), QString("CAN0"));
        rig.first->setEnabled(false); rig.second->setEnabled(true); rig.notify();
        QCOMPARE(tree->topLevelItem(0)->childCount(), 1);
        QCOMPARE(tree->topLevelItem(0)->child(0)->text(0), QString("CAN1"));
        rig.second->setEnabled(false); rig.notify();
        QCOMPARE(tree->topLevelItemCount(), 0);
    }
    void editorDoesNotRerouteDisabledSelection() {
        Rig rig; RawTxWindow editor(nullptr, rig.backend);
        BusMessage message; message.setId(0x123); message.setLength(2); message.setByte(0, 0x55);
        editor.setMessage(message, "Message", 0);
        QComboBox *choices = nullptr;
        for (auto *combo : editor.findChildren<QComboBox *>())
            if (combo->currentText().contains("CAN0")) choices = combo;
        QVERIFY(choices); QCOMPARE(choices->count(), 1);
        rig.first->setEnabled(false); rig.second->setEnabled(true); rig.notify();
        QCOMPARE(choices->count(), 1); QCOMPARE(choices->currentIndex(), -1);
        QCOMPARE(choices->itemText(0), QString("Network: CAN1"));
        rig.first->setEnabled(true); rig.notify();
        QCOMPARE(choices->currentData().toUInt(), 0u);
    }
    void generatorCannotAddWithNoEnabledSelection() {
        Rig rig; TxGeneratorWindow generator(nullptr, rig.backend); rig.notify();
        auto *choices = generator.findChild<QComboBox *>("comboBoxInterface");
        auto *manualId = generator.findChild<QLineEdit *>("lineManualId");
        auto *add = generator.findChild<QPushButton *>("btnAddManual");
        auto *active = generator.findChild<QTreeWidget *>("treeActive");
        QVERIFY(choices); QVERIFY(manualId); QVERIFY(add); QVERIFY(active);
        QCOMPARE(choices->count(), 1); manualId->setText("123");
        add->click(); QCOMPARE(active->topLevelItemCount(), 1);
        rig.first->setEnabled(false); rig.second->setEnabled(true); rig.notify();
        QCOMPARE(choices->count(), 1); QCOMPARE(choices->currentIndex(), -1);
        add->click(); QCOMPARE(active->topLevelItemCount(), 1);
        choices->setCurrentIndex(0); add->click(); QCOMPARE(active->topLevelItemCount(), 2);
        rig.second->setEnabled(false); rig.notify();
        QCOMPARE(choices->count(), 0); add->click(); QCOMPARE(active->topLevelItemCount(), 2);
    }
    void replayMappingsFollowSetup() {
        Rig rig; ReplayWindow replay(nullptr, rig.backend);
        QTemporaryFile file; QVERIFY(file.open());
        file.write("(1.000000) can0 123#0102\n"); file.flush();
        const QString path = file.fileName() + ".candump";
        QVERIFY(file.rename(path)); file.close();
        QDomDocument doc; auto root = doc.createElement("replay"); root.setAttribute("file", path);
        QVERIFY(replay.loadXML(rig.backend, root));
        const auto combos = replay.findChildren<QComboBox *>(); QCOMPARE(combos.size(), 1);
        auto *choices = combos.first(); QCOMPARE(choices->count(), 2);
        choices->setCurrentIndex(1); QCOMPARE(choices->currentData().toInt(), 0);
        rig.first->setEnabled(false); rig.second->setEnabled(true); rig.notify();
        QCOMPARE(choices->count(), 2); QCOMPARE(choices->currentData().toInt(), -1);
        QCOMPARE(choices->itemData(1).toInt(), 1);
        rig.second->setEnabled(false); rig.notify(); QCOMPARE(choices->count(), 1);
    }
    void gatewayHidesUncheckedChoices() {
        Rig rig; GatewayWindow gateway(nullptr, rig.backend);
        auto *source = gateway.findChild<QComboBox *>("cbSource");
        auto *destination = gateway.findChild<QComboBox *>("cbDest");
        QVERIFY(source); QVERIFY(destination);
        QCOMPARE(source->count(), 1); QCOMPARE(destination->count(), 1);
        rig.first->setEnabled(false); rig.second->setEnabled(true); rig.notify();
        QCOMPARE(source->count(), 1); QCOMPARE(source->currentIndex(), -1);
        QCOMPARE(source->itemData(0).toUInt(), 1u);
        rig.second->setEnabled(false); rig.notify(); QCOMPARE(source->count(), 0);
    }
    void gatewayRetainsDisabledSavedDestination() {
        Rig rig; GatewayWindow gateway(nullptr, rig.backend);
        QDomDocument saved;
        auto root = saved.createElement("gateway");
        auto rule = saved.createElement("rule");
        rule.setAttribute("rawid", "0x123"); rule.setAttribute("name", "Saved rule");
        rule.setAttribute("source", "Network: CAN0"); rule.setAttribute("dest", "Network: CAN1");
        root.appendChild(rule);
        QVERIFY(gateway.loadXML(rig.backend, root));
        auto *table = gateway.findChild<QTableWidget *>("tblRules"); QVERIFY(table);
        auto *destination = qobject_cast<QComboBox *>(table->cellWidget(0, 3)); QVERIFY(destination);
        QCOMPARE(destination->currentIndex(), -1);
        QDomDocument result; auto output = result.createElement("gateway");
        QVERIFY(gateway.saveXML(rig.backend, result, output));
        QCOMPARE(output.firstChildElement("rule").attribute("dest"), QString("Network: CAN1"));
        rig.second->setEnabled(true); rig.notify();
        QCOMPARE(destination->currentData().toUInt(), 1u);
    }
};
QTEST_MAIN(EnabledInterfacesTest)
#include "EnabledInterfacesTest.moc"
