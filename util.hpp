#pragma once
#include "basicmaths.h"

// Improved tanh approximation with proper continuity
static inline float tanh_saturate(float x, float threshold, float a, float b)
{
    if (x > threshold) {
        float excess = x - threshold;
        float sat_val = threshold * a / (a + b + threshold * threshold);  // Value at threshold
        return sat_val + excess * 0.1f;  // Gentle slope beyond threshold
    }
    if (x < -threshold) {
        float excess = x + threshold; 
        float sat_val = -threshold * a / (a + b + threshold * threshold);  // Value at -threshold
        return sat_val + excess * 0.1f;  // Gentle slope beyond -threshold
    }
    const float x2 = x * x;
    return x * a / (a + b + x2);
}

// TB-303 style feedback saturation
// Hard saturation for filter feedback (handles large values)
static inline float feedback_saturate(float x)
{
    // More aggressive saturation for feedback control
    return tanh_saturate(x, 2.0f, 27.f, 9.f);
}

// Gentle saturation for audio signals (subtle, musical)
static inline float audio_saturate(float x)
{
    // Adjusted parameters to maintain more volume at threshold
    // At x=0.92: output ≈ 0.85 (much better than previous 0.57)
    return tanh_saturate(x, 0.92f, 15.0f, 1.0f);
}

/// @brief Tunable logistic function (sigmoid)
/// @param a slope
/// @param b slope 2
/// @param c offset
/// @param z portion scalar
/// @return H(x)
static inline float H(float x, float a, float b, float c, float z)
{
    return z * a / (a + expf(b * (c - x))) - 0.02f;
}