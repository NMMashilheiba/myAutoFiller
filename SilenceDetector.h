#pragma once
#include <atomic>

class SilenceDetector
{
public:
    SilenceDetector(float threshold = 0.001f);

    bool process(const float* buffer, int frameCount, int channels);
    void setThreshold(float newThreshold);
    bool isStudioSilent() const;

private:
    float calculateRMS(const float* buffer, int frameCount, int channels);

private:
    float silenceThreshold;
    std::atomic<bool> m_isStudioSilent;
};