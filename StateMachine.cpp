#include "pch.h"
#include "StateMachine.h"

StateMachine::StateMachine(double silenceThresholdSeconds)
    : currentState(AutoFillerState::STUDIO_ACTIVE),
    silenceTimer(0.0),
    silenceThreshold(silenceThresholdSeconds)
{
}

void StateMachine::update(bool isStudioSilent, double deltaTimeSeconds)
{
    // Manual override first
    if (overrideMode == OverrideMode::FORCE_STUDIO)
    {
        changeState(AutoFillerState::STUDIO_ACTIVE);
        return;
    }

    if (overrideMode == OverrideMode::FORCE_FILLER)
    {
        changeState(AutoFillerState::PLAYING_FILLER);
        return;
    }

    // Normal Auto logic
    if (isStudioSilent)
    {
        silenceTimer += deltaTimeSeconds;

        if (silenceTimer >= silenceThreshold)
        {
            changeState(AutoFillerState::PLAYING_FILLER);
        }
    }
    else
    {
        silenceTimer = 0.0;
        changeState(AutoFillerState::STUDIO_ACTIVE);
    }
}

AutoFillerState StateMachine::getState() const
{
    return currentState.load();
}

void StateMachine::setStateChangeCallback(StateChangeCallback callback)
{
    onStateChanged = callback;
}

void StateMachine::changeState(AutoFillerState newState)
{
    currentState = newState;

    if (onStateChanged)
    {
        onStateChanged(newState);
    }
}

void StateMachine::setOverrideMode(OverrideMode mode)
{
    overrideMode = mode;
}