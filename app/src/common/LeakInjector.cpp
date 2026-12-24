#include "common/LeakInjector.h"

#include "common/Log.h"

#include <sys/mman.h>
#include <unistd.h>

namespace scope {
namespace {

using namespace std::chrono_literals;
constexpr qint64 kLogIntervalMs = 10'000;

} // namespace

LeakInjector::LeakInjector(int kbPerMinute, QObject *parent)
    : QObject(parent)
    , m_kbPerMinute(kbPerMinute)
    , m_nextLogMs(kLogIntervalMs)
{
    m_timer.setInterval(1s);
    connect(&m_timer, &QTimer::timeout, this, [this] { advanceTo(m_elapsed.elapsed()); });
}

void LeakInjector::start()
{
    qCInfo(lcLeak, "leaking %d KB per minute on purpose", m_kbPerMinute);
    m_elapsed.start();
    m_timer.start();
}

void LeakInjector::advanceTo(qint64 elapsedMs)
{
    // Worked out from the total time, so late timers do not lower the rate.
    static const qint64 pageSize = ::sysconf(_SC_PAGESIZE);
    const qint64 due = qint64(m_kbPerMinute) * 1024 * elapsedMs / 60'000;
    const qint64 pages = (due - m_leaked) / pageSize;
    if (pages > 0) {
        // Straight from the kernel: malloc could reuse memory that the process
        // already holds, which would hide the start of the leak.
        const auto size = std::size_t(pages * pageSize);
        void *memory = ::mmap(nullptr, size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
        if (memory == MAP_FAILED) {
            qCCritical(lcLeak, "out of memory after leaking %lld KB", qlonglong(m_leaked / 1024));
            m_timer.stop();
            return;
        }
        // Memory counts as used only once it is written.
        for (std::size_t offset = 0; offset < size; offset += std::size_t(pageSize))
            static_cast<volatile char *>(memory)[offset] = 1;
        m_leaked += qint64(size); // and the address is forgotten
    }
    if (elapsedMs >= m_nextLogMs) {
        qCInfo(lcLeak, "leaked %lld KB in total after %lld s", qlonglong(m_leaked / 1024),
               qlonglong(elapsedMs / 1000));
        m_nextLogMs = (elapsedMs / kLogIntervalMs + 1) * kLogIntervalMs;
    }
}

} // namespace scope
