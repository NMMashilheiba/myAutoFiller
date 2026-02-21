#pragma once

class SilenceDetector
{
public:
    SilenceDetector(float threshold = 0.001f);

    bool process(const float* buffer, int frameCount, int channels);

    void setThreshold(float newThreshold);

private:
    float calculateRMS(const float* buffer, int frameCount, int channels);

private:
    float silenceThreshold;
};