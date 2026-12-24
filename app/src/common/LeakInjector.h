#pragma once

#include <QElapsedTimer>
#include <QObject>
#include <QTimer>

namespace scope {

// Leaks memory on purpose at a known rate, to test the monitor. 1 KB is 1024 bytes.
class LeakInjector : public QObject
{
    Q_OBJECT

public:
    explicit LeakInjector(int kbPerMinute, QObject *parent = nullptr);

    void start();
    // Leaks whatever is due this long after the start. Called by the timer.
    void advanceTo(qint64 elapsedMs);
    qint64 leakedBytes() const { return m_leaked; }

private:
    const int m_kbPerMinute;
    qint64 m_leaked = 0;
    qint64 m_nextLogMs = 0;
    QElapsedTimer m_elapsed;
    QTimer m_timer;
};

} // namespace scope
