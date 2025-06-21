#pragma once

#include "filter_decorator.hpp"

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
    // Use the state from the wrapped filter but call our virtual process_channel_frame
    for (uint16_t channel = 0; channel < k_channels; channel++) {
        this->process_channel_frame(this->filter_ptr->state[channel], coeff, x[channel], y[channel]);
    }
}

template <int k_channels, typename TFeedbackLine, typename TCoefficients, typename TUIParams, typename TFilterParams, typename TDecoratorParams, typename TSuperParams>
void FilterDecorator<k_channels, TFeedbackLine, TCoefficients, TUIParams, TFilterParams, TDecoratorParams, TSuperParams>::process_channel_frame(TFeedbackLine &state, const TCoefficients &coeff, const float &x, float &y)
{
    // Delegate to the wrapped filter's process_channel_frame method to preserve its complete logic
    this->filter_ptr->process_channel_frame(state, coeff, x, y);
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
    this->params->vol_comp = 1.f + (params.p_amount * 0.44f);
}    

/**************************************************/
/* Saturated                                      */
/**************************************************/

template <int k_channels, typename TUIParams, typename TFilterParams, typename TSuperParams>
void Saturated<k_channels, TUIParams, TFilterParams, TSuperParams>::prepare_parameters(const TUIParams& params)
{
    FilterDecorator<k_channels, FeedbackLine, NormalCoefficients, TUIParams, TFilterParams, SaturatedParameters, TSuperParams>::prepare_parameters(params);
    this->params->prepare(params.p_cutoff);

    // Subtle drive based on resonance - much gentler
    this->params->drive = 1.f + this->params->res * 0.61f * powf(params.p_cutoff, 2.f);
}

template <int k_channels, typename TUIParams, typename TFilterParams, typename TSuperParams>
void Saturated<k_channels, TUIParams, TFilterParams, TSuperParams>::process_channel_frame(FeedbackLine &state, const NormalCoefficients &coeff, const float &x, float &y)
{    
    FilterDecorator<k_channels, FeedbackLine, NormalCoefficients, TUIParams, TFilterParams, SaturatedParameters, TSuperParams>::process_channel_frame(state, coeff, x, y);

    // Apply gentle saturation for musical character
    if (this->params->state != BYPASSED)
    {
        const float y_saturated = audio_saturate(y * this->params->drive) * (1.f / this->params->drive);
        if (this->params->state == BLEND)
        {
            y = y_saturated * this->params->blend + y * (1.f - this->params->blend);
        }
        else
        {
            y = y_saturated;
        }
    }
}

/**************************************************/
/* Bypass                                         */
/**************************************************/

template <int k_channels, typename TUIParams, typename TFilterParams, typename TSuperParams>
void Bypass<k_channels, TUIParams, TFilterParams, TSuperParams>::prepare_parameters(const TUIParams& params)
{
    FilterDecorator<k_channels, FeedbackLine, NormalCoefficients, TUIParams, TFilterParams, BypassParameters, TSuperParams>::prepare_parameters(params);
    this->params->prepare(params.p_cutoff);
}

template <int k_channels, typename TUIParams, typename TFilterParams, typename TSuperParams>
void Bypass<k_channels, TUIParams, TFilterParams, TSuperParams>::filter(FeedbackLine& state,
                                                          const NormalCoefficients& coeff,
                                                          const float& x,
                                                          float& y)
{
    if (this->params->state == BYPASSED)
    {
        y = x;
    }
    else 
    {
        FilterDecorator<k_channels, FeedbackLine, NormalCoefficients, TUIParams, TFilterParams, BypassParameters, TSuperParams>::filter(state, coeff, x, y);
        if (this->params->state == BLEND)
        {
            y = y * this->params->blend + x * (1.f - this->params->blend);
        }
    }
}
