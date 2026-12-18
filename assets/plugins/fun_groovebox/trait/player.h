#pragma once

#include <stdint.h>
#include <vector>

#include <common/audio_types.h>
#include <common/common_types.h>
#include <common/core/getset.h>
#include <common/ecs/array.h>
#include <content/trait/trait.h>

#include "../mix_fx.h"



struct tsf;


namespace fun_groovebox {


class GrooveSongShared;


struct FxChainRuntime {
    struct Slot {
        MixFx const* fx           = nullptr;
        uint32_t     state_offset = UINT32_MAX; // UINT32_MAX = stateless (Gain/Pan)
    };

    std::vector<Slot   > slots;
    std::vector<uint8_t> state_storage; // 16-byte aligned base inside storage
    uint32_t             base_pad = 0;

    void init    (fun_gate::ecs::Array<MixFx*> const& fx_chain, uint32_t sample_rate);
    void reset   ();
    void process (float* interleaved_buf, uint32_t frames, uint32_t sample_rate);
    void clear   ();
};


struct GrooveTrackRuntime {
    tsf*           synth            = nullptr; // tsf_copy(song->base_sf())
    uint32_t       cursor           = 0;
    double         last_local_cycle = -1.0;
    FxChainRuntime fx_chain;
};


class GroovePlayerRuntime {
public: // constants
    static constexpr uint32_t kChunkFrames        = 256;
    static constexpr uint32_t kTargetQueuedFrames = 2048; // ~42ms @ 48kHz
    static constexpr float    kTailSilenceThresh  = 1e-4f; // ~ -80 dBFS
    static constexpr uint32_t kMaxTailSeconds     = 12;    // safety cap


public: // get/set
    GETTER(GrooveSongShared const*, song      )
    GETTER(float                  , volume    )
    GETTER(float                  , bpm       )
    GETTER(bool                   , loop      )
    GETTER(bool                   , is_playing)
    GETTER(bool                   , is_paused )
    GETTER(double                 , song_cycle)

    void volume (float v);
    void bpm    (float v);
    void loop   (bool  v);


public: // methods
    GroovePlayerRuntime  () = default;
    ~GroovePlayerRuntime ();

    GroovePlayerRuntime (GroovePlayerRuntime const&) = delete;
    GroovePlayerRuntime& operator= (GroovePlayerRuntime const&) = delete;

    bool init (
            GrooveSongShared const* song,
            fun_gate::AudioBus      audio_bus,
            float                   volume,
            bool                    loop,
            bool                    play_on_start
    );

    bool setSong   (GrooveSongShared const* song, bool auto_play = false);
    void play      ();
    void stop      ();
    void setPaused (bool paused);
    void update    ();
    void shutdown  ();

    bool exportToWav (char const* wav_path, uint32_t loop_count=1) const;


private: // vars
    GrooveSongShared const*      song_        = nullptr;
    fun_gate::AudioStreamHandle  stream_      = 0;
    fun_gate::AudioBus           audio_bus_   = fun_gate::AudioBus::BGM;
    uint32_t                     sample_rate_ = 48000;

    float volume_     = 1.f;
    float bpm_        = 120.f;
    bool  loop_       = true;
    bool  is_playing_ = false;
    bool  is_paused_  = false;

    bool     is_runtime_built_     = false;
    double   song_cycle_           = 0.0;
    double   song_length_cycles_   = 1.0;
    bool     sent_end_note_off_    = false;
    bool     tail_finished_        = false;
    uint32_t tail_rendered_frames_ = 0;
    uint32_t tail_silent_frames_   = 0;

    float    pending_buf_[kChunkFrames * 2] = {};
    uint32_t pending_offset_                = 0;
    uint32_t pending_frames_                = 0;

    std::vector<GrooveTrackRuntime> tracks_;
    std::vector<FxChainRuntime>     bus_fx_chains_;
    FxChainRuntime                  master_fx_chain_;


private: // methods
    void _releaseSongRuntime ();
    bool _buildSongRuntime (GrooveSongShared const* song);
    void _resetPlaybackState ();
    bool _flushPendingFrames ();
    void _renderOneChunk ();
    bool _pumpOneChunk ();
    void _renderTrackChunk (
            GrooveTrackRuntime& trk_rt,
            uint32_t            trk_idx,
            float*              out_buf,
            uint32_t            frames,
            double              start_song_cycle,
            double              cycles_per_frame
    );
};


class GroovePlayer : public fun_gate::Trait {
public: // static
    static constexpr fun_gate::TraitTypeHash kTypeHash = fun_gate::hashString64("GroovePlayer");


public: // get/set
    GETTER_SETTER(GroovePlayerRuntime*, runtime)

    inline float volume () const { return runtime_? runtime_->volume() : 0.f;   }
    inline void  volume (float v){ if (runtime_) runtime_->volume(v); }

    inline float bpm () const { return runtime_? runtime_->bpm() : 120.f; }
    inline void  bpm (float v){ if (runtime_) runtime_->bpm(v); }

    inline bool loop () const { return runtime_? runtime_->loop() : false; }
    inline void loop (bool v){ if (runtime_) runtime_->loop(v); }

    inline bool   isPlaying () const { return runtime_? runtime_->is_playing() : false; }
    inline bool   isPaused  () const { return runtime_? runtime_->is_paused()  : false; }
    inline double songCycle () const { return runtime_? runtime_->song_cycle() : 0.0;   }


public: // methods
    GroovePlayer () = default;

    inline fun_gate::TraitTypeHash type_hash () const override { return kTypeHash; }

    inline bool setSong (GrooveSongShared const* song, bool auto_play=false) {
        return runtime_? runtime_->setSong(song, auto_play) : false;
    }
    inline void play      ()             { if (runtime_) runtime_->play();            }
    inline void stop      ()             { if (runtime_) runtime_->stop();            }
    inline void setPaused (bool paused)  { if (runtime_) runtime_->setPaused(paused); }

    inline bool exportToWav (char const* wav_path, uint32_t loop_count=1) const {
        return runtime_? runtime_->exportToWav(wav_path, loop_count) : false;
    }


private: // vars
    GroovePlayerRuntime* runtime_ = nullptr;
};


} // namespace fun_groovebox