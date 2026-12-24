#include "acquisition/SignalPath.h"

#include "acquisition/SignalGenerator.h"

#include <QThread>
#include <QtLogging>

#include <chrono>
#include <thread>

#include <sys/resource.h>
#include <unistd.h>

namespace scope {
namespace {

constexpr int kAcquisitionNice = 5; // yields to generation and drawing on one core

} // namespace

class SignalPath::GeneratorThread : public QThread
{
public:
    explicit GeneratorThread(SignalPath &path) : m_path(path)
    {
        setObjectName("SignalGen"); // also the name the operating system shows
        setStackSize(kWorkerStackSize);
    }

protected:
    void run() override
    {
        using Clock = std::chrono::steady_clock;
        constexpr std::chrono::nanoseconds kBlockTime{std::int64_t(kBlockSize) * 1'000'000'000
                                                      / kSampleRate};

        // Due times come from the start time, so a late block does not delay
        // the ones after it.
        Clock::time_point due = Clock::now();
        while (!m_path.m_stopGenerator.load(std::memory_order_relaxed)) {
            const Clock::time_point started = Clock::now();
            if (started - due > kBlockTime)
                m_path.m_lateness.add(started - due);

            if (m_path.m_generatorSettings.update())
                m_generator.apply(m_path.m_generatorSettings.value());

            if (m_path.m_buffers.hasRoomForBlock()) {
                m_generator.generateBlock(m_path.m_buffers.writePointers());
                m_path.m_buffers.publishBlock();
                m_path.m_blockReady.release();
                m_path.m_generationTime.add(Clock::now() - started);
            } else {
                m_generator.skipBlock();
                m_path.m_buffers.dropBlock();
            }
            m_path.m_elapsedBlocks.fetch_add(1, std::memory_order_relaxed);

            due += kBlockTime;
            std::this_thread::sleep_until(due);
        }
    }

private:
    SignalPath &m_path;
    SignalGenerator m_generator;
};

class SignalPath::AcquisitionThread : public QThread
{
public:
    explicit AcquisitionThread(SignalPath &path) : m_path(path)
    {
        setObjectName("Acquisition");
        setStackSize(kWorkerStackSize);
    }

protected:
    void run() override
    {
        // On Linux this applies to the calling thread only.
        if (setpriority(PRIO_PROCESS, id_t(gettid()), kAcquisitionNice) != 0)
            qWarning("Acquisition: could not lower the thread priority");

        while (true) {
            m_path.m_blockReady.acquire();
            // One pass handles every block that is ready.
            m_path.m_blockReady.tryAcquire(m_path.m_blockReady.available());
            if (m_path.m_stopAcquisition.load(std::memory_order_relaxed))
                return;
            if (m_path.m_acquisitionSettings.update())
                m_path.m_acquisition.configure(m_path.m_acquisitionSettings.value());
            const auto started = StageTimer::Clock::now();
            m_path.m_acquisition.process();
            m_path.m_searchTime.add(StageTimer::Clock::now() - started
                                    - m_path.m_processor.takeBusyTime());
        }
    }

private:
    SignalPath &m_path;
};

SignalPath::SignalPath()
    : m_acquisition(m_buffers, m_processor)
    , m_generatorThread(std::make_unique<GeneratorThread>(*this))
    , m_acquisitionThread(std::make_unique<AcquisitionThread>(*this))
{
}

SignalPath::~SignalPath()
{
    stop();
}

void SignalPath::start()
{
    m_acquisitionThread->start();
    m_generatorThread->start();
}

void SignalPath::stop()
{
    m_stopGenerator.store(true, std::memory_order_relaxed);
    m_generatorThread->wait();
    m_stopAcquisition.store(true, std::memory_order_relaxed);
    m_blockReady.release();
    m_acquisitionThread->wait();
}

} // namespace scope
