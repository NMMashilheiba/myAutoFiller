#pragma once

#include <atomic>
#include <portaudio.h>
#include "SilenceDetector.h"

class AudioEngine
{
public:
    AudioEngine();
    ~AudioEngine();

    bool initialize();
    bool start();
    void stop();
    void shutdown();

    bool isStudioSilent() const;

private:
    static int audioCallback(
        const void* inputBuffer,
        void* outputBuffer,
        unsigned long framesPerBuffer,
        const PaStreamCallbackTimeInfo* timeInfo,
        PaStreamCallbackFlags statusFlags,
        void* userData
    );

private:
    PaStream* m_stream;

    SilenceDetector m_silenceDetector;

    std::atomic<bool> m_isStudioSilent;
};