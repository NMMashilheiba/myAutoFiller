#pragma once

#include <atomic>
#include <functional>

enum class AutoFillerState
{
    STUDIO_ACTIVE,
    PLAYING_FILLER
};

// Override by user
enum class OverrideMode
{
    NONE,           // Auto
    FORCE_STUDIO,
    FORCE_FILLER
};


class StateMachine
{
public:
    using StateChangeCallback = std::function<void(AutoFillerState)>;

    StateMachine(double silenceThresholdSeconds = 2.0);

    void update(bool isStudioSilent, double deltaTimeSeconds);

    AutoFillerState getState() const;

    void setStateChangeCallback(StateChangeCallback callback);

    void setOverrideMode(OverrideMode mode);

private:
    void changeState(AutoFillerState newState);

private:
    std::atomic<AutoFillerState> currentState;

    double silenceTimer;
    double silenceThreshold;

    OverrideMode overrideMode = OverrideMode::NONE;

    StateChangeCallback onStateChanged;
};