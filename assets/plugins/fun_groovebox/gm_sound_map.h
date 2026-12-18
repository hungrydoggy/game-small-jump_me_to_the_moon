#pragma once

#include <common/common_types.h>



namespace fun_groovebox {


struct GmPresetInfo {
    int32_t bank    = 0;
    int32_t preset  = 0;
    bool    is_drum = false;
    bool    valid   = false;
};


namespace GmSoundMap {
    GmPresetInfo resolve (char const* sound_name);
} // namespace GmSoundMap


} // namespace fun_groovebox