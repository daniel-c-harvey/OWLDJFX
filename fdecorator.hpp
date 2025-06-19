#pragma once

#include "util.hpp"
#include "filter.hpp"
#include "fparams.hpp"

/**************************************************/
/* Parameters                                     */
/**************************************************/
struct CompensatedParameters : public ButterworthParameters
{
    float vol_comp;
};

enum BypassMode
{
    BYPASS_ABOVE_THRESHOLD,
    BYPASS_BELOW_THRESHOLD
};

enum BypassState
{
    BYPASSED,
    BLEND,
    ACTIVE
};

struct BypassParameters : public ButterworthParameters
{
    BypassParameters(float threshold, float range, BypassMode mode = BYPASS_ABOVE_THRESHOLD) : threshold(threshold), range(range), mode(mode) {}
    
    const float threshold;
    const float range;
    const BypassMode mode;
    
    BypassState state;
    float blend; // amount of filtered signal compared to original signal [0.0, 1.0]

    virtual void prepare(const float& p_amount)
    {
        float range_upper = this->threshold + this->range;
        float range_lower = this->threshold - this->range;

    if (this->mode == BYPASS_ABOVE_THRESHOLD && p_amount > range_upper ||
        this->mode == BYPASS_BELOW_THRESHOLD && p_amount < range_lower)
    {
        this->state = BYPASSED;
        debugMessage("BYPASSED cutoff,range, threshold: ", p_amount, this->range, this->threshold);
    }
    else if (this->mode == BYPASS_ABOVE_THRESHOLD && p_amount < range_lower ||
             this->mode == BYPASS_BELOW_THRESHOLD && p_amount > range_upper)
    {
        this->state = ACTIVE;
        debugMessage("ACTIVE cutoff, range, threshold: ", p_amount, this->range, this->threshold);
    }
    else
    {
        this->state = BLEND;
        debugMessage("BLEND cutoff, range, threshold: ", p_amount, this->range, this->threshold);
        if (this->mode == BYPASS_ABOVE_THRESHOLD)
        {
            this->blend = (p_amount - range_lower) / (range_upper - range_lower);
        }
        else
        {
            this->blend = (range_upper - p_amount) / (range_upper - range_lower);
        }
    }
    }
};

struct SaturatedParameters : public BypassParameters
{
    SaturatedParameters(float threshold, float range, BypassMode mode = BYPASS_ABOVE_THRESHOLD) : BypassParameters(threshold, range, mode) {}
    float drive;
};

/**************************************************/
/* FilterDecorator                                */
/**************************************************/

template <int k_channels, typename TFeedbackLine, typename TCoefficients, typename TUIParams, typename TFilterParams, typename TDecoratorParams, typename TSuperParams>
class FilterDecorator : public FilterBase<k_channels, TFeedbackLine, TCoefficients, TUIParams, TDecoratorParams>
{
    public:
        // Constructor for wrapping a raw Filter
        FilterDecorator(Filter<k_channels, TFeedbackLine, TCoefficients, TUIParams, TFilterParams> *f, TDecoratorParams *p);
        
        // Constructor for wrapping any FilterBase (including other decorators)
        template <typename TSuperSuperParams>
        FilterDecorator(FilterDecorator<k_channels, TFeedbackLine, TCoefficients, TUIParams, TFilterParams, TSuperParams, TSuperSuperParams> *f, TDecoratorParams *p);

        void prepare_parameters(const TUIParams& params) override;

        TCoefficients prepare_coefficients() override;

        void process_frame(const TCoefficients& coeff, const float x[k_channels], float y[k_channels]) override;

    protected:
        FilterBase<k_channels, TFeedbackLine, TCoefficients, TUIParams, TSuperParams> *filter_ptr;

        void process_channel_frame(TFeedbackLine& state, const TCoefficients& coeff, const float& x, float& y) override;

        void filter(TFeedbackLine& state, const TCoefficients& coeff, const float& x, float& y) override;

        void update_feedback(TFeedbackLine& state, const TCoefficients& coeff, const float& x, float& y) override;

        template <int, typename, typename, typename, typename, typename, typename> 
        friend class FilterDecorator;
};

/**************************************************/
/* Compensated                                    */
/**************************************************/

template <int k_channels, typename TUIParams, typename TFilterParams, typename TSuperParams>
class Compensated : public FilterDecorator<k_channels, FeedbackLine, NormalCoefficients, TUIParams, TFilterParams, CompensatedParameters, TSuperParams> 
{
    public:
        Compensated(Filter<k_channels, FeedbackLine, NormalCoefficients, TUIParams, TFilterParams> *f, CompensatedParameters *p)
        : FilterDecorator<k_channels, FeedbackLine, NormalCoefficients, TUIParams, TFilterParams, CompensatedParameters, TSuperParams>(f, p) {}

