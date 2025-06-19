#pragma once
#include "basicmaths.h"

class Limiter
{
    private:
        float sampleRate;
        float envelope;        // Current envelope level
        float gainReduction;   // Current gain reduction (0.0 to 1.0)
        float attackCoeff;     // Attack time coefficient
        float releaseCoeff;    // Release time coefficient
        float makeupGain;      // Makeup gain to bring signal closer to ceiling

    public:
        Limiter(float sampleRate) : sampleRate(sampleRate), envelope(0.0f), gainReduction(1.0f), makeupGain(1.0f)
        {
            setSampleRate(sampleRate);
        }

        void setSampleRate(float sr) 
        {
            sampleRate = sr;
            setTiming(0.01f, 12.0f); // Reset timing with new sample rate
        }

        void setTiming(float attackMs, float releaseMs) 
        {
            // Convert milliseconds to coefficient for exponential decay
            // Formula: coeff = exp(-1 / (time_in_samples))
            attackCoeff = expf(-1.0f / (attackMs * 0.001f * sampleRate + 1e-6f));
            releaseCoeff = expf(-1.0f / (releaseMs * 0.001f * sampleRate + 1e-6f));
        }

        void process(float input[2], float thresholdDb = -3.0f, float ceilingDb = -0.1f) 
        {
            // Step 1: Get input level (use max of both channels for stereo linking)
            float leftAbs = (input[0] < 0) ? -input[0] : input[0];
            float rightAbs = (input[1] < 0) ? -input[1] : input[1];
            float inputLevel = max(leftAbs, rightAbs);
            
            // Step 2: Envelope following with asymmetric attack/release
            if (inputLevel > envelope) {
                // Attack: fast response to increasing levels
                envelope = inputLevel + attackCoeff * (envelope - inputLevel);
            } else {
                // Release: slower response to decreasing levels  
                envelope = inputLevel + releaseCoeff * (envelope - inputLevel);
            }
            
            // Step 3: Convert threshold and ceiling from dB to linear
            float thresholdLinear = powf(10.0f, thresholdDb / 20.0f);
            float ceilingLinear = powf(10.0f, ceilingDb / 20.0f);
            
            // Step 4: Calculate required gain reduction
            float targetGain = 1.0f;
            if (envelope > thresholdLinear) {
                // How much over threshold are we?
                float overAmount = envelope / thresholdLinear;
                // Gain reduction = 1 / overAmount (perfect limiting)
                targetGain = 1.0f / overAmount;
            }
            
            // Step 5: Smooth gain changes to avoid clicks
            gainReduction = targetGain + releaseCoeff * (gainReduction - targetGain);
            
            // Step 6: Calculate makeup gain to bring threshold up to ceiling
            // This compensates for the headroom lost due to limiting
            makeupGain = ceilingLinear / thresholdLinear;
            
            // Step 7: Apply gain reduction and makeup gain
            float finalGain = gainReduction * makeupGain;

            input[0] *= finalGain;
            input[1] *= finalGain;
        }
};