#include "acquisition/ChannelBuffers.h"

#include <QtTest>

#include <thread>

namespace scope {

// Friend of ChannelBuffers, so it can fill a single channel.
class RingBufferTest : public QObject
{
    Q_OBJECT

private:
    static void writeBlock(RingBuffer &ring, std::uint32_t &next)
    {
        float *out = ring.writePointer();
        for (std::uint32_t i = 0; i < kBlockSize; ++i)
            out[i] = value(next++);
        ring.publishBlock();
    }
    // Exact as a float, and does not repeat within a ring's length.
    static float value(std::uint32_t n) { return float(n % 16'000'000u); }

    static bool holds(const RecordView &view, std::uint32_t from)
    {
        for (std::size_t i = 0; i < view.size(); ++i) {
            if (view[i] != value(from + std::uint32_t(i)))
                return false;
        }
        return true;
    }

    static void writeBoth(ChannelBuffers &buffers)
    {
        QVERIFY(buffers.hasRoomForBlock());
        buffers.publishBlock();
    }

private slots:
    void emptyAndFull_data()
    {
        QTest::addColumn<quint32>("start");
        QTest::newRow("from zero") << 0u;
        QTest::newRow("across 2^32") << 0u - 3 * kBlockSize;
    }
    void emptyAndFull()
    {
        QFETCH(quint32, start);
        RingBuffer ring(start);
        QCOMPARE(ring.available(), 0u);
        QCOMPARE(ring.freeSpace(), kRingCapacity);

        std::uint32_t next = 0;
        for (std::uint32_t b = 0; b < kRingCapacity / kBlockSize; ++b) {
            QVERIFY(ring.freeSpace() >= kBlockSize);
            writeBlock(ring, next);
        }
        QCOMPARE(ring.available(), kRingCapacity);
        QCOMPARE(ring.freeSpace(), 0u);
        QVERIFY(holds(ring.view(ring.readIndex(), kRingCapacity), 0));

        ring.release(kRingCapacity);
        QCOMPARE(ring.available(), 0u);
        QCOMPARE(ring.freeSpace(), kRingCapacity);
    }

    void wraparound_data()
    {
        QTest::addColumn<quint32>("start");
        QTest::newRow("storage wrap") << 0u;
        QTest::newRow("index wrap at 2^32") << 0u - 5 * kBlockSize;
    }
    void wraparound()
    {
        QFETCH(quint32, start);
        RingBuffer ring(start);
        const float *storage = ring.storage();
        // An odd release size makes reads cross the end of the storage.
        const std::uint32_t chunk = 10'007;
        std::uint32_t written = 0;
        std::uint32_t read = 0;
        while (read < 3 * kRingCapacity) {
            while (ring.freeSpace() >= kBlockSize)
                writeBlock(ring, written);
            QCOMPARE(ring.available(), written - read);
            while (ring.available() >= chunk) {
                QVERIFY(holds(ring.view(ring.readIndex(), chunk), read));
                ring.release(chunk);
                read += chunk;
            }
        }
        QVERIFY(ring.storage() == storage);
    }

    void twoThreads()
    {
        RingBuffer ring(0u - 100 * kBlockSize); // also crosses 2^32
        constexpr std::uint32_t kTotal = 4 * kRingCapacity;

        std::thread producer([&ring] {
            std::uint32_t next = 0;
            while (next < kTotal) {
                if (ring.freeSpace() >= kBlockSize)
                    writeBlock(ring, next);
                else
                    std::this_thread::yield();
            }
        });
        std::uint32_t read = 0;
        bool intact = true;
        while (read < kTotal) {
            const std::uint32_t count = ring.available();
            if (count == 0) {
                std::this_thread::yield();
                continue;
            }
            intact = holds(ring.view(ring.readIndex(), count), read) && intact;
            ring.release(count);
            read += count;
        }
        producer.join();
        QVERIFY(intact);
        QCOMPARE(ring.available(), 0u);
    }

