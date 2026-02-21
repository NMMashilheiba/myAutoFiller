#include "pch.h"
#include "SilenceDetector.h"
#include <cmath>

SilenceDetector::SilenceDetector(float threshold)
    : silenceThreshold(threshold)
{
}

bool SilenceDetector::process(const float* buffer, int frameCount, int channels)
{
    float rms = calculateRMS(buffer, frameCount, channels);
    return rms < silenceThreshold;
}

void SilenceDetector::setThreshold(float newThreshold)
{
    silenceThreshold = newThreshold;
}

float SilenceDetector::calculateRMS(const float* buffer, int frameCount, int channels)
{
    double sum = 0.0;
    int totalSamples = frameCount * channels;

    for (int i = 0; i < totalSamples; ++i)
    {
        float sample = buffer[i];
        sum += sample * sample;
    }

    return static_cast<float>(std::sqrt(sum / totalSamples));
}

bool SilenceDetector::isStudioSilent() const
{
    return m_isStudioSilent.load(std::memory_order_relaxed);
}