#include "acquisition/Acquisition.h"

namespace scope {

Acquisition::Acquisition(ChannelBuffers &buffers, RecordSink &sink)
    : m_buffers(buffers)
    , m_sink(sink)
{
    restart();
}

void Acquisition::configure(const AcquisitionSettings &settings)
{
    if (settings == m_settings)
        return;
    m_settings = settings;
    m_settings.timebaseIndex = std::min<std::uint8_t>(m_settings.timebaseIndex, kPresetCount - 1);
    m_settings.triggerSource = std::min<std::uint8_t>(m_settings.triggerSource, kChannels - 1);
    restart();
}

void Acquisition::restart()
{
    m_length = recordLength(m_settings.timebaseIndex);
    m_trigger.configure(m_settings.triggerLevel,
                        kHysteresisDivisions * m_settings.voltsPerDiv[m_settings.triggerSource],
                        m_settings.edge);
    m_collecting = false;
    m_searched = 0;
    setState(m_settings.running ? AcquisitionState::Armed : AcquisitionState::Stopped);
}

void Acquisition::process()
{
    const std::uint64_t end = m_tail + m_buffers.available();
    std::uint32_t breakIndex = 0;
    if (m_buffers.takeBreak(breakIndex))
        handleBreak(breakIndex, end);

    while (m_position < end) {
        switch (state()) {
        case AcquisitionState::Stopped:
            m_position = end;
            break;
        case AcquisitionState::Triggered:
            collect(end);
            break;
        case AcquisitionState::Armed:
        case AcquisitionState::Auto:
            search(end);
            break;
        }
    }
    releaseOldSamples();
}

void Acquisition::handleBreak(std::uint32_t breakIndex, std::uint64_t end)
{
    // The break can lie past the samples visible so far. Until it is reached,
    // canTriggerAt() and canFreeRunAt() reject every record.
    m_historyStart = m_tail + std::uint32_t(breakIndex - m_buffers.readIndex());
    m_position = std::max(m_position, std::min(m_historyStart, end));
    restart();
}

// Triggered: waits for the second half of the record, then for the hold-off.
void Acquisition::collect(std::uint64_t end)
{
    const std::uint64_t phaseEnd =
        m_triggerPosition + (m_collecting ? m_length / 2 : std::max(m_length, kMinHoldOff));
    const std::uint64_t stop = std::min(end, phaseEnd);

    // Edges are ignored here, but the hysteresis must follow the signal so that
    // the first edge after the hold-off is recognised.
    const RecordView samples = m_buffers.view(m_settings.triggerSource, toIndex(m_position),
                                              std::uint32_t(stop - m_position));
    for (std::size_t i = 0; i < samples.size(); ++i)
        m_trigger.feed(samples[i]);
    m_position = stop;

    if (m_position < phaseEnd)
        return;
    if (m_collecting) {
        m_collecting = false;
        publish(m_triggerPosition - m_length / 2, true);
    } else {
        m_searched = 0;
        setState(AcquisitionState::Armed);
    }
}

void Acquisition::search(std::uint64_t end)
{
    const std::uint32_t count = std::uint32_t(end - m_position);
    const RecordView samples = m_buffers.view(m_settings.triggerSource, toIndex(m_position), count);
    const bool autoMode = m_settings.mode == TriggerMode::Auto;

    for (std::uint32_t i = 0; i < count; ++i) {
        const std::uint64_t position = m_position++;
        if (m_trigger.feed(samples[i])) {
            // An edge that cannot be used yet still shows that the signal is
            // crossing the level, so it also holds off free-running.
            m_searched = 0;
            if (canTriggerAt(position)) {
                m_triggerPosition = position;
                m_collecting = true;
                setState(AcquisitionState::Triggered);
                return;
            }
            continue;
        }
        if (!autoMode)
            continue;
        if (m_searched < kAutoTimeout && ++m_searched < kAutoTimeout)
            continue;
        setState(AcquisitionState::Auto);
        if (canFreeRunAt(m_position))
            publish(m_position - m_length, false);
    }
}

bool Acquisition::canTriggerAt(std::uint64_t position) const
{
    const std::uint32_t before = m_length / 2;
    return position >= m_earliestTrigger && position >= m_historyStart + before
        && position >= m_recordEnd + before;
}

// Whether the newest samples before this position make a free-run record.
bool Acquisition::canFreeRunAt(std::uint64_t position) const
{
    return position >= m_historyStart + m_length && position >= m_recordEnd + m_length
        && position >= m_earliestFreeRun + m_length / 2;
}

void Acquisition::publish(std::uint64_t start, bool triggered)
{
    Record record;
    for (std::size_t c = 0; c < kChannels; ++c)
        record.channels[c] = m_buffers.view(c, toIndex(start), m_length);
    record.start = start;
    record.length = m_length;
    record.timebaseIndex = m_settings.timebaseIndex;
    record.triggered = triggered;
    m_sink.onRecord(record);
    m_acquisitions.fetch_add(1, std::memory_order_relaxed);

    m_recordEnd = start + m_length;
    m_earliestFreeRun = start + m_length / 2 + kMinHoldOff;
    if (triggered)
        m_earliestTrigger = m_earliestFreeRun;
}

void Acquisition::releaseOldSamples()
{
    // The kept history covers a record in progress: its start is at most half a
    // record, 500,000 samples, behind the position.
    if (m_position <= m_tail + kRetention)
        return;
    const std::uint64_t keepFrom = m_position - kRetention;
    m_buffers.release(std::uint32_t(keepFrom - m_tail));
    m_tail = keepFrom;
}

} // namespace scope
