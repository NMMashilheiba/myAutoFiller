#include "pch.h"
#include "AudioEngine.h"
#include <iostream>
#include <cstring>

AudioEngine::AudioEngine()
    : m_stream(nullptr),
    m_silenceDetector(0.001f),
    m_isStudioSilent(false)
{
}

AudioEngine::~AudioEngine()
{
    shutdown();
}

bool AudioEngine::initialize()
{
    PaError err = Pa_Initialize();
    if (err != paNoError)
        return false;

    PaStreamParameters inputParams;
    PaStreamParameters outputParams;

    inputParams.device = Pa_GetDefaultInputDevice();
    outputParams.device = Pa_GetDefaultOutputDevice();

    if (inputParams.device == paNoDevice || outputParams.device == paNoDevice)
        return false;

    inputParams.channelCount = 2;
    inputParams.sampleFormat = paFloat32;
    inputParams.suggestedLatency =
        Pa_GetDeviceInfo(inputParams.device)->defaultLowInputLatency;
    inputParams.hostApiSpecificStreamInfo = nullptr;

    outputParams.channelCount = 2;
    outputParams.sampleFormat = paFloat32;
    outputParams.suggestedLatency =
        Pa_GetDeviceInfo(outputParams.device)->defaultLowOutputLatency;
    outputParams.hostApiSpecificStreamInfo = nullptr;

    err = Pa_OpenStream(
        &m_stream,
        &inputParams,
        &outputParams,
        48000,
        512,
        paNoFlag,
        audioCallback,
        this
    );

    if (err != paNoError)
        return false;

    return true;
}

bool AudioEngine::start()
{
    if (!m_stream)
        return false;

    PaError err = Pa_StartStream(m_stream);
    return err == paNoError;
}

void AudioEngine::stop()
{
    if (m_stream)
        Pa_StopStream(m_stream);
}

void AudioEngine::shutdown()
{
    if (m_stream)
    {
        Pa_CloseStream(m_stream);
        m_stream = nullptr;
    }

    Pa_Terminate();
}

bool AudioEngine::isStudioSilent() const
{
    return m_isStudioSilent.load();
}

int AudioEngine::audioCallback(
    const void* inputBuffer,
    void* outputBuffer,
    unsigned long framesPerBuffer,
    const PaStreamCallbackTimeInfo*,
    PaStreamCallbackFlags,
    void* userData)
{
    AudioEngine* engine = static_cast<AudioEngine*>(userData);

    const float* input = static_cast<const float*>(inputBuffer);
    float* output = static_cast<float*>(outputBuffer);

    if (!input)
    {
        std::memset(output, 0, framesPerBuffer * 2 * sizeof(float));
        return paContinue;
    }

    // Silence Detection
    bool silent = engine->m_silenceDetector.process(
        input,
        framesPerBuffer,
        2
    );

    engine->m_isStudioSilent.store(silent);

    // Pass-through audio
    std::memcpy(
        output,
        input,
        framesPerBuffer * 2 * sizeof(float)
    );

    return paContinue;
}