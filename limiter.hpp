#pragma once

class LimiterBase
{
    protected:
        float sampleRate;
        float gainReduction;
        float attackCoeff;
        float releaseCoeff;
        float makeupGain;

    public:
        LimiterBase(float sampleRate);
        virtual void setSampleRate(float sr);
        virtual void setTiming(float attackMs, float releaseMs);
        virtual void process(float input[2], float thresholdDb = -3.0f, float ceilingDb = -0.1f) = 0;
};

class ZeroLimiter : public LimiterBase
{
    protected:
        float envelope;

    public:
        ZeroLimiter(float sampleRate) : LimiterBase(sampleRate), envelope(0.0f) {}
        void process(float input[2], float thresholdDb = -3.0f, float ceilingDb = -0.1f) override;
};