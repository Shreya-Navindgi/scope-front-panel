#include "view/FrontPanel.h"

#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickItem>
#include <QQuickWindow>
#include <QSignalSpy>
#include <QtTest>

using namespace scope;

// Loads the real screen and operates it with the mouse. Runs without a display:
// everything except the waveform itself is drawn in software.
class FrontPanelTest : public QObject
{
    Q_OBJECT

    std::unique_ptr<FrontPanel> m_panel;
    std::unique_ptr<QQmlApplicationEngine> m_engine;
    QQuickWindow *m_window = nullptr;

    QQuickItem *find(const QString &name, QQuickItem *from = nullptr) const
    {
        const auto children = (from ? from : m_window->contentItem())->childItems();
        for (QQuickItem *child : children) {
            if (child->objectName() == name)
                return child;
            if (QQuickItem *found = find(name, child))
                return found;
        }
        return nullptr;
    }

    void tap(const QString &name)
    {
        QQuickItem *item = find(name);
        QVERIFY2(item, qPrintable("no item " + name));
        QVERIFY2(item->isVisible(), qPrintable(name + " is hidden"));
        QVERIFY2(item->width() >= 40 && item->height() >= 40, qPrintable(name + " is too small"));
        const QRectF area = item->mapRectToScene(QRectF(0, 0, item->width(), item->height()));
        QVERIFY2(QRectF(0, 0, 800, 480).contains(area), qPrintable(name + " leaves the window"));
        QTest::mouseClick(m_window, Qt::LeftButton, {}, area.center().toPoint());
    }
    QString popup() const { return m_window->property("openPopup").toString(); }

private slots:
    void init()
    {
        QTest::failOnWarning(QRegularExpression(".")); // includes QML warnings
        m_panel = std::make_unique<FrontPanel>(false);
        m_engine = std::make_unique<QQmlApplicationEngine>();
        m_engine->setInitialProperties({{"panel", QVariant::fromValue(m_panel.get())}});
        m_engine->loadFromModule("ScopePanel", "Main");
        QVERIFY(!m_engine->rootObjects().isEmpty());
        m_window = qobject_cast<QQuickWindow *>(m_engine->rootObjects().constFirst());
        QVERIFY(m_window);
        m_panel->setWindow(m_window);
        m_panel->start();
        m_window->show();
        QVERIFY(QTest::qWaitForWindowExposed(m_window));
    }
    void cleanup()
    {
        m_engine.reset(); // the window goes before the data it shows
        m_panel.reset();
    }

    void windowIsFixed()
    {
        QCOMPARE(m_window->size(), QSize(800, 480));
        QCOMPARE(m_window->minimumSize(), QSize(800, 480));
        QCOMPARE(m_window->maximumSize(), QSize(800, 480));
    }

    void stripChangesSettings()
    {
        SettingsModel &s = *m_panel->settings();
        tap("timebaseUp");
        QCOMPARE(s.timebaseText(), "2 ms/div");
        tap("timebaseDown");
        QCOMPARE(s.timebaseText(), "1 ms/div");
        tap("volts1Up");
        QCOMPARE(s.channel1()->voltsPerDivText(), "2 V/div");
        tap("volts2Down");
        QCOMPARE(s.channel2()->voltsPerDivText(), "500 mV/div");
        tap("triggerUp");
        QCOMPARE(s.triggerLevel(), 0.2);
        tap("triggerDown");
        tap("triggerDown");
        QCOMPARE(s.triggerLevel(), -0.2);
        tap("runStop");
        QVERIFY(!s.running());
        tap("runStop");
        QVERIFY(s.running());
    }

    void channelPopups()
    {
        for (int n : {1, 2}) {
            SettingsModel &s = *m_panel->settings();
            ChannelSettings &c = n == 1 ? *s.channel1() : *s.channel2();
            const QString name = QString("channel%1").arg(n);
            tap(QString("volts%1Label").arg(n));
            QCOMPARE(popup(), name);
            tap(name + "Enabled0");
            QVERIFY(!c.enabled());
            QVERIFY(!find(QString("readout%1").arg(n))->isVisible());
            tap(name + "Enabled1");
            QVERIFY(c.enabled());
            for (int type : {2, 0, 1}) {
                tap(name + "Type" + QString::number(type));
                QCOMPARE(c.signalType(), type);
            }
            tap(name + "FrequencyUp");
            QCOMPARE(c.frequencyText(), "2 kHz");
            tap(name + "FrequencyDown");
            QCOMPARE(c.frequencyText(), "1 kHz");
            const int amplitude = c.amplitudeIndex();
            tap(name + "AmplitudeDown");
            QCOMPARE(c.amplitudeIndex(), amplitude - 1);
            tap(name + "AmplitudeUp");
            QCOMPARE(c.amplitudeIndex(), amplitude);
        }
    }

