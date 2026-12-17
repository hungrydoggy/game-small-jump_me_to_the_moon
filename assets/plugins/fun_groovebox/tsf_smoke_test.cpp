#include "./tsf_smoke_test.h"

#include "./tsf/tsf.h"

#include <common/engine_api.h>
#include <common/core/log.h>

namespace fun_gate {

extern EngineAPI g_engine_api;

bool TsfSmokeTest::init(char const* sf2_full_path, int gm_preset) {
#ifndef NO_GRAPHICS
    tsf_ = tsf_load_filename(sf2_full_path);
    if (tsf_ == nullptr) {
        LOG_ERROR("TsfSmokeTest: failed to load sf2 '%s'", sf2_full_path);
        return false;
    }

    AudioStreamDesc desc{};
    desc.bus           = AudioBus::BGM;
    desc.channels      = 2;
    desc.sample_rate   = 0;    // 엔진 기본 샘플레이트 따름
    desc.buffer_frames = 8192;
    desc.volume        = 0.8f;

    stream_ = g_engine_api.Audio_createStream(&desc);
    if (stream_ == 0) {
        tsf_close(tsf_);
        tsf_ = nullptr;
        return false;
    }

    sample_rate_ = g_engine_api.Audio_getStreamSampleRate(stream_);
    preset_      = gm_preset;

    tsf_set_output(tsf_, TSF_STEREO_INTERLEAVED, static_cast<int>(sample_rate_), 0.0f);
#endif  // #ifndef NO_GRAPHICS
    return true;
}

void TsfSmokeTest::update() {
#ifndef NO_GRAPHICS
    if (tsf_ == nullptr || stream_ == 0) return;

    static constexpr int kNotes[4] = { 72, 76, 79, 84 }; // C5, E5, G5, C6
    static constexpr uint32_t kTargetQueued = 2048;      // ~42ms 안전 버퍼
    static constexpr uint32_t kChunkFrames  = 256;

    float buf[kChunkFrames * 2];

    while (g_engine_api.Audio_getStreamQueuedFrames(stream_) < kTargetQueued) {
        if (rendered_frames_ >= next_note_frame_) {
            int prev_note = kNotes[(step_ + 3) & 3];
            int curr_note = kNotes[step_ & 3];
            tsf_note_off(tsf_, preset_, prev_note);
            tsf_note_on(tsf_, preset_, curr_note, 0.85f);

            step_++;
            next_note_frame_ = rendered_frames_ + (sample_rate_ / 2); // 0.5초 간격
        }

        tsf_render_float(tsf_, buf, kChunkFrames, 0);
        uint32_t pushed = g_engine_api.Audio_pushStreamFrames(stream_, buf, kChunkFrames);
        rendered_frames_ += pushed;
        if (pushed < kChunkFrames) break;
    }
#endif  // #ifndef NO_GRAPHICS
}

void TsfSmokeTest::shutdown() {
#ifndef NO_GRAPHICS
    if (stream_ != 0) {
        g_engine_api.Audio_destroyStream(stream_);
        stream_ = 0;
    }
    if (tsf_ != nullptr) {
        tsf_close(tsf_);
        tsf_ = nullptr;
    }
#endif  // #ifndef NO_GRAPHICS
}

} // namespace fun_gate