    void twoThreadsShortLaps()
    {
        // One sample per block. Every slot is reused after only a few hundred
        // accesses, which ThreadSanitizer still remembers. It forgets a full
        // lap of the ring, so it cannot check in twoThreads() that the producer
        // waits for the consumer to finish reading.
        RingBuffer ring;
        constexpr std::uint32_t kBlocks = 20 * (kRingCapacity / kBlockSize);

        std::thread producer([&ring] {
            for (std::uint32_t block = 0; block < kBlocks; ++block) {
                while (ring.freeSpace() < kBlockSize)
                    std::this_thread::yield();
                *ring.writePointer() = value(block);
                ring.publishBlock();
            }
        });
        std::uint32_t wrong = 0;
        for (std::uint32_t block = 0; block < kBlocks; ++block) {
            while (ring.available() < kBlockSize)
                std::this_thread::yield();
            wrong += ring.view(ring.readIndex(), 1)[0] != value(block);
            ring.release(kBlockSize);
        }
        producer.join();
        QCOMPARE(wrong, 0u);
    }

    void dropAffectsBothChannels()
    {
        ChannelBuffers buffers;
        // Fill channel 1 only.
        std::uint32_t next = 0;
        while (buffers.m_rings[0].freeSpace() >= kBlockSize)
            writeBlock(buffers.m_rings[0], next);
        QVERIFY(!buffers.hasRoomForBlock());

        buffers.dropBlock();
        QCOMPARE(buffers.droppedBlocks(), 1u);
        QCOMPARE(buffers.m_rings[1].available(), 0u);
        QCOMPARE(buffers.available(), 0u); // the smaller of the two
    }

    void breakPosition()
    {
        ChannelBuffers buffers(0u - 2 * kBlockSize);
        std::uint32_t index = 0;
        const std::uint32_t start = buffers.readIndex();

        writeBoth(buffers);
        QCOMPARE(buffers.available(), kBlockSize);
        QVERIFY(!buffers.takeBreak(index));

        // Two dropped blocks in a row are one break, seen once the next block arrives.
        buffers.dropBlock();
        buffers.dropBlock();
        QCOMPARE(buffers.droppedBlocks(), 2u);
        QVERIFY(!buffers.takeBreak(index));
        writeBoth(buffers);
        QCOMPARE(buffers.available(), 2 * kBlockSize);
        QVERIFY(buffers.takeBreak(index));
        QCOMPARE(index, start + kBlockSize);
        QVERIFY(!buffers.takeBreak(index));

        // Several breaks before a read: the newest is reported.
        buffers.dropBlock();
        writeBoth(buffers);
        buffers.dropBlock();
        writeBoth(buffers);
        QVERIFY(buffers.takeBreak(index));
        QCOMPARE(index, start + 3 * kBlockSize);
        QVERIFY(!buffers.takeBreak(index));
    }

    void twoThreadsWithDrops()
    {
        // The consumer pauses until the ring is full, so blocks are dropped again
        // and again while both threads run. Every run of samples between
        // reported breaks must still be consecutive.
        ChannelBuffers buffers;
        std::atomic<bool> done{false};
        std::thread producer([&] {
            std::uint32_t next = 0;
            while (!done) {
                if (buffers.hasRoomForBlock()) {
                    const auto out = buffers.writePointers();
                    for (std::uint32_t i = 0; i < kBlockSize; ++i)
                        out[0][i] = out[1][i] = value(next + i);
                    buffers.publishBlock();
                } else {
                    buffers.dropBlock();
                    std::this_thread::sleep_for(std::chrono::microseconds(20));
                }
                next += kBlockSize;
            }
        });

        std::uint32_t breaks = 0;
        std::uint32_t unexplained = 0;
        float last = -1.0f;
        while (breaks < 5) {
            const std::uint32_t dropped = buffers.droppedBlocks();
            while (buffers.droppedBlocks() == dropped)
                std::this_thread::yield();
            const std::uint32_t count = buffers.available();
            std::uint32_t breakIndex = 0;
            const bool broken = buffers.takeBreak(breakIndex);
            breaks += broken;
            const std::uint32_t first = buffers.readIndex();
            // Older breaks are not reported, so check only from the newest one.
            const std::uint32_t skip = broken ? std::min(breakIndex - first, count) : 0;
            if (broken)
                last = -1.0f;
            const RecordView a = buffers.view(0, first, count);
            const RecordView b = buffers.view(1, first, count);
            for (std::uint32_t i = skip; i < count; ++i) {
                if (a[i] != b[i] || (last >= 0.0f && a[i] != value(std::uint32_t(last) + 1)))
                    ++unexplained;
                last = a[i];
            }
            buffers.release(count);
        }
        done = true;
        producer.join();
        QCOMPARE(unexplained, 0u);
    }
};

} // namespace scope

QTEST_GUILESS_MAIN(scope::RingBufferTest)
#include "tst_ringbuffer.moc"
