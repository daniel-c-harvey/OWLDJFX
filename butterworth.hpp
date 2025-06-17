#pragma once

#include "util.hpp"
#include "filter.hpp"
#include "fparams.hpp"

template <int k_channels, typename TUIParams>
class Butterworth : public Filter<k_channels, FeedbackLine, NormalCoefficients, TUIParams, ButterworthParameters>
{
    public:
        Butterworth(const uint32_t& sample_rate, ButterworthParameters *params);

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
class ButterworthHP : public Butterworth<k_channels, TUIParams>
{
    public:
        ButterworthHP(const uint32_t& sample_rate, ButterworthParameters *params);

        NormalCoefficients prepare_coefficients() override;
        
    protected:
        void process_channel_frame(FeedbackLine& state, 
                                   const NormalCoefficients& coeff, 
                                   const float& x, 
                                   float& y) override;
};

template <int k_channels, typename TUIParams>
class ButterworthLP : public Butterworth<k_channels, TUIParams>
{
    public:
        ButterworthLP(const uint32_t& sample_rate, ButterworthParameters *params);

        NormalCoefficients prepare_coefficients() override;
};

#include "butterworth.tpp"