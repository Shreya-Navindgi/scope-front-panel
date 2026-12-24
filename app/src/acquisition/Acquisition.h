#pragma once

#include "acquisition/ChannelBuffers.h"
#include "acquisition/EdgeTrigger.h"

namespace scope {

enum class AcquisitionState : std::uint8_t { Stopped, Armed, Triggered, Auto };

// One screen of consecutive samples, still inside the ring buffers.
struct Record {
    std::array<RecordView, kChannels> channels;
    std::uint64_t start = 0; // position of the first sample
    std::uint32_t length = 0;
    std::uint8_t timebaseIndex = 0;
    bool triggered = false; // true: the trigger sample is at length / 2
};

class RecordSink
{
public:
    virtual ~RecordSink() = default;
    // The record's samples may be overwritten once this returns.
    virtual void onRecord(const Record &record) = 0;
};

// Trigger, record capture and the acquisition state machine. Has no thread or
// clock of its own: time is counted in samples.
//
// Positions are 64-bit because in Normal mode the previous record can be more
// than 2^31 samples old, where 32-bit index comparisons stop working.
class Acquisition
{
public:
    Acquisition(ChannelBuffers &buffers, RecordSink &sink);

    // Any change drops a partial record and restarts the search.
    void configure(const AcquisitionSettings &settings);

    // Handles all available samples, then releases those no longer needed.
    void process();

    // Any thread.
    AcquisitionState state() const { return m_state.load(std::memory_order_relaxed); }
    std::uint32_t acquisitions() const { return m_acquisitions.load(std::memory_order_relaxed); }

private:
    void restart();
    void handleBreak(std::uint32_t breakIndex, std::uint64_t end);
    void collect(std::uint64_t end);
    void search(std::uint64_t end);
    bool canTriggerAt(std::uint64_t position) const;
    bool canFreeRunAt(std::uint64_t position) const;
    void publish(std::uint64_t start, bool triggered);
    void releaseOldSamples();
    void setState(AcquisitionState state) { m_state.store(state, std::memory_order_relaxed); }
    std::uint32_t toIndex(std::uint64_t position) const
    {
        return m_buffers.readIndex() + std::uint32_t(position - m_tail);
    }

    ChannelBuffers &m_buffers;
    RecordSink &m_sink;
    AcquisitionSettings m_settings;
    EdgeTrigger m_trigger;
    std::uint32_t m_length = 0; // samples per record

    std::uint64_t m_tail = 0;         // oldest unreleased sample
    std::uint64_t m_position = 0;     // next sample to examine
    std::uint64_t m_historyStart = 0; // no break between here and m_position
    std::uint32_t m_searched = 0;     // samples since the last edge or restart

    std::uint64_t m_triggerPosition = 0;
    bool m_collecting = false;        // triggered, second half still arriving

    // Set only when a record is published, so a dropped one leaves no hold-off.
    std::uint64_t m_recordEnd = 0;       // end of the last record
    std::uint64_t m_earliestTrigger = 0; // one frame after the last trigger
    std::uint64_t m_earliestFreeRun = 0; // the same for the centre of a free-run record

    std::atomic<AcquisitionState> m_state{AcquisitionState::Armed};
    std::atomic<std::uint32_t> m_acquisitions{0};
};

} // namespace scope
