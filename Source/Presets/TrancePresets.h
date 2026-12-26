#pragma once

#include "../DSP/SupernovaParams.h"
#include <vector>

namespace supernova
{

class TrancePresets
{
public:
    static std::vector<ProgramPatch> createFactoryBank();
};

} // namespace supernova
