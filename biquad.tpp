#pragma once

#include "basicmaths.h"
#include "biquad.hpp"

template <int k_channels, typename TUIParams>
Biqaud<k_channels, TUIParams>::Biqaud(const uint32_t& p_sample_rate, FilterParameters *p_params)
: Filter<k_channels, FeedbackLine, NormalCoefficients, TUIParams, FilterParameters>(p_params), sample_rate(p_sample_rate) 
{ 
    // Initialize filter state to zero to prevent random behavior
    for (int i = 0; i < k_channels; i++) {
        this->state[i].x[0] = 0.0f;
        this->state[i].x[1] = 0.0f;
        this->state[i].y[0] = 0.0f;
        this->state[i].y[1] = 0.0f;
        this->state[i].fb = 0.0f;
    }
}

template <int k_channels, typename TUIParams>
void Biqaud<k_channels, TUIParams>::prepare_parameters(const TUIParams& params)
{
    // Direct logarithmic interpolation for smooth frequency scaling using standard math
    const float min_freq = 10.f;
    const float max_freq = 23000.f;  
    float log_freq = logf(min_freq) + params.p_cutoff * (logf(max_freq) - logf(min_freq));
    float raw_cutoff = expf(log_freq);
    this->params->cutoff = fminf(raw_cutoff, 0.48f * this->sample_rate);  // Allow closer to Nyquist

    // Resonance response
    this->params->res = params.p_resonance;

    // Base Q of 0.707 plus resonance
    this->params->Q = M_SQRT1_2 + this->params->res;
}

template <int k_channels, typename TUIParams>
void Biqaud<k_channels, TUIParams>::process_channel_frame(FeedbackLine& state,
                                                               const NormalCoefficients& coeff,
                                                               const float& x, 
                                                               float& y)
{
    this->filter(state, coeff, x, y);
    this->update_feedback(state, coeff, x, y);
}

template <int k_channels, typename TUIParams>
void Biqaud<k_channels, TUIParams>::filter(FeedbackLine &state, const NormalCoefficients &coeff, const float &x, float &y)
{
    // debugMessage("Biqaud::filter");
    // Direct Form I biquad - matches Audio EQ Cookbook exactly
    y = coeff.b0 * x + coeff.b1 * state.x[0] + coeff.b2 * state.x[1] 
        - coeff.a1 * state.y[0] - coeff.a2 * state.y[1];
}

template <int k_channels, typename TUIParams>
void Biqaud<k_channels, TUIParams>::update_feedback(FeedbackLine& state, const NormalCoefficients& coeff, const float& x, float& y)
{
    // debugMessage("State x[0], x[1], y[0]: ", state.x[0], state.x[1], state.y[0]);
    // Update feedback state
    state.x[1] = state.x[0];
    state.x[0] = x;
    state.y[1] = state.y[0];
    state.y[0] = y;
    state.fb = y;
}

template <int k_channels, typename TUIParams>
BiquadHP<k_channels, TUIParams>::BiquadHP(const uint32_t& p_sample_rate, FilterParameters *p_params)
: Biqaud<k_channels, TUIParams>(p_sample_rate, p_params) {}

template <int k_channels, typename TUIParams>
void BiquadHP<k_channels, TUIParams>::process_channel_frame(FeedbackLine& state,
                                                                 const NormalCoefficients& coeff,
                                                                 const float& x, 
                                                                 float& y)
{
    // CRITICAL: Highpass filters require input feedback to work properly
    // This compensates for coefficient collapse at low frequencies
    const float fb_amount = this->params->res * 0.24f;
    float input = x - fb_amount * feedback_saturate(state.fb * 0.9f);
    
    Biqaud<k_channels, TUIParams>::process_channel_frame(state, coeff, input, y);
}

template <int k_channels, typename TUIParams>
NormalCoefficients BiquadHP<k_channels, TUIParams>::prepare_coefficients()
{
    // Pre-warped bilinear transform - same topology as lowpass but for highpass
    const float w = tanf(M_PI * this->params->cutoff / this->sample_rate);
    const float w2 = w * w;
    const float cosw = (1.0f - w2) / (1.0f + w2);
    const float sinw = 2.0f * w / (1.0f + w2);
    const float alpha = sinw / (2.0f * this->params->Q);
    
    // Standard RBJ highpass with pre-warped frequency
    const float norm = 1.0f / (1.0f + alpha);
    const float b0 = (1.0f + cosw) * 0.5f * norm;
    const float b1 = -(1.0f + cosw) * norm;
    const float b2 = (1.0f + cosw) * 0.5f * norm;
    const float a1 = -2.0f * cosw * norm;
    const float a2 = (1.0f - alpha) * norm;
    
    NormalCoefficients coeff = {
        .a1 = a1,
        .a2 = a2,
        .b0 = b0,
        .b1 = b1,
        .b2 = b2
    };

    return coeff;
}