        template <typename TSuperSuperParams>
        Compensated(FilterDecorator<k_channels, FeedbackLine, NormalCoefficients, TUIParams, TFilterParams, TSuperParams, TSuperSuperParams> *f, CompensatedParameters *p)
        : FilterDecorator<k_channels, FeedbackLine, NormalCoefficients, TUIParams, TFilterParams, CompensatedParameters, TSuperParams>(f, p) { }

        virtual void prepare_parameters(const TUIParams& params) override = 0;

    protected:
        void process_channel_frame(FeedbackLine& state,
                                   const NormalCoefficients& coeff,
                                   const float& x, 
                                   float& y) override;
};

template <int k_channels, typename TUIParams, typename TFilterParams, typename TSuperParams>
class ResCompensated : public Compensated<k_channels, TUIParams, TFilterParams, TSuperParams>
{
    public:
        ResCompensated(Filter<k_channels, FeedbackLine, NormalCoefficients, TUIParams, TFilterParams> *f, CompensatedParameters *p)
        : Compensated<k_channels, TUIParams, TFilterParams, TSuperParams>(f, p) { }

        template <typename TSuperSuperParams>
        ResCompensated(FilterDecorator<k_channels, FeedbackLine, NormalCoefficients, TUIParams, TFilterParams, TSuperParams, TSuperSuperParams> *f, CompensatedParameters *p)
        : Compensated<k_channels, TUIParams, TFilterParams, TSuperParams>(f, p) { }

        void prepare_parameters(const TUIParams& params) override;
};

template <int k_channels, typename TUIParams, typename TFilterParams, typename TSuperParams>
class FreqCompensated : public Compensated<k_channels, TUIParams, TFilterParams, TSuperParams> 
{
    public:
        FreqCompensated(Filter<k_channels, FeedbackLine, NormalCoefficients, TUIParams, TFilterParams> *f, CompensatedParameters *p)
        : Compensated<k_channels, TUIParams, TFilterParams, TSuperParams>(f, p) {}

        template <typename TSuperSuperParams>
        FreqCompensated(FilterDecorator<k_channels, FeedbackLine, NormalCoefficients, TUIParams, TFilterParams, TSuperParams, TSuperSuperParams> *f, CompensatedParameters *p)
        : Compensated<k_channels, TUIParams, TFilterParams, TSuperParams>(f, p) { }

        void prepare_parameters(const TUIParams& params) override;
};

/**************************************************/
/* Saturated                                      */
/**************************************************/

template <int k_channels, typename TUIParams, typename TFilterParams, typename TSuperParams>
class Saturated : public FilterDecorator<k_channels, FeedbackLine, NormalCoefficients, TUIParams, TFilterParams, SaturatedParameters, TSuperParams> 
{
    public:
        Saturated(Filter<k_channels, FeedbackLine, NormalCoefficients, TUIParams, TFilterParams> *f, SaturatedParameters *p)
        : FilterDecorator<k_channels, FeedbackLine, NormalCoefficients, TUIParams, TFilterParams, SaturatedParameters, TSuperParams>(f, p) {}

        template <typename TSuperSuperParams>
        Saturated(FilterDecorator<k_channels, FeedbackLine, NormalCoefficients, TUIParams, TFilterParams, TSuperParams, TSuperSuperParams> *f, SaturatedParameters *p)
        : FilterDecorator<k_channels, FeedbackLine, NormalCoefficients, TUIParams, TFilterParams, SaturatedParameters, TSuperParams>(f, p) { }

        void prepare_parameters(const TUIParams& params) override;

    protected:
        void process_channel_frame(FeedbackLine& state,
                                   const NormalCoefficients& coeff,
                                   const float& x, 
                                   float& y) override; 
};

/**************************************************/
/* Bypass                                         */
/**************************************************/

template <int k_channels, typename TUIParams, typename TFilterParams, typename TSuperParams>
class Bypass : public FilterDecorator<k_channels, FeedbackLine, NormalCoefficients, TUIParams, TFilterParams, BypassParameters, TSuperParams> 
{
    public:
        Bypass(Filter<k_channels, FeedbackLine, NormalCoefficients, TUIParams, TFilterParams> *f, BypassParameters *p)
        : FilterDecorator<k_channels, FeedbackLine, NormalCoefficients, TUIParams, TFilterParams, BypassParameters, TSuperParams>(f, p) {}
    
        template <typename TSuperSuperParams>
        Bypass(FilterDecorator<k_channels, FeedbackLine, NormalCoefficients, TUIParams, TFilterParams, TSuperParams, TSuperSuperParams> *f, BypassParameters *p)
        : FilterDecorator<k_channels, FeedbackLine, NormalCoefficients, TUIParams, TFilterParams, BypassParameters, TSuperParams>(f, p) { }

        void prepare_parameters(const TUIParams& params) override;

    protected:
        void filter(FeedbackLine& state,
                    const NormalCoefficients& coeff,
                    const float& x,
                    float& y) override;
};

#include "fdecorator.tpp"