#include "acquisition/Acquisition.h"
#include "processing/RecordProcessor.h"

#include <QtTest>

#include <cmath>
#include <functional>

using namespace scope;
using State = AcquisitionState;

namespace {

struct Captured {
    std::uint64_t start = 0;
    std::uint32_t length = 0;
    bool triggered = false;
    bool consecutive = true; // judged from channel 2, which counts samples
    float beforeCentre = 0.0f;
    float centre = 0.0f;
    std::uint64_t firstSample = 0; // signal time, from channel 2
    std::uint64_t end() const { return start + length; }
    std::uint64_t middle() const { return start + length / 2; }
};

// Feeds a function of time to an Acquisition, block by block. Channel 1 carries
// the signal and channel 2 the sample number, which a float holds exactly up to
// 16 million.
class Bench : public RecordSink
{
public:
    using Signal = std::function<float(std::uint64_t)>;

    explicit Bench(Signal s, std::uint32_t startIndex = 0)
        : signal(std::move(s)), buffers(startIndex), acquisition(buffers, *this)
    {
    }

    void onRecord(const Record &record) override
    {
        const RecordView &a = record.channels[0];
        const RecordView &b = record.channels[1];
        Captured c;
        c.start = record.start;
        c.length = record.length;
        c.triggered = record.triggered;
        c.beforeCentre = a[record.length / 2 - 1];
        c.centre = a[record.length / 2];
        c.firstSample = std::uint64_t(b[0]);
        for (std::uint32_t i = 1; i < record.length; ++i)
            c.consecutive = c.consecutive && b[i] == b[i - 1] + 1.0f;
        records.append(c);
    }

    void write()
    {
        if (buffers.hasRoomForBlock()) {
            const auto out = buffers.writePointers();
            for (std::uint32_t i = 0; i < kBlockSize; ++i) {
                out[0][i] = signal(time + i);
                out[1][i] = float(time + i);
            }
            buffers.publishBlock();
        } else {
            buffers.dropBlock();
        }
        time += kBlockSize;
    }
    void run(std::uint64_t samples)
    {
        const std::uint64_t until = time + samples;
        while (time < until) {
            write();
            acquisition.process();
        }
    }
    // Runs until the state is reached; false if it is not within the limit.
    bool runUntil(State state, std::uint64_t limit = 3'000'000)
    {
        const std::uint64_t until = time + limit;
        while (acquisition.state() != state && time < until)
            run(kBlockSize);
        return acquisition.state() == state;
    }
    void configure(const AcquisitionSettings &s) { acquisition.configure(s); }

    Signal signal;
    ChannelBuffers buffers;
    Acquisition acquisition;
    std::uint64_t time = 0;
    QList<Captured> records;
};

Bench::Signal square(std::uint32_t period)
{
    return [period](std::uint64_t n) { return n % period < period / 2 ? -1.0f : 1.0f; };
}
float flat(std::uint64_t)
{
    return 0.0f;
}
// -1 before the given sample, then +1.
Bench::Signal step(std::uint64_t at)
{
    return [at](std::uint64_t n) { return n < at ? -1.0f : 1.0f; };
}

AcquisitionSettings settings(std::uint8_t timebase, TriggerMode mode = TriggerMode::Normal)
{
    AcquisitionSettings s;
    s.timebaseIndex = timebase;
    s.mode = mode;
    return s;
}

} // namespace

