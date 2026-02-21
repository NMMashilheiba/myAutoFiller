#pragma once

#include <atomic>
#include <functional>

enum class AutoFillerState
{
    STUDIO_ACTIVE,
    PLAYING_FILLER
};

class StateMachine
{
public:
    using StateChangeCallback = std::function<void(AutoFillerState)>;

    StateMachine(double silenceThresholdSeconds = 2.0);

    void update(bool isStudioSilent, double deltaTimeSeconds);

    AutoFillerState getState() const;

    void setStateChangeCallback(StateChangeCallback callback);

private:
    void changeState(AutoFillerState newState);

private:
    std::atomic<AutoFillerState> currentState;

    double silenceTimer;
    double silenceThreshold;

    StateChangeCallback onStateChanged;
};