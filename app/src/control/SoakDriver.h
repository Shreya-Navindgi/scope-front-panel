#pragma once

#include "control/SettingsModel.h"

#include <QTimer>

#include <random>

namespace scope {

struct SoakStep {
    enum Kind { Timebase, VoltsPerDiv, Signal, TriggerLevel, TriggerSource, TriggerEdge, TriggerMode, RunStop };
    static constexpr int kKinds = 8;

    int delayMs = 0;
    Kind kind = Timebase;
    std::uint32_t choice = 0; // selects the new value
};

// The same numbers for the same seed on every platform.
class SoakSequence
{
public:
    static constexpr int kMinDelayMs = 2000;
    static constexpr int kMaxDelayMs = 5000;

    explicit SoakSequence(std::uint32_t seed) : m_random(seed) {}
    SoakStep next();

private:
    std::mt19937 m_random;
};

// Operates the panel by itself: one random but real change every 2 to 5 seconds.
class SoakDriver : public QObject
{
    Q_OBJECT

public:
    SoakDriver(SettingsModel &settings, std::uint32_t seed, QObject *parent = nullptr);

    void start();
    // Makes the change and describes it. If the panel is stopped, always runs
    // it again instead, or it would be stopped for half of the time.
    QString apply(const SoakStep &step);

private:
    void schedule();

    SettingsModel &m_settings;
    const std::uint32_t m_seed;
    SoakSequence m_sequence;
    SoakStep m_step;
    int m_count = 0;
    QTimer m_timer;
};

} // namespace scope
