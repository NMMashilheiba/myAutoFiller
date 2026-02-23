#include "pch.h"
#include <iostream>
#include <cstring>

#include "AudioEngine.h"
#include "SilenceDetector.h"
#include "MyAutoFillerDlg.h"

#define FRAMES_PER_BUFFER 512

AudioEngine::AudioEngine()
    : m_stream(nullptr),
    m_playbackSource(PlaybackSource::STUDIO),
    m_filePosition(0),
    m_channels(2),
    m_sampleRate(48000),
    m_silenceDetector(0.001f),
    m_isStudioSilent(false),
    m_currentRMS(0.0f)
{
}

AudioEngine::~AudioEngine()
{
    shutdown();
}

int AudioEngine::findDeviceByName(const std::string& namePart, bool isInput)
{
    for (int i = 0; i < Pa_GetDeviceCount(); i++)
    {
        const PaDeviceInfo* info = Pa_GetDeviceInfo(i);

        if (std::string(info->name).find(namePart) != std::string::npos)
        {
            if (isInput && info->maxInputChannels > 0)
                return i;

            if (!isInput && info->maxOutputChannels > 0)
                return i;
        }
    }

    return paNoDevice;
}

bool AudioEngine::initialize(const std::string& studioInputName,
    const std::string& vbCableOutputName)
{
    PaError err = Pa_Initialize();
    if (err != paNoError)
        return false;

    int inputDevice = findDeviceByName(studioInputName, true);
    int outputDevice = findDeviceByName(vbCableOutputName, false);

    if (inputDevice == paNoDevice || outputDevice == paNoDevice)
    {
        std::cout << "Could not find required devices.\n";
        return false;
    }

    PaStreamParameters inputParams{};
    inputParams.device = inputDevice;
    inputParams.channelCount = m_channels;
    inputParams.sampleFormat = paFloat32;
    inputParams.suggestedLatency =
        Pa_GetDeviceInfo(inputDevice)->defaultLowInputLatency;
    inputParams.hostApiSpecificStreamInfo = nullptr;

    PaStreamParameters outputParams{};
    outputParams.device = outputDevice;
    outputParams.channelCount = m_channels;
    outputParams.sampleFormat = paFloat32;
    outputParams.suggestedLatency =
        Pa_GetDeviceInfo(outputDevice)->defaultLowOutputLatency;
    outputParams.hostApiSpecificStreamInfo = nullptr;

    err = Pa_OpenStream(
        &m_stream,
        &inputParams,
        &outputParams,
        m_sampleRate,
        FRAMES_PER_BUFFER,
        paNoFlag,
        audioCallback,
        this
    );

    if (err != paNoError)
    {
        std::cout << "Pa_OpenStream error: " << Pa_GetErrorText(err) << "\n";
        return false;
    }

    return true;
}

bool AudioEngine::start()
{
    if (!m_stream)
        return false;

    return Pa_StartStream(m_stream) == paNoError;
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

void AudioEngine::setPlaybackSource(PlaybackSource source)
{
    m_playbackSource.store(source);
}

bool AudioEngine::loadAudioFile(const std::string& path)
{
    SF_INFO sfInfo{};
    SNDFILE* sndFile = sf_open(path.c_str(), SFM_READ, &sfInfo);
    if (!sndFile)
    {
        std::cout << "Error opening file\n";
        return false;
    }

    m_channels = sfInfo.channels;
    m_sampleRate = sfInfo.samplerate;

    m_fileBuffer.resize(sfInfo.frames * sfInfo.channels);
    sf_readf_float(sndFile, m_fileBuffer.data(), sfInfo.frames);

    sf_close(sndFile);

    m_filePosition = 0;
    return true;
}

void AudioEngine::fillFromFileBuffer(float* output, unsigned long frames)
{
    unsigned long samplesNeeded = frames * m_channels;

    for (unsigned long i = 0; i < samplesNeeded; ++i)
    {
        if (m_filePosition < m_fileBuffer.size())
        {
            output[i] = m_fileBuffer[m_filePosition++];
        }
        else
        {
            output[i] = 0.0f;
        }
    }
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

    PlaybackSource source = engine->m_playbackSource.load();

    if (source == PlaybackSource::STUDIO)
    {
        if (input)
        {
            std::memcpy(
                output,
                input,
                framesPerBuffer * engine->m_channels * sizeof(float)
            );
        }
        else
        {
            std::memset(
                output,
                0,
                framesPerBuffer * engine->m_channels * sizeof(float)
            );
        }
    }
    else // FILLER
    {
        engine->fillFromFileBuffer(output, framesPerBuffer);
    }

    // Compute RMS here
    float sum = 0.0f;
    unsigned long samples = framesPerBuffer * engine->m_channels;

    for (unsigned long i = 0; i < samples; ++i)
    {
        float s = output[i];
        sum += s * s;
    }

    float rms = std::sqrt(sum / samples);
    engine->m_currentRMS.store(rms);

    return paContinue;
}

bool AudioEngine::isStudioSilent() const
{
    return m_silenceDetector.isStudioSilent();
}

float AudioEngine::getCurrentRMS() const
{
    return m_currentRMS.load();
}