#ifndef __DJFXPATCH_H__
#define __DJFXPATCH_H__

#include "Patch.h"
#include "ui.hpp"
#include "fparams.hpp"
#include "filter.hpp"
#include "fdecorator.hpp"
#include "butterworth.hpp"
#include "zero_limiter.hpp"

class DJFXPatch : public Patch {
    private:
        uint8_t k_channels;
        uint32_t k_samplerate;
        uint16_t k_frames;
        UserParameters* uparams;

        ButterworthParameters* hp_butterworth_params;
        CompensatedParameters* hp_compensated_params;
        SaturatedParameters* hp_saturated_params;
        BypassParameters* hp_bypass_params;

        ButterworthHP<2, FilterParameters>* hp_butterworth;
        ResCompensated<2, FilterParameters, ButterworthParameters, ButterworthParameters>* hp_compensated;
        Saturated<2, FilterParameters, ButterworthParameters, CompensatedParameters>* hp_saturated;
        Bypass<2, FilterParameters, ButterworthParameters, SaturatedParameters>* hp_bypass;
        FilterBase<2, FeedbackLine, NormalCoefficients, FilterParameters, BypassParameters>* hp_filter;

        ButterworthParameters* lp_butterworth_params;
        CompensatedParameters* lp_compensated_params;
        BypassParameters* lp_bypass_params;

        ButterworthLP<2, FilterParameters>* lp_butterworth;
        FreqCompensated<2, FilterParameters, ButterworthParameters, ButterworthParameters>* lp_compensated;
        Bypass<2, FilterParameters, ButterworthParameters, CompensatedParameters>* lp_bypass;
        FilterBase<2, FeedbackLine, NormalCoefficients, FilterParameters, BypassParameters>* lp_filter;

        ZeroLimiter* limiter;

        float frame[2];

    public:
        DJFXPatch();
        ~DJFXPatch();
        void processAudio(AudioBuffer &buffer);
};

#endif // __DJFXPATCH_H__