#pragma once

struct FilterUIParameters
{
    float p_amount; // raw knob value
    float p_cutoff;
    float p_resonance;
};

class UserParameters
{
    public:
        void setHP(float);
        void setLP(float);

        FilterUIParameters getHPParams();
        FilterUIParameters getLPParams();

    protected:
        FilterUIParameters hp_params;
        FilterUIParameters lp_params;
};

