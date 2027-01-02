#pragma once
#include "../UiComponents.h"
#include "PostFx/GraphicEqStrip.h"
#include "PostFx/ModulationStrip.h"
#include "PostFx/DelayStrip.h"
#include "PostFx/ReverbStrip.h"

// Η σελίδα Post FX: graphic EQ, modulation, delay, reverb
inline void buildPostFxPage (Page& page, APVTS& a)
{
    // Four full-width horizontal strips.
    page.setPostFxLayout (true);

    // η σειρά εδώ είναι η σειρά στην οθόνη
    addGraphicEqStrip (page, a);
    addModulationStrip (page, a);
    addDelayStrip (page, a);
    addReverbStrip (page, a);
}