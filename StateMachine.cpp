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
    if (isStudioSilent)
    {
        silenceTimer += deltaTimeSeconds;
    }
    else
    {
        silenceTimer = 0.0;
    }

    switch (currentState.load())
    {
    case AutoFillerState::STUDIO_ACTIVE:
        if (silenceTimer >= silenceThreshold)
        {
            changeState(AutoFillerState::PLAYING_FILLER);
        }
        break;

    case AutoFillerState::PLAYING_FILLER:
        if (!isStudioSilent)
        {
            silenceTimer = 0.0;
            changeState(AutoFillerState::STUDIO_ACTIVE);
        }
        break;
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