class AcquisitionTest : public QObject
{
    Q_OBJECT

private slots:
    void triggerIsAtTheCentre_data()
    {
        QTest::addColumn<TriggerEdge>("edge");
        QTest::newRow("rising") << TriggerEdge::Rising;
        QTest::newRow("falling") << TriggerEdge::Falling;
    }
    void triggerIsAtTheCentre()
    {
        QFETCH(TriggerEdge, edge);
        Bench bench([](std::uint64_t n) { return float(std::sin(2 * M_PI * double(n % 1000) / 1000)); });
        auto s = settings(6);
        s.edge = edge;
        s.triggerLevel = 0.5f;
        bench.configure(s);
        bench.run(200'000);
        QVERIFY(bench.records.size() > 5);
        for (const Captured &r : std::as_const(bench.records)) {
            QVERIFY(r.triggered && r.consecutive);
            if (edge == TriggerEdge::Rising)
                QVERIFY(r.beforeCentre < 0.5f && r.centre >= 0.5f);
            else
                QVERIFY(r.beforeCentre > 0.5f && r.centre <= 0.5f);
        }
    }

    void everyTimebase_data()
    {
        QTest::addColumn<int>("timebase");
        for (std::size_t i = 0; i < kPresetCount; ++i)
            QTest::addRow("%u us/div", kTimebaseMicroseconds[i]) << int(i);
    }
    void everyTimebase()
    {
        // Record length, hold-off and no overlap, on a 100 kHz signal.
        QFETCH(int, timebase);
        const std::uint32_t length = recordLength(timebase);
        Bench bench(square(10));
        bench.configure(settings(std::uint8_t(timebase)));
        bench.run(std::max(400'000u, 4 * length));
        QVERIFY(bench.records.size() >= 3);
        const std::uint64_t spacing = std::max(length, kMinHoldOff);
        for (qsizetype i = 0; i < bench.records.size(); ++i) {
            const Captured &r = bench.records[i];
            QCOMPARE(r.length, length);
            QVERIFY(r.triggered && r.consecutive);
            if (i == 0)
                continue;
            const Captured &p = bench.records[i - 1];
            QVERIFY(r.start >= p.end());
            QVERIFY(r.middle() - p.middle() >= spacing);
            QVERIFY(r.middle() - p.middle() < spacing + 10); // the very next edge
        }
        QCOMPARE(bench.acquisition.acquisitions(), std::uint32_t(bench.records.size()));
    }

    void normalModeWaitsForever()
    {
        Bench bench(flat);
        bench.configure(settings(0));
        bench.run(5'000'000);
        QVERIFY(bench.records.isEmpty());
        QCOMPARE(bench.acquisition.state(), State::Armed);
    }

    void autoModeFreeRuns()
    {
        Bench bench(flat);
        bench.configure(settings(0, TriggerMode::Auto));
        bench.run(24 * kBlockSize); // 98,304 samples
        QCOMPARE(bench.acquisition.state(), State::Armed);
        QVERIFY(bench.records.isEmpty());
        bench.run(kBlockSize);
        QCOMPARE(bench.acquisition.state(), State::Auto);
        QCOMPARE(bench.records.size(), 1);
        QCOMPARE(bench.records[0].end(), std::uint64_t(kAutoTimeout));
        QVERIFY(!bench.records[0].triggered);

        bench.run(1'000'000);
        QVERIFY(bench.records.size() >= 59 && bench.records.size() <= 62); // about 60 per second
        for (qsizetype i = 1; i < bench.records.size(); ++i)
            QCOMPARE(bench.records[i].middle() - bench.records[i - 1].middle(), std::uint64_t(kMinHoldOff));
    }

    void autoTimeoutLimit_data()
    {
        QTest::addColumn<quint64>("edgeAt");
        QTest::addColumn<bool>("triggers");
        QTest::newRow("on the 100,000th sample") << quint64(99'999) << true;
        QTest::newRow("one sample later") << quint64(100'000) << false;
    }
    void autoTimeoutLimit()
    {
        QFETCH(quint64, edgeAt);
        QFETCH(bool, triggers);
        Bench bench(step(edgeAt));
        bench.configure(settings(0, TriggerMode::Auto));
        bench.run(110'000);
        QVERIFY(!bench.records.isEmpty());
        QCOMPARE(bench.records[0].triggered, triggers);
        if (triggers)
            QCOMPARE(bench.records[0].middle(), edgeAt);
    }

    void autoReturnsToTrigger_data()
    {
        QTest::addColumn<int>("timebase");
        QTest::addColumn<quint32>("period");
        // Records as long as the period could stay out of step with the edges.
        QTest::newRow("10 Hz, 10 us/div") << 0 << 100'000u;
        QTest::newRow("10 Hz, 10 ms/div") << 9 << 100'000u;
        QTest::newRow("20 Hz, 5 ms/div") << 8 << 50'000u;
        QTest::newRow("1 kHz, 10 us/div") << 0 << 1'000u;
        QTest::newRow("1 kHz, 100 ms/div") << 12 << 1'000u;
    }
    void autoReturnsToTrigger()
    {
        QFETCH(int, timebase);
        QFETCH(quint32, period);
        const std::uint64_t signalStart = 2'345'678;
        const auto wave = square(period);
        Bench bench([&](std::uint64_t n) { return n < signalStart ? -1.0f : wave(n - signalStart); });
        bench.configure(settings(std::uint8_t(timebase), TriggerMode::Auto));
        bench.run(signalStart - 2 * kBlockSize); // whole blocks, still before the signal
        QCOMPARE(bench.acquisition.state(), State::Auto);
        QVERIFY(!bench.records.isEmpty() && !bench.records.last().triggered);

        bench.run(2 * recordLength(timebase) + 300'000);
        qsizetype first = 0;
        while (first < bench.records.size() && !bench.records[first].triggered)
            ++first;
        QVERIFY(first < bench.records.size());
        for (qsizetype i = 0; i < bench.records.size(); ++i) {
            const Captured &r = bench.records[i];
            QVERIFY(r.consecutive);
            QCOMPARE(r.triggered, i >= first); // no way back while edges keep coming
            if (r.triggered)
                QVERIFY(r.beforeCentre < 0.0f && r.centre > 0.0f);
            if (i > 0)
                QVERIFY(r.start >= bench.records[i - 1].end());
        }
    }

    void spikeCanBeTriggeredOn()
    {
        // 10 us/div with one spike per second: the way to see a glitch there.
        Bench bench([](std::uint64_t n) {
            return n % 1'000'000 == 500'000 ? 3.0f : float(std::sin(2 * M_PI * double(n % 1000) / 1000));
        });
        auto s = settings(0);
        s.triggerLevel = 2.0f;
        bench.configure(s);
        bench.run(3'000'000);
        QCOMPARE(bench.records.size(), 3);
        for (int i = 0; i < 3; ++i) {
            QCOMPARE(bench.records[i].centre, 3.0f);
            QCOMPARE(bench.records[i].middle(), std::uint64_t(i) * 1'000'000 + 500'000);
        }
    }

    void stopAndRun()
    {
        Bench bench(square(1000));
        auto s = settings(12); // 1 s records
        bench.configure(s);
        QVERIFY(bench.runUntil(State::Triggered));
        QVERIFY(bench.records.isEmpty()); // still collecting

        s.running = false;
        bench.configure(s);
        QCOMPARE(bench.acquisition.state(), State::Stopped);
        bench.run(2'000'000);
        QVERIFY(bench.records.isEmpty()); // the partial record was dropped
        QCOMPARE(bench.acquisition.state(), State::Stopped);
        QCOMPARE(bench.buffers.droppedBlocks(), 0u); // samples are still consumed

        s.running = true;
        bench.configure(s);
        QCOMPARE(bench.acquisition.state(), State::Armed);
        bench.run(1'100'000);
        QCOMPARE(bench.records.size(), 1);
        QVERIFY(bench.records[0].consecutive);
    }

    void stopFromAutoAndArmed()
    {
        Bench bench(flat);
        auto s = settings(6, TriggerMode::Auto);
        bench.configure(s);
        QCOMPARE(bench.acquisition.state(), State::Armed);
        s.running = false;
        bench.configure(s);
        QCOMPARE(bench.acquisition.state(), State::Stopped);
        s.running = true;
        bench.configure(s);
        QVERIFY(bench.runUntil(State::Auto));
        s.running = false;
        bench.configure(s);
        QCOMPARE(bench.acquisition.state(), State::Stopped);
    }

    void normalModeEndsFreeRun()
    {
        Bench bench(flat);
        bench.configure(settings(6, TriggerMode::Auto));
        QVERIFY(bench.runUntil(State::Auto));
        bench.configure(settings(6, TriggerMode::Normal));
        QCOMPARE(bench.acquisition.state(), State::Armed);
        const auto count = bench.records.size();
        bench.run(1'000'000);
        QCOMPARE(bench.records.size(), count);
    }

    void settingsChangeRestarts()
    {
        Bench bench(square(1000));
        bench.configure(settings(12));
        QVERIFY(bench.runUntil(State::Triggered));
        bench.configure(settings(6));
        QCOMPARE(bench.acquisition.state(), State::Armed);
        // The dropped 1 s record must not hold off the new, shorter ones.
        bench.run(20'000);
        QVERIFY(!bench.records.isEmpty());
        for (const Captured &r : std::as_const(bench.records))
            QCOMPARE(r.length, recordLength(6));

        // The same settings again must not disturb a record in progress.
        bench.configure(settings(12));
        QVERIFY(bench.runUntil(State::Triggered));
        bench.configure(settings(12));
        QCOMPARE(bench.acquisition.state(), State::Triggered);
    }

    void sourceAndHysteresisFollowSettings()
    {
        // 0.3 V steps: seen at 1 V/div (hysteresis 0.1 V), ignored at 5 V/div (0.5 V).
        Bench bench([](std::uint64_t n) { return n % 1000 < 500 ? -0.15f : 0.15f; });
        auto s = settings(6);
        bench.configure(s);
        bench.run(100'000);
        QVERIFY(!bench.records.isEmpty());
        s.voltsPerDiv[0] = 5.0f;
        bench.configure(s);
        const auto count = bench.records.size();
        bench.run(100'000);
        QCOMPARE(bench.records.size(), count);

        // Channel 2 is a ramp, so it crosses a level once.
        s.triggerSource = 1;
        s.triggerLevel = 400'000.0f;
        bench.configure(s);
        bench.run(300'000);
        QCOMPARE(bench.records.size(), count + 1);
        QCOMPARE(bench.records.last().middle(), std::uint64_t(400'000));
    }

    void noRecordSpansABreak()
    {
        Bench bench(square(1000));
        bench.configure(settings(9)); // 100,000-sample records
        bench.run(500'000);
        for (int gap = 0; gap < 3; ++gap) {
            // Acquisition stalls until the ring overflows.
            const std::uint32_t dropped = bench.buffers.droppedBlocks();
            while (bench.buffers.droppedBlocks() < dropped + 7)
                bench.write();
            bench.acquisition.process();
            bench.run(1'000'000);
        }
        QCOMPARE(bench.buffers.droppedBlocks(), 21u);
        QVERIFY(bench.records.size() > 20);
        std::uint64_t lastShift = 0;
        int shifts = 0;
        for (const Captured &r : std::as_const(bench.records)) {
            QVERIFY(r.consecutive);
            QVERIFY(r.beforeCentre < 0.0f && r.centre > 0.0f);
            const std::uint64_t shift = r.firstSample - r.start; // samples lost so far
            shifts += shift != lastShift;
            lastShift = shift;
        }
        QCOMPARE(shifts, 3); // records continued after every break
        QCOMPARE(lastShift, std::uint64_t(21 * kBlockSize));
    }

    void longRecordsAcrossWraps()
    {
        // Crosses the end of the storage and 2^32 at the slowest timebase.
        Bench bench(square(1000), 0u - 300 * kBlockSize);
        bench.configure(settings(12));
        bench.run(8'000'000);
        QVERIFY(bench.records.size() >= 7);
        for (const Captured &r : std::as_const(bench.records)) {
            QCOMPARE(r.length, kMaxRecord);
            QVERIFY(r.consecutive && r.triggered);
            QCOMPARE(r.firstSample, r.start);
        }
        QCOMPARE(bench.buffers.droppedBlocks(), 0u);
    }

    void processorLimitsMeasurementRate()
    {
        ChannelBuffers buffers;
        RecordProcessor processor;
        Acquisition acquisition(buffers, processor);
        acquisition.configure(settings(3)); // 1,000-sample records, about 60 per second
        const auto wave = square(100);
        std::uint64_t time = 0;
        int frames = 0;
        QList<std::uint64_t> measuredAt;
        while (time < 2'000'000) {
            const auto out = buffers.writePointers();
            for (std::uint32_t i = 0; i < kBlockSize; ++i)
                out[0][i] = out[1][i] = wave(time + i);
            buffers.publishBlock();
            time += kBlockSize;
            acquisition.process();
            if (processor.frames.update()) {
                ++frames;
                QCOMPARE(processor.frames.value().pointCount, 1000u);
                QVERIFY(!processor.frames.value().columnPairs);
                QVERIFY(processor.frames.value().triggered);
            }
            if (processor.measurements.update()) {
                measuredAt << time;
                for (const auto &m : processor.measurements.value().channels) {
                    QVERIFY(m.valid);
                    QCOMPARE(m.vpp, 2.0f);
                    QCOMPARE(m.frequency, 10'000.0f);
                }
            }
        }
        QVERIFY(frames > 100);
        QVERIFY(measuredAt.size() >= 9 && measuredAt.size() <= 10);
        for (qsizetype i = 1; i < measuredAt.size(); ++i)
            QVERIFY(measuredAt[i] - measuredAt[i - 1] >= kMeasurementInterval - kBlockSize);
    }
};

QTEST_GUILESS_MAIN(AcquisitionTest)
#include "tst_acquisition.moc"
