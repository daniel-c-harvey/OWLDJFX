#pragma once

#include "limiter_base.hpp"

class ZeroLimiter : public LimiterBase
{
    protected:
        float envelope;

    public:
        ZeroLimiter(float sampleRate);
        void process(float input[2], float thresholdDb = -3.0f, float ceilingDb = -0.1f) override;
};