#pragma once

#include "acquisition/Acquisition.h"
#include "common/LatestValue.h"
#include "processing/RecordProcessor.h"

#include <QSemaphore>

#include <memory>

namespace scope {

// Owns the sample buffers and the two worker threads, SignalGen and
// Acquisition. Create, use and destroy it from one thread (the GUI thread).
class SignalPath
{
public:
    static constexpr std::uint32_t kWorkerStackSize = 256 * 1024; // bytes

    SignalPath();
    ~SignalPath();
    SignalPath(const SignalPath &) = delete;
    SignalPath &operator=(const SignalPath &) = delete;

    void start(); // once
    void stop();  // returns when both threads have finished

    // Settings take effect at the next 4.096 ms block.
    void setGenerator(const GeneratorSettings &settings) { m_generatorSettings.write(settings); }
    void setAcquisition(const AcquisitionSettings &settings) { m_acquisitionSettings.write(settings); }

    // Results. Each has a single reader thread.
    LatestValue<DisplayFrame> &frames() { return m_processor.frames; }
    LatestValue<MeasurementSet> &measurements() { return m_processor.measurements; }

    // Counters, readable from any thread.
    AcquisitionState state() const { return m_acquisition.state(); }
    std::uint32_t acquisitions() const { return m_acquisition.acquisitions(); }
    std::uint32_t droppedBlocks() const { return m_buffers.droppedBlocks(); }
    std::uint32_t elapsedBlocks() const { return m_elapsedBlocks.load(std::memory_order_relaxed); }
    const float *storage(std::size_t channel) const { return m_buffers.storage(channel); }

    // Timings, each with a single reader thread.
    StageTimer &generationTime() { return m_generationTime; }
    StageTimer &searchTime() { return m_searchTime; } // without decimation and measurement
    StageTimer &decimationTime() { return m_processor.decimationTime; }
    StageTimer &measurementTime() { return m_processor.measurementTime; }
    // How late each block was that started more than one block behind real time.
    StageTimer &lateness() { return m_lateness; }
    RecordProcessor::Sizes lastDecimation() const { return m_processor.lastSizes(); }

private:
    class GeneratorThread;
    class AcquisitionThread;

    ChannelBuffers m_buffers;
    RecordProcessor m_processor;
    Acquisition m_acquisition;
    LatestValue<GeneratorSettings> m_generatorSettings;
    LatestValue<AcquisitionSettings> m_acquisitionSettings;
    QSemaphore m_blockReady; // wakes the acquisition thread; carries no data
    std::atomic<std::uint32_t> m_elapsedBlocks{0}; // generated or dropped
    StageTimer m_generationTime;
    StageTimer m_searchTime;
    StageTimer m_lateness;
    std::atomic<bool> m_stopGenerator{false};
    std::atomic<bool> m_stopAcquisition{false};
    std::unique_ptr<GeneratorThread> m_generatorThread;
    std::unique_ptr<AcquisitionThread> m_acquisitionThread;
};

} // namespace scope
