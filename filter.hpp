#pragma once

#include "util.hpp"
// #include "fdecorator.hpp"

template <int k_channels, typename TFeedbackLine, typename TCoefficients, typename TUIParams, typename TFilterParams>
class FilterBase
{
    public:        
        FilterBase(TFilterParams *p) : params(p) {}
        
        /// @brief Prepare the filter channels to process all frames in this block
        virtual void prepare_parameters(const TUIParams& params) = 0;

        /// @brief Prepare the filter channels to process all frames in this block
        virtual TCoefficients prepare_coefficients() = 0;
                
        /// @brief process the current frame samples for all channels
        /// @param x inputs samples
        /// @param y output samples
        virtual void process_frame(const TCoefficients& coeff, const float x[k_channels], float y[k_channels])
        {
            // Handle channel iteration in the base class to ensure virtual dispatch through decorator chain
            for (uint16_t channel = 0; channel < k_channels; channel++) {
                this->process_channel_frame(this->state[channel], coeff, x[channel], y[channel]);
            }
        }

    protected: 
        /// @brief process the current frame sample for given channel
        /// @param x inputs sample
        /// @param y output sample
        virtual void process_channel_frame(TFeedbackLine& state, const TCoefficients& coeff, const float& x, float& y) = 0;

        /// @brief filter the current frame sample for given channel
        /// @param state filter state
        /// @param coeff filter coefficients
        /// @param x input sample
        /// @param y output sample
        virtual void filter(TFeedbackLine& state, const TCoefficients& coeff, const float& x, float& y) = 0;

        /// @brief update the feedback line for the next frame
        /// @param state filter state
        /// @param coeff filter coefficients
        /// @param x input sample
        /// @param y output sample
        virtual void update_feedback(TFeedbackLine& state, const TCoefficients& coeff, const float& x, float& y) = 0;

        TFilterParams* params;
        TFeedbackLine state[k_channels];

        template <int, typename, typename, typename, typename, typename, typename> 
        friend class FilterDecorator;
};

template <int k_channels, typename TFeedbackLine, typename TCoefficients, typename TUIParams, typename TFilterParams>
class Filter : public FilterBase<k_channels, TFeedbackLine, TCoefficients, TUIParams, TFilterParams>
{
    public:  
        Filter(TFilterParams *p) 
        : FilterBase<k_channels, TFeedbackLine, TCoefficients, TUIParams, TFilterParams>(p) {}
};