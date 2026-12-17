// content/plugins/fun_groovebox/tsf_smoke_test.h
#pragma once
#include <stdint.h>
#include <common/audio_types.h>

struct tsf;

namespace fun_gate {

class TsfSmokeTest {
public:
    bool init     (char const* sf2_full_path, int gm_preset = 12); // 12 = GM Marimba
    void update   ();                                              // 매 프레임 호출
    void shutdown ();

private:
    tsf*              tsf_              = nullptr;
    AudioStreamHandle stream_           = 0;
    uint32_t          sample_rate_      = 48000;
    int               preset_           = 12;
    uint64_t          rendered_frames_  = 0;
    uint64_t          next_note_frame_  = 0;
    int               step_             = 0;
};

} // namespace fun_gate