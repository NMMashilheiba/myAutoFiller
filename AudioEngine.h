#pragma once

#include "pch.h"
#include <atomic>
#include <vector>
#include <string>
#include <portaudio.h>
#include <sndfile.h>
#include "SilenceDetector.h"

enum class PlaybackSource
{
    STUDIO,
    FILLER
};

class AudioEngine
{
public:
    AudioEngine();
    ~AudioEngine();

    bool initialize(const std::string& studioInputName,
        const std::string& vbCableOutputName);

    bool start();
    void stop();
    void shutdown();

    void setPlaybackSource(PlaybackSource source);
    bool isStudioSilent() const;
    bool loadAudioFile(const std::string& path);
    float getCurrentRMS() const;

private:
    static int audioCallback(
        const void* inputBuffer,
        void* outputBuffer,
        unsigned long framesPerBuffer,
        const PaStreamCallbackTimeInfo* timeInfo,
        PaStreamCallbackFlags statusFlags,
        void* userData);

    void fillFromFileBuffer(float* output, unsigned long frames);
    int findDeviceByName(const std::string& namePart, bool isInput);

private:
    PaStream* m_stream;

    std::atomic<PlaybackSource> m_playbackSource;

    std::vector<float> m_fileBuffer;
    size_t m_filePosition;

    int m_channels;
    int m_sampleRate;

    SilenceDetector m_silenceDetector;
    std::atomic<bool> m_isStudioSilent;

    std::atomic<float> m_currentRMS;
    
    
};
