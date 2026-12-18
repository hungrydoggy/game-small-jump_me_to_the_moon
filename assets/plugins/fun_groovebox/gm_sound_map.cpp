#include "./gm_sound_map.h"

#include <stdlib.h>
#include <string.h>

#include <common/common_types.h>



using namespace fun_gate;


namespace fun_groovebox {
namespace GmSoundMap {


GmPresetInfo resolve (char const* sound_name) {
    if (sound_name == nullptr || sound_name[0] == '\0')
        return {};


    // major GM instrument name mappings (General MIDI 1 standard preset numbers).
    switch (hashString64(sound_name)) {
        // Piano
        case hashString64("gm_piano"            ): return {   0,   0, false, true };
        case hashString64("gm_bright_piano"     ): return {   0,   1, false, true };
        case hashString64("gm_epiano"           ):
        case hashString64("gm_epiano1"          ): return {   0,   4, false, true };
        case hashString64("gm_epiano2"          ): return {   0,   5, false, true };
        case hashString64("gm_harpsichord"      ): return {   0,   6, false, true };
        case hashString64("gm_clavinet"         ): return {   0,   7, false, true };

        // Chromatic Percussion
        case hashString64("gm_celesta"          ): return {   0,   8, false, true };
        case hashString64("gm_glockenspiel"     ): return {   0,   9, false, true };
        case hashString64("gm_music_box"        ): return {   0,  10, false, true };
        case hashString64("gm_vibraphone"       ): return {   0,  11, false, true };
        case hashString64("gm_marimba"          ): return {   0,  12, false, true };
        case hashString64("gm_xylophone"        ): return {   0,  13, false, true };
        case hashString64("gm_kalimba"          ): return {   0, 108, false, true };

        // Organ & Guitar
        case hashString64("gm_organ"            ): return {   0,  16, false, true };
        case hashString64("gm_acoustic_guitar"  ):
        case hashString64("gm_nylon_guitar"     ): return {   0,  24, false, true };
        case hashString64("gm_steel_guitar"     ): return {   0,  25, false, true };
        case hashString64("gm_jazz_guitar"      ): return {   0,  26, false, true };
        case hashString64("gm_clean_guitar"     ): return {   0,  27, false, true };
        case hashString64("gm_overdrive_guitar" ): return {   0,  29, false, true };

        // Bass
        case hashString64("gm_acoustic_bass"    ): return {   0,  32, false, true };
        case hashString64("gm_finger_bass"      ):
        case hashString64("gm_bass"             ): return {   0,  33, false, true };
        case hashString64("gm_pick_bass"        ): return {   0,  34, false, true };
        case hashString64("gm_slap_bass"        ): return {   0,  36, false, true };
        case hashString64("gm_synth_bass"       ):
        case hashString64("gm_synth_bass_1"     ): return {   0,  38, false, true };
        case hashString64("gm_synth_bass_2"     ): return {   0,  39, false, true };

        // Strings & Pad
        case hashString64("gm_violin"           ): return {   0,  40, false, true };
        case hashString64("gm_cello"            ): return {   0,  42, false, true };
        case hashString64("gm_pizzicato"        ): return {   0,  45, false, true };
        case hashString64("gm_harp"             ): return {   0,  46, false, true };
        case hashString64("gm_strings"          ): return {   0,  48, false, true };
        case hashString64("gm_synth_strings"    ): return {   0,  50, false, true };
        case hashString64("gm_choir"            ): return {   0,  52, false, true };

        // Brass & Woodwind
        case hashString64("gm_trumpet"          ): return {   0,  56, false, true };
        case hashString64("gm_brass"            ): return {   0,  61, false, true };
        case hashString64("gm_sax"              ): return {   0,  65, false, true };
        case hashString64("gm_clarinet"         ): return {   0,  71, false, true };
        case hashString64("gm_flute"            ): return {   0,  73, false, true };
        case hashString64("gm_pan_flute"        ): return {   0,  75, false, true };

        // Synth Lead & Pad
        case hashString64("gm_lead_square"      ): return {   0,  80, false, true };
        case hashString64("gm_lead_saw"         ): return {   0,  81, false, true };
        case hashString64("gm_pad_new_age"      ): return {   0,  88, false, true };
        case hashString64("gm_pad_warm"         ): return {   0,  89, false, true };
        case hashString64("gm_pad_poly"         ): return {   0,  90, false, true };

        // Drums (GM Bank 128)
        case hashString64("gm_drums"            ):
        case hashString64("gm_drum"             ): return { 128,   0, true , true };

        default: break;
    }


    // numeric fallback: "gm_<preset>" (e.g., "gm_12").
    if (strncmp(sound_name, "gm_", 3) == 0) {
        char* end_p = nullptr;
        long preset = strtol(sound_name + 3, &end_p, 10);
        if (end_p != sound_name + 3 && *end_p == '\0' && preset >= 0 && preset <= 127)
            return { 0, (int32_t)preset, false, true };
    }


    // direct "bank:preset" specification (e.g., "128:0" or "0:12").
    if (char const* colon = strchr(sound_name, ':')) {
        char* end_b = nullptr;
        char* end_p = nullptr;
        long bank   = strtol(sound_name, &end_b, 10);
        long preset = strtol(colon + 1 , &end_p, 10);
        if (end_b == colon && end_p != colon + 1 && *end_p == '\0' && bank >= 0 && preset >= 0 && preset <= 127)
            return { (int32_t)bank, (int32_t)preset, (bank == 128), true };
    }

    return {};
}


} // namespace GmSoundMap
} // namespace fun_groovebox