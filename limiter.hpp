#pragma once

class Limiter
{
    protected:
        float sampleRate;
        float envelope;        // Current envelope level
        float gainReduction;   // Current gain reduction (0.0 to 1.0)
        float attackCoeff;     // Attack time coefficient
        float releaseCoeff;    // Release time coefficient
        float makeupGain;      // Makeup gain to bring signal closer to ceiling

    public:
        Limiter(float sampleRate);
        virtual void setSampleRate(float sr);
        virtual void setTiming(float attackMs, float releaseMs);
        virtual void process(float input[2], float thresholdDb = -3.0f, float ceilingDb = -0.1f);
};