    void triggerPopup()
    {
        SettingsModel &s = *m_panel->settings();
        tap("triggerLabel");
        QCOMPARE(popup(), "trigger");
        tap("triggerSource1");
        QCOMPARE(s.triggerSource(), 1);
        tap("triggerEdge1");
        QVERIFY(s.triggerFalling());
        tap("triggerMode1");
        QVERIFY(s.triggerNormal());
        tap("triggerSource0");
        tap("triggerEdge0");
        tap("triggerMode0");
        QVERIFY(s.triggerSource() == 0 && !s.triggerFalling() && !s.triggerNormal());
    }

    void popupCloses()
    {
        tap("triggerLabel");
        const int revision = m_panel->settings()->revision();
        QTest::mouseClick(m_window, Qt::LeftButton, {}, QPoint(500, 370)); // between buttons
        QCOMPARE(popup(), "trigger");
        QTest::mouseClick(m_window, Qt::LeftButton, {}, QPoint(200, 100));
        QCOMPARE(popup(), "");
        QCOMPARE(m_panel->settings()->revision(), revision);
    }

    void holdingRepeats()
    {
        SettingsModel &s = *m_panel->settings();
        QQuickItem *button = find("triggerUp");
        const QPoint at = button->mapToScene(QPointF(20, 20)).toPoint();
        QTest::mousePress(m_window, Qt::LeftButton, {}, at);
        QTRY_VERIFY_WITH_TIMEOUT(s.triggerLevel() > 0.35, 3000);
        QTest::mouseRelease(m_window, Qt::LeftButton, {}, at);
        const double level = s.triggerLevel();
        QTest::qWait(250);
        QCOMPARE(s.triggerLevel(), level); // releasing neither clicks nor continues
    }

    void readouts()
    {
        Readouts &r = *m_panel->readouts();
        QCOMPARE(r.channel1().vpp, "---"); // nothing measured yet
        QSignalSpy updates(&r, &Readouts::measurementsChanged);
        QTRY_COMPARE_WITH_TIMEOUT(r.channel1().vpp, "2.00 V", 3000);
        QCOMPARE(r.channel1().vrms, "707 mV");
        QCOMPARE(r.channel1().frequency, "1.000 kHz");
        QCOMPARE(r.channel2().vpp, "4.00 V");
        QCOMPARE(r.channel2().vrms, "2.00 V");

        updates.clear();
        QTest::qWait(1000);
        QVERIFY2(updates.count() >= 2 && updates.count() <= 5,
                 qPrintable(QString::number(updates.count())));
        QTRY_VERIFY_WITH_TIMEOUT(r.frameRate().endsWith(" fps"), 3000);
        QVERIFY(r.frameRate() != "0 fps");

        // Stop keeps the measurements and removes the frame rate.
        m_panel->settings()->setRunning(false);
        QCOMPARE(r.frameRate(), "");
        QTest::qWait(400);
        updates.clear();
        QTest::qWait(400);
        QCOMPARE(updates.count(), 0);
        QCOMPARE(r.channel1().vpp, "2.00 V");

        // 100 samples hold a tenth of a 1 kHz period.
        m_panel->settings()->setRunning(true);
        m_panel->settings()->setTimebaseIndex(0);
        QTRY_COMPARE_WITH_TIMEOUT(r.channel1().vpp, "---", 3000);
        QVERIFY(r.channel1().vrms == "---" && r.channel1().frequency == "---");
        QCOMPARE(r.channel2().vpp, "---");
    }

    void noFramesWhileStopped()
    {
        QSignalSpy frames(m_window, &QQuickWindow::frameSwapped);
        QTRY_VERIFY_WITH_TIMEOUT(frames.count() > 10, 3000);
        m_panel->settings()->setRunning(false);
        QTest::qWait(500);
        frames.clear();
        QTest::qWait(500);
        QCOMPARE(frames.count(), 0);
        m_panel->settings()->setRunning(true);
        QTRY_VERIFY_WITH_TIMEOUT(frames.count() > 10, 3000);
    }
};

int main(int argc, char *argv[])
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QQuickWindow::setGraphicsApi(QSGRendererInterface::Software);
    QGuiApplication app(argc, argv);
    FrontPanelTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_frontpanel.moc"
