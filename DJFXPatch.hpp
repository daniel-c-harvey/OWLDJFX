#ifndef __DJFXPATCH_H__
#define __DJFXPATCH_H__

#include "Patch.h"
#include "ui.hpp"
#include "filter_params.hpp"
#include "filter.hpp"
#include "filter_decorator.hpp"
#include "biquad.hpp"
#include "fast_limiter.hpp"

class DJFXPatch : public Patch {
    private:
        uint8_t k_channels;
        uint32_t k_samplerate;
        uint16_t k_frames;
        UserParameters* uparams;

        FilterParameters* hp_biquad_params;
        CompensatedParameters* hp_compensated_params;
        SaturatedParameters* hp_saturated_params;
        BypassParameters* hp_bypass_params;

        BiquadHP<2, FilterUIParameters>* hp_biquad;
        ResCompensated<2, FilterUIParameters, FilterParameters, FilterParameters>* hp_compensated;
        Saturated<2, FilterUIParameters, FilterParameters, CompensatedParameters>* hp_saturated;
        Bypass<2, FilterUIParameters, FilterParameters, SaturatedParameters>* hp_bypass;
        FilterBase<2, FeedbackLine, NormalCoefficients, FilterUIParameters, BypassParameters>* hp_filter;

        FilterParameters* lp_biquad_params;
        CompensatedParameters* lp_compensated_params;
        BypassParameters* lp_bypass_params;

        Biquad1PoleLP<2, FilterUIParameters>* lp_biquad;
        FreqCompensated<2, FilterUIParameters, FilterParameters, FilterParameters>* lp_compensated;
        Bypass<2, FilterUIParameters, FilterParameters, CompensatedParameters>* lp_bypass;
        FilterBase<2, FeedbackLine, NormalCoefficients, FilterUIParameters, BypassParameters>* lp_filter;

        FastLimiter* limiter;

        float frame[2];

    public:
        DJFXPatch();
        ~DJFXPatch();
        void processAudio(AudioBuffer &buffer);
};

#endif // __DJFXPATCH_H__