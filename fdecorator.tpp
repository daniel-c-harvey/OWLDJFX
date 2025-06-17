#pragma once

#include "fdecorator.hpp"

/**************************************************/
/* FilterDecorator Base                           */
/**************************************************/

template <int k_channels, typename TFeedbackLine, typename TCoefficients, typename TUIParams, typename TFilterParams, typename TDecoratorParams, typename TSuperParams>
FilterDecorator<k_channels, TFeedbackLine, TCoefficients, TUIParams, TFilterParams, TDecoratorParams, TSuperParams>
::FilterDecorator(Filter<k_channels, TFeedbackLine, TCoefficients, TUIParams, TFilterParams> *f, TDecoratorParams *p)
: FilterBase<k_channels, TFeedbackLine, TCoefficients, TUIParams, TDecoratorParams>(p), filter_ptr(f) { }

template <int k_channels, typename TFeedbackLine, typename TCoefficients, typename TUIParams, typename TFilterParams, typename TDecoratorParams, typename TSuperParams>
template <typename TSuperSuperParams>
FilterDecorator<k_channels, TFeedbackLine, TCoefficients, TUIParams, TFilterParams, TDecoratorParams, TSuperParams>
::FilterDecorator(FilterDecorator<k_channels, TFeedbackLine, TCoefficients, TUIParams, TFilterParams, TSuperParams, TSuperSuperParams> *f, TDecoratorParams *p)
: FilterBase<k_channels, TFeedbackLine, TCoefficients, TUIParams, TDecoratorParams>(p), filter_ptr(f) { }

template <int k_channels, typename TFeedbackLine, typename TCoefficients, typename TUIParams, typename TFilterParams, typename TDecoratorParams, typename TSuperParams>
void FilterDecorator<k_channels, TFeedbackLine, TCoefficients, TUIParams, TFilterParams, TDecoratorParams, TSuperParams>::prepare_parameters(const TUIParams &params)
{
    this->filter_ptr->prepare_parameters(params);
}

template <int k_channels, typename TFeedbackLine, typename TCoefficients, typename TUIParams, typename TFilterParams, typename TDecoratorParams, typename TSuperParams>
TCoefficients FilterDecorator<k_channels, TFeedbackLine, TCoefficients, TUIParams, TFilterParams, TDecoratorParams, TSuperParams>::prepare_coefficients()
{
    return this->filter_ptr->prepare_coefficients();
}

template <int k_channels, typename TFeedbackLine, typename TCoefficients, typename TUIParams, typename TFilterParams, typename TDecoratorParams, typename TSuperParams>
void FilterDecorator<k_channels, TFeedbackLine, TCoefficients, TUIParams, TFilterParams, TDecoratorParams, TSuperParams>::process_frame(const TCoefficients &coeff, const float x[k_channels], float y[k_channels])
{
    // Handle channel iteration here to ensure virtual dispatch through decorator chain
    // Use raw_filter for state access
    for (uint16_t channel = 0; channel < k_channels; channel++) {
        this->process_channel_frame(this->filter_ptr->state[channel], coeff, x[channel], y[channel]);
    }
}

template <int k_channels, typename TFeedbackLine, typename TCoefficients, typename TUIParams, typename TFilterParams, typename TDecoratorParams, typename TSuperParams>
void FilterDecorator<k_channels, TFeedbackLine, TCoefficients, TUIParams, TFilterParams, TDecoratorParams, TSuperParams>::process_channel_frame(TFeedbackLine &state, const TCoefficients &coeff, const float &x, float &y)
{
    this->filter(state, coeff, x, y);
    this->update_feedback(state, coeff, x, y);
}

template <int k_channels, typename TFeedbackLine, typename TCoefficients, typename TUIParams, typename TFilterParams, typename TDecoratorParams, typename TSuperParams>
void FilterDecorator<k_channels, TFeedbackLine, TCoefficients, TUIParams, TFilterParams, TDecoratorParams, TSuperParams>::filter(TFeedbackLine& state, const TCoefficients& coeff, const float& x, float& y)
{
    // debugMessage("FilterDecorator::filter");
    this->filter_ptr->filter(state, coeff, x, y);
}

template <int k_channels, typename TFeedbackLine, typename TCoefficients, typename TUIParams, typename TFilterParams, typename TDecoratorParams, typename TSuperParams>
void FilterDecorator<k_channels, TFeedbackLine, TCoefficients, TUIParams, TFilterParams, TDecoratorParams, TSuperParams>::update_feedback(TFeedbackLine& state, const TCoefficients& coeff, const float& x, float& y)
{
    this->filter_ptr->update_feedback(state, coeff, x, y);
}

/**************************************************/
/* Compensated                                    */
/**************************************************/

template <int k_channels, typename TUIParams, typename TFilterParams, typename TSuperParams>
void Compensated<k_channels, TUIParams, TFilterParams, TSuperParams>::process_channel_frame(FeedbackLine &state, 
                                                                    const NormalCoefficients &coeff,
                                                                  const float& x, 
                                                                  float& y)
{
    FilterDecorator<k_channels, FeedbackLine, NormalCoefficients, TUIParams, TFilterParams, CompensatedParameters, TSuperParams>::process_channel_frame(state, coeff, x, y);
    y *= this->params->vol_comp;
}

