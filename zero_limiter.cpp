#include "zero_limiter.hpp"
#include "basicmaths.h"

ZeroLimiter::ZeroLimiter(float sampleRate) : LimiterBase(sampleRate), envelope(0.0f) {}

void ZeroLimiter::process(float input[2], float thresholdDb, float ceilingDb)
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
