#pragma once

#include "util.hpp"
#include "filter.hpp"
#include "filter_params.hpp"

template <int k_channels, typename TUIParams>
class Biqaud : public Filter<k_channels, FeedbackLine, NormalCoefficients, TUIParams, FilterParameters>
{
    public:
        Biqaud(const uint32_t& sample_rate, FilterParameters *params);

        void prepare_parameters(const TUIParams& params) override;
        
    protected:
        uint32_t sample_rate;

        void process_channel_frame(FeedbackLine& state, 
                                   const NormalCoefficients& coeff, 
                                   const float& x, 
                                   float& y) override;

        void filter(FeedbackLine& state, 
                    const NormalCoefficients& coeff, 
                    const float& x, 
                    float& y) override;

        void update_feedback(FeedbackLine& state, 
                             const NormalCoefficients& coeff, 
                             const float& x, 
                             float& y) override;
};

template <int k_channels, typename TUIParams>
class BiquadHP : public Biqaud<k_channels, TUIParams>
{
    public:
        BiquadHP(const uint32_t& sample_rate, FilterParameters *params);

        NormalCoefficients prepare_coefficients() override;
        
    protected:
        void process_channel_frame(FeedbackLine& state, 
                                   const NormalCoefficients& coeff, 
                                   const float& x, 
                                   float& y) override;
};

template <int k_channels, typename TUIParams>
class BiquadLP : public Biqaud<k_channels, TUIParams>
{
    public:
        BiquadLP(const uint32_t& sample_rate, FilterParameters *params);

        NormalCoefficients prepare_coefficients() override;
};

template <int k_channels, typename TUIParams>
class Biquad1PoleLP : public BiquadLP<k_channels, TUIParams>
{
    public:
        Biquad1PoleLP(const uint32_t& sample_rate, FilterParameters *params);

        NormalCoefficients prepare_coefficients() override;
        
    protected:
        void process_channel_frame(FeedbackLine& state, 
                                   const NormalCoefficients& coeff, 
                                   const float& x, 
                                   float& y) override;
};

#include "biquad.tpp"