template <int k_channels, typename TUIParams, typename TFilterParams, typename TSuperParams>
void ResCompensated<k_channels, TUIParams, TFilterParams, TSuperParams>::prepare_parameters(const TUIParams& params)
{
    FilterDecorator<k_channels, FeedbackLine, NormalCoefficients, TUIParams, TFilterParams, CompensatedParameters, TSuperParams>::prepare_parameters(params);
    this->params->vol_comp = 1.f + (params.p_resonance * 0.24f);
}

template <int k_channels, typename TUIParams, typename TFilterParams, typename TSuperParams>
void FreqCompensated<k_channels, TUIParams, TFilterParams, TSuperParams>::prepare_parameters(const TUIParams& params)
{
    FilterDecorator<k_channels, FeedbackLine, NormalCoefficients, TUIParams, TFilterParams, CompensatedParameters, TSuperParams>::prepare_parameters(params);
    this->params->vol_comp = 1.f + (params.p_cutoff * 0.24f);
}    

/**************************************************/
/* Saturated                                      */
/**************************************************/

template <int k_channels, typename TUIParams, typename TFilterParams, typename TSuperParams>
void Saturated<k_channels, TUIParams, TFilterParams, TSuperParams>::prepare_parameters(const TUIParams& params)
{
    FilterDecorator<k_channels, FeedbackLine, NormalCoefficients, TUIParams, TFilterParams, SaturatedParameters, TSuperParams>::prepare_parameters(params);

   // Subtle drive based on resonance - much gentler
    this->params->drive = 1.f + this->params->res * 0.61f * powf(params.p_cutoff, 2.f);
}

template <int k_channels, typename TUIParams, typename TFilterParams, typename TSuperParams>
void Saturated<k_channels, TUIParams, TFilterParams, TSuperParams>::process_channel_frame(FeedbackLine &state, const NormalCoefficients &coeff, const float &x, float &y)
{    
    FilterDecorator<k_channels, FeedbackLine, NormalCoefficients, TUIParams, TFilterParams, SaturatedParameters, TSuperParams>::process_channel_frame(state, coeff, x, y);

    // Apply gentle saturation for musical character
    y = audio_saturate(y * this->params->drive) * (1.f / this->params->drive);
}

/**************************************************/
/* Bypass                                         */
/**************************************************/

template <int k_channels, typename TUIParams, typename TFilterParams, typename TSuperParams>
void Bypass<k_channels, TUIParams, TFilterParams, TSuperParams>::prepare_parameters(const TUIParams& params)
{
    FilterDecorator<k_channels, FeedbackLine, NormalCoefficients, TUIParams, TFilterParams, BypassParameters, TSuperParams>::prepare_parameters(params);
    
    float range_upper = this->params->threshold + this->params->range;
    float range_lower = this->params->threshold - this->params->range;

    if (this->params->mode == BYPASS_ABOVE_THRESHOLD && params.p_cutoff > range_upper ||
        this->params->mode == BYPASS_BELOW_THRESHOLD && params.p_cutoff < range_lower)
    {
        this->params->state = BYPASSED;
        // debugMessage("BYPASSED cutoff,range, threshold: ", params.p_cutoff, this->params->range, this->params->threshold);
    }
    else if (this->params->mode == BYPASS_ABOVE_THRESHOLD && params.p_cutoff < range_lower ||
             this->params->mode == BYPASS_BELOW_THRESHOLD && params.p_cutoff > range_upper)
    {
        this->params->state = ACTIVE;
        // debugMessage("ACTIVE cutoff, range, threshold: ", params.p_cutoff, this->params->range, this->params->threshold);
    }
    else
    {
        this->params->state = BLEND;
        // debugMessage("BLEND cutoff, range, threshold: ", params.p_cutoff, this->params->range, this->params->threshold);
        if (this->params->mode == BYPASS_ABOVE_THRESHOLD)
        {
            this->params->blend = (params.p_cutoff - range_lower) / (range_upper - range_lower);
        }
        else
        {
            this->params->blend = (range_upper - params.p_cutoff) / (range_upper - range_lower);
        }
    }
}

template <int k_channels, typename TUIParams, typename TFilterParams, typename TSuperParams>
void Bypass<k_channels, TUIParams, TFilterParams, TSuperParams>::filter(FeedbackLine& state,
                                                          const NormalCoefficients& coeff,
                                                          const float& x,
                                                          float& y)
{
    // debugMessage("Bypass::filter");
    if (this->params->state != BYPASSED)
    {
        // debugMessage("Bypass::filter not bypassed");
        FilterDecorator<k_channels, FeedbackLine, NormalCoefficients, TUIParams, TFilterParams, BypassParameters, TSuperParams>::filter(state, coeff, x, y);
        if (this->params->state == BLEND)
        {
            // debugMessage("Bypass::filter blend: ", this->params->blend);
            y = y * this->params->blend + x * (1.f - this->params->blend);
        }
        else
        {
            // debugMessage("Bypass::filter active");
        }
    }
    else
    {
        // When bypassed, pass input directly to output
        // debugMessage("Bypass::filter bypassed");
        y = x;
    }
}