template <int k_channels, typename TUIParams>
BiquadLP<k_channels, TUIParams>::BiquadLP(const uint32_t& p_sample_rate, FilterParameters *p_params)
: Biqaud<k_channels, TUIParams>(p_sample_rate, p_params) {}

template <int k_channels, typename TUIParams>
NormalCoefficients BiquadLP<k_channels, TUIParams>::prepare_coefficients()
{
    // Pre-warped bilinear transform - correct implementation
    const float w = tanf(M_PI * this->params->cutoff / this->sample_rate);
    const float w2 = w * w;
    const float cosw = (1.0f - w2) / (1.0f + w2);
    const float sinw = 2.0f * w / (1.0f + w2);
    const float alpha = sinw / (2.0f * this->params->Q);
    
    // Standard RBJ lowpass with pre-warped frequency
    const float norm = 1.0f / (1.0f + alpha);
    const float b0 = (1.0f - cosw) * 0.5f * norm;
    const float b1 = (1.0f - cosw) * norm;
    const float b2 = (1.0f - cosw) * 0.5f * norm;
    const float a1 = -2.0f * cosw * norm;
    const float a2 = (1.0f - alpha) * norm;
    
    NormalCoefficients coeff = {
        .a1 = a1,
        .a2 = a2,
        .b0 = b0,
        .b1 = b1,
        .b2 = b2
    };

    return coeff;
}

template <int k_channels, typename TUIParams>
Biquad1PoleLP<k_channels, TUIParams>::Biquad1PoleLP(const uint32_t& p_sample_rate, FilterParameters *p_params)
: BiquadLP<k_channels, TUIParams>(p_sample_rate, p_params) {}

template <int k_channels, typename TUIParams>
void Biquad1PoleLP<k_channels, TUIParams>::process_channel_frame(FeedbackLine& state,
                                                                      const NormalCoefficients& coeff,
                                                                      const float& x, 
                                                                      float& y)
{
    // Stable Moog-style feedback with conservative limits
    // Much more conservative k values for single-pole stability
    const float k_max = 3.8f;  // Much lower max for stability
    const float k = fminf(k_max, fmaxf(0.0f, (this->params->Q - M_SQRT1_2)));  // Conservative Q mapping
    
    // Conservative gain compensation
    const float makeup_gain = 1.0f + k * 0.5f;  // Gentler compensation
    
    // Stable global feedback with limiting
    float resonant_input = (x - k * feedback_saturate(state.fb * 0.8f)) * makeup_gain;
    
    // Process with stable resonant input
    Biqaud<k_channels, TUIParams>::process_channel_frame(state, coeff, resonant_input, y);
}

template <int k_channels, typename TUIParams>
NormalCoefficients Biquad1PoleLP<k_channels, TUIParams>::prepare_coefficients()
{
    // Correct 1-pole lowpass using bilinear transform
    // H(s) = wc/(s + wc) -> H(z) = b0*(1+z^-1)/(1 + a1*z^-1)
    const float w = tanf(M_PI * this->params->cutoff / this->sample_rate);
    
    // Bilinear transform gives both b0 and b1 coefficients
    const float norm = 1.0f / (1.0f + w);
    const float b0 = w * norm;     // Coefficient for x[n]
    const float b1 = w * norm;     // Coefficient for x[n-1] (same as b0)
    const float a1 = (w - 1.0f) * norm;  // Pole coefficient
    
    NormalCoefficients coeff = {
        .a1 = a1,     // Pole coefficient  
        .a2 = 0.0f,   // 1-pole has no second pole
        .b0 = b0,     // Current input coefficient
        .b1 = b1,     // Previous input coefficient  
        .b2 = 0.0f    // 1-pole has no z^-2 numerator
    };
    
    return coeff;
}