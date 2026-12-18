#include "./player.h"

#include <stdio.h>
#include <string.h>

#include <common/core/log.h>
#include <common/core/math.h>
#include <common/ecs/stack_allocator.h>
#include <common/engine_api.h>

#include "../mix_fx_callback_manager.h"
#include "./song_shared.h"

#ifndef NO_GRAPHICS
#include "../tsf/tsf.h"
#endif



using namespace fun_gate;


namespace fun_gate {
    extern EngineAPI g_engine_api;
}


namespace fun_groovebox {


namespace {
    static inline uint32_t __alignUp16 (uint32_t v) {
        return (v + 15u) & ~15u;
    }

    static inline void __writeU16LE (uint8_t* dst, uint16_t v) {
        dst[0] = (uint8_t)(v & 0xFFu);
        dst[1] = (uint8_t)((v >> 8) & 0xFFu);
    }

    static inline void __writeU32LE (uint8_t* dst, uint32_t v) {
        dst[0] = (uint8_t)(v & 0xFFu);
        dst[1] = (uint8_t)((v >> 8) & 0xFFu);
        dst[2] = (uint8_t)((v >> 16) & 0xFFu);
        dst[3] = (uint8_t)((v >> 24) & 0xFFu);
    }

    static void __buildWavHeader (uint8_t out[44], uint32_t sample_rate, uint16_t channels, uint32_t data_bytes) {
        uint16_t const bits_per_sample = 16;
        uint16_t const block_align     = (uint16_t)(channels * (bits_per_sample / 8));
        uint32_t const byte_rate       = sample_rate * block_align;

        memcpy(out +  0, "RIFF", 4);
        __writeU32LE(out +  4, 36u + data_bytes);
        memcpy(out +  8, "WAVE", 4);
        memcpy(out + 12, "fmt ", 4);
        __writeU32LE(out + 16, 16u);            // PCM chunk size
        __writeU16LE(out + 20, 1u);             // PCM format
        __writeU16LE(out + 22, channels);
        __writeU32LE(out + 24, sample_rate);
        __writeU32LE(out + 28, byte_rate);
        __writeU16LE(out + 32, block_align);
        __writeU16LE(out + 34, bits_per_sample);
        memcpy(out + 36, "data", 4);
        __writeU32LE(out + 40, data_bytes);
    }
}


// =========================================================================
// FxChainRuntime
// =========================================================================
void FxChainRuntime::init (ecs::Array<MixFx*> const& fx_chain, uint32_t sample_rate) {
    clear();

    if (fx_chain.len == 0)
        return;

    slots.resize(fx_chain.len);
    uint32_t total_bytes = 0;

    for (uint32_t fi = 0; fi < fx_chain.len; ++fi) {
        MixFx const* fx = fx_chain[fi];
        slots[fi].fx = fx;

        uint32_t const bytes = MixFxCallbackManager::dispatchOnComputeStateBytes(fx, sample_rate);
        if (bytes > 0) {
            total_bytes            = __alignUp16(total_bytes);
            slots[fi].state_offset = total_bytes;
            total_bytes           += bytes;
        } else {
            slots[fi].state_offset = UINT32_MAX;
        }
    }

    if (total_bytes > 0) {
        state_storage.assign((size_t)total_bytes + 16u, 0);
        uintptr_t const raw_addr     = reinterpret_cast<uintptr_t>(state_storage.data());
        uintptr_t const aligned_addr = (raw_addr + 15u) & ~(uintptr_t)15u;
        base_pad = (uint32_t)(aligned_addr - raw_addr);
    }

    uint8_t* base = state_storage.empty() ? nullptr : (state_storage.data() + base_pad);
    for (auto const& slot : slots) {
        if (slot.state_offset != UINT32_MAX && base != nullptr) {
            auto* st = reinterpret_cast<MixFxState*>(base + slot.state_offset);
            MixFxCallbackManager::dispatchOnInitState(slot.fx, st, sample_rate);
        }
    }
}


void FxChainRuntime::reset () {
    if (state_storage.empty())
        return;

    uint8_t* base = state_storage.data() + base_pad;
    for (auto const& slot : slots) {
        if (slot.state_offset != UINT32_MAX) {
            auto* st = reinterpret_cast<MixFxState*>(base + slot.state_offset);
            MixFxCallbackManager::dispatchOnResetState(slot.fx, st);
        }
    }
}


void FxChainRuntime::process (float* interleaved_buf, uint32_t frames, uint32_t sample_rate) {
    if (slots.empty() || interleaved_buf == nullptr || frames == 0)
        return;

    uint8_t* base = state_storage.empty() ? nullptr : (state_storage.data() + base_pad);
    for (auto const& slot : slots) {
        MixFxState* st = (slot.state_offset != UINT32_MAX && base != nullptr)
                ? reinterpret_cast<MixFxState*>(base + slot.state_offset)
                : nullptr;
        MixFxCallbackManager::dispatchOnProcess(slot.fx, st, interleaved_buf, frames, sample_rate);
    }
}


void FxChainRuntime::clear () {
    slots.clear();
    state_storage.clear();
    base_pad = 0;
}


// =========================================================================
// GroovePlayerRuntime
// =========================================================================
GroovePlayerRuntime::~GroovePlayerRuntime () {
    shutdown();
}


void GroovePlayerRuntime::volume (float v) {
    volume_ = math::max(v, 0.f);
}


void GroovePlayerRuntime::bpm (float v) {
    if (v > 1.f)
        bpm_ = v;
}


void GroovePlayerRuntime::loop (bool v) {
    loop_ = v;
}


bool GroovePlayerRuntime::init (
        GrooveSongShared const* song,
        AudioBus                audio_bus,
        float                   volume,
        bool                    loop,
        bool                    play_on_start
) {
    shutdown();

    audio_bus_ = audio_bus;
    volume_    = math::max(volume, 0.f);
    loop_      = loop;

#ifndef NO_GRAPHICS
    AudioStreamDesc desc{};
    desc.bus           = audio_bus_;
    desc.channels      = 2;
    desc.sample_rate   = 0;    // follow platform ma_engine sample rate
    desc.buffer_frames = 8192; // ~170ms @ 48kHz
    desc.volume        = 1.f;  // volume_ is applied cleanly in mixer

    stream_ = g_engine_api.Audio_createStream(&desc);
    if (stream_ == 0) {
        LOG_ERROR("GroovePlayerRuntime::init failed Audio_createStream");
        return false;
    }

    uint32_t sr = g_engine_api.Audio_getStreamSampleRate(stream_);
    sample_rate_ = (sr > 0)? sr : 48000;
#endif

    song_             = song;
    is_runtime_built_ = false;
    if (song_)
        bpm_ = (song_->bpm() > 1.f)? song_->bpm() : 120.f;
    
    if (play_on_start && song_) {
        play();
        if (is_runtime_built_ == false) {
            shutdown();
            return false;
        }
    }

    return true;
}


bool GroovePlayerRuntime::setSong (GrooveSongShared const* song, bool auto_play) {
    stop();
    _releaseSongRuntime();

    song_             = song;
    is_runtime_built_ = false;
    if (song == nullptr)
        return true;

    bpm_ = (song_->bpm() > 1.f) ? song_->bpm() : 120.f;

    if (auto_play) {
        play();
        return is_runtime_built_;
    }

    return true;
}


void GroovePlayerRuntime::play () {
    if (song_ == nullptr)
        return;

    if (is_runtime_built_ == false) {
        if (_buildSongRuntime(song_) == false)
            return;
    } else {
        _resetPlaybackState();
    }

    is_playing_ = true;
    is_paused_  = false;
}


void GroovePlayerRuntime::stop () {
    is_playing_ = false;
    is_paused_  = false;
    _resetPlaybackState();
}


void GroovePlayerRuntime::setPaused (bool paused) {
    if (is_playing_ == false)
        return;

    is_paused_ = paused;
}


void GroovePlayerRuntime::shutdown () {
    is_playing_ = false;
    is_paused_  = false;
    _releaseSongRuntime();

#ifndef NO_GRAPHICS
    if (stream_ != 0) {
        g_engine_api.Audio_destroyStream(stream_);
        stream_ = 0;
    }
#endif
}


bool GroovePlayerRuntime::exportToWav (char const* wav_path, uint32_t loop_count) const {
#ifndef NO_GRAPHICS
    if (wav_path == nullptr || wav_path[0] == '\0' || song_ == nullptr) {
        LOG_ERROR("GroovePlayerRuntime::exportToWav invalid args or null song");
        return false;
    }

    uint32_t const loops = (loop_count > 0)? loop_count : 1u;

    // configure an offline-only runtime without a stream (does not affect current real-time playback state).
    GroovePlayerRuntime offline;
    offline.sample_rate_ = (sample_rate_ > 0)? sample_rate_ : 48000u;
    offline.bpm_         = (bpm_ > 1.f)? bpm_ : 120.f;
    offline.volume_      = volume_;
    offline.loop_        = false;

    if (offline._buildSongRuntime(song_) == false) {
        LOG_ERROR("GroovePlayerRuntime::exportToWav failed _buildSongRuntime");
        return false;
    }


    // play for the specified number of loops, then automatically send NoteOff + stop on tail silence detection.
    offline.song_length_cycles_ *= (double)loops;

    FILE* fp = nullptr;
#if defined(_WINDOWS)
    if (fopen_s(&fp, wav_path, "wb") != 0)
        fp = nullptr;
#else
    fp = fopen(wav_path, "wb");
#endif
    if (fp == nullptr) {
        LOG_ERROR("GroovePlayerRuntime::exportToWav cannot open file --- %s", wav_path);
        return false;
    }

    uint8_t header[44] = {};
    if (fwrite(header, 1, sizeof(header), fp) != sizeof(header)) {
        fclose(fp);
        LOG_ERROR("GroovePlayerRuntime::exportToWav failed to write header --- %s", wav_path);
        return false;
    }

    int16_t  pcm16[kChunkFrames * 2];
    uint64_t total_frames = 0;

    while (offline.tail_finished_ == false) {
        offline._renderOneChunk();

        for (uint32_t s=0; s<kChunkFrames * 2u; ++s) {
            float const clamped = math::clamp(offline.pending_buf_[s], -1.f, 1.f);
            float const scaled  = clamped * 32767.f;
            int32_t     iv      = (int32_t)((scaled >= 0.f)? (scaled + 0.5f) : (scaled - 0.5f));
            if (iv < -32768) iv = -32768;
            if (iv >  32767) iv =  32767;
            pcm16[s] = (int16_t)iv;
        }

        if (fwrite(pcm16, sizeof(int16_t), kChunkFrames * 2u, fp) != kChunkFrames * 2u) {
            fclose(fp);
            LOG_ERROR("GroovePlayerRuntime::exportToWav write failed --- %s", wav_path);
            return false;
        }

        total_frames += kChunkFrames;

        // guard against the standard WAV (RIFF 32-bit) 4GB limit.
        if (total_frames * 4ull >= 0xFFFF0000ull)
            break;
    }

    uint32_t const data_bytes = (uint32_t)(total_frames * 2u * sizeof(int16_t));
    __buildWavHeader(header, offline.sample_rate_, 2u, data_bytes);

    fseek(fp, 0, SEEK_SET);
    fwrite(header, 1, sizeof(header), fp);
    fclose(fp);

    LOG(
            "GroovePlayerRuntime::exportToWav done --- %s (%.2fs, %uHz, loops:%u)",
            wav_path,
            (double)total_frames / (double)offline.sample_rate_,
            offline.sample_rate_,
            loops
    );
    return true;
#else
    return false;
#endif
}


void GroovePlayerRuntime::_releaseSongRuntime () {

    for (auto& trk : tracks_) {
#ifndef NO_GRAPHICS
        if (trk.synth != nullptr) {
            tsf_close(trk.synth);
            trk.synth = nullptr;
        }
#endif
        trk.fx_chain.clear();
    }
    tracks_.clear();


    for (auto& bus_fx : bus_fx_chains_)
        bus_fx.clear();
    bus_fx_chains_.clear();


    master_fx_chain_.clear();
    is_runtime_built_ = false;
    song_             = nullptr;
}


bool GroovePlayerRuntime::_buildSongRuntime (GrooveSongShared const* song) {
    song_ = song;

    auto const& buses  = song->buses();
    auto const& tracks = song->tracks();

    // MixBus FX states
    bus_fx_chains_.resize(buses.len);
    for (uint32_t bi=0; bi<buses.len; ++bi)
        bus_fx_chains_[bi].init(buses[bi].fx_chain, sample_rate_);

    // Master FX chain
    master_fx_chain_.init(song->master_fx_chain(), sample_rate_);

    // per-track tsf_copy instances & insert FX chains
    song_length_cycles_ = 1.0;
    tracks_.resize(tracks.len);


    for (uint32_t ti=0; ti<tracks.len; ++ti) {
        auto const& trk_shared = tracks [ti];
        auto&       trk_rt     = tracks_[ti];

        if (trk_shared.total_cycles > song_length_cycles_)
            song_length_cycles_ = trk_shared.total_cycles;

#ifndef NO_GRAPHICS
        tsf* base_sf = song->base_sf();
        if (base_sf == nullptr) {
            LOG_ERROR("GroovePlayerRuntime::_buildSongRuntime base_sf is null");
            _releaseSongRuntime();
            return false;
        }

        trk_rt.synth = tsf_copy(base_sf);
        if (trk_rt.synth == nullptr) {
            LOG_ERROR("GroovePlayerRuntime::_buildSongRuntime tsf_copy failed");
            _releaseSongRuntime();
            return false;
        }
        tsf_set_output(trk_rt.synth, TSF_STEREO_INTERLEAVED, (int)sample_rate_, 0.f);
#endif

        trk_rt.cursor           = 0;
        trk_rt.last_local_cycle = -1.0;
        trk_rt.fx_chain.init(trk_shared.fx_chain, sample_rate_);
    }

    is_runtime_built_ = true;
    _resetPlaybackState();
    return true;
}


void GroovePlayerRuntime::_resetPlaybackState () {
    song_cycle_           = 0.0;
    sent_end_note_off_    = false;
    tail_finished_        = false;
    tail_rendered_frames_ = 0;
    tail_silent_frames_   = 0;
    pending_offset_       = 0;
    pending_frames_       = 0;

    for (auto& trk : tracks_) {
#ifndef NO_GRAPHICS
        if (trk.synth)
            tsf_reset(trk.synth);
#endif
        trk.cursor           =  0;
        trk.last_local_cycle = -1.0;
        trk.fx_chain.reset();
    }

    for (auto& bus_fx : bus_fx_chains_)
        bus_fx.reset();

    master_fx_chain_.reset();
}


void GroovePlayerRuntime::update () {
#ifndef NO_GRAPHICS
    if (is_playing_ == false || is_paused_ || song_ == nullptr || stream_ == 0)
        return;

    while (is_playing_ && g_engine_api.Audio_getStreamQueuedFrames(stream_) < kTargetQueuedFrames) {
        if (_flushPendingFrames() == false)
            break;

        if (tail_finished_) {
            is_playing_ = false;
            break;
        }

        if (_pumpOneChunk() == false)
            break;
    }

    if (is_playing_ && tail_finished_ && pending_frames_ == 0)
        is_playing_ = false;
#endif
}


bool GroovePlayerRuntime::_flushPendingFrames () {
#ifndef NO_GRAPHICS
    if (pending_frames_ == 0)
        return true;

    uint32_t const pushed =
            g_engine_api.Audio_pushStreamFrames(
                stream_,
                pending_buf_ + (size_t)pending_offset_ * 2u,
                pending_frames_
            );
    pending_offset_ += pushed;
    pending_frames_ -= pushed;

    if (pending_frames_ == 0) {
        pending_offset_ = 0;
        return true;
    }
    return false;
#else
    pending_offset_ = 0;
    pending_frames_ = 0;
    return false;
#endif
}


void GroovePlayerRuntime::_renderOneChunk () {
#ifndef NO_GRAPHICS
    auto& buses  = song_->buses ();
    auto& tracks = song_->tracks();

    float  const bpc              = (song_->beats_per_cycle() > 0.f)? song_->beats_per_cycle() : 4.f;
    double const cycles_per_frame = (double)bpm_ / (60.0 * (double)bpc * (double)sample_rate_);
    double const chunk_start_cyc  = song_cycle_;

    float* master_buf = pending_buf_;
    float  track_buf[kChunkFrames * 2];
    memset(master_buf, 0, sizeof(pending_buf_));


    // borrow a single chunk of temporary mixing buffer for MixBus from FrameAllocator.
    ecs::ScopedMarker frame_mark(g_engine_api.get_FrameAllocator());
    float* bus_scratch = nullptr;
    if (buses.len > 0) {
        size_t const bus_floats = (size_t)buses.len * kChunkFrames * 2u;
        bus_scratch = (float*)g_engine_api.FrameAllocator_push(bus_floats * sizeof(float));
        memset(bus_scratch, 0, bus_floats * sizeof(float));
    }


    // non-looping song tail check
    bool const past_end = (loop_ == false && chunk_start_cyc >= song_length_cycles_);
    if (past_end && sent_end_note_off_ == false) {
        for (auto& trk : tracks_) {
            if (trk.synth != nullptr)
                tsf_note_off_all(trk.synth);
        }
        sent_end_note_off_    = true;
        tail_rendered_frames_ = 0;
        tail_silent_frames_   = 0;
    }


    // render each track -> track FX -> route to target bus & send buses
    for (uint32_t ti=0; ti<tracks.len; ++ti) {
        auto const& trk_shared = tracks [ti];
        auto&       trk_rt     = tracks_[ti];

        if (past_end)
            tsf_render_float(trk_rt.synth, track_buf, (int)kChunkFrames, 0);
        else
            _renderTrackChunk(trk_rt, ti, track_buf, kChunkFrames, chunk_start_cyc, cycles_per_frame);

        // track volume
        if (trk_shared.volume != 1.f) {
            float const v = trk_shared.volume;
            for (uint32_t s=0; s<kChunkFrames * 2u; ++s)
                track_buf[s] *= v;
        }

        // track insert FX chain
        trk_rt.fx_chain.process(track_buf, kChunkFrames, sample_rate_);

        // dry destination: master or group MixBus
        float* dst_buf =
                (trk_shared.target_bus_idx >= 0 && (uint32_t)trk_shared.target_bus_idx < buses.len)?
                    (bus_scratch + (size_t)trk_shared.target_bus_idx * kChunkFrames * 2u):
                    master_buf;

        for (uint32_t s=0; s<kChunkFrames * 2u; ++s)
            dst_buf[s] += track_buf[s];

        // post-FX parallel sends
        for (uint32_t si=0; si<trk_shared.sends.len; ++si) {
            auto& snd = trk_shared.sends[si];
            if (snd.bus_idx >= buses.len || snd.amount <= 0.f)
                continue;

            float* send_buf = bus_scratch + (size_t)snd.bus_idx * kChunkFrames * 2u;
            float const amt = snd.amount;
            for (uint32_t s=0; s<kChunkFrames * 2u; ++s)
                send_buf[s] += track_buf[s] * amt;
        }
    }

    // process each MixBus FX chain -> accumulate into master_buf
    for (uint32_t bi=0; bi<buses.len; ++bi) {
        float* bus_buf = bus_scratch + (size_t)bi * kChunkFrames * 2u;
        bus_fx_chains_[bi].process(bus_buf, kChunkFrames, sample_rate_);

        for (uint32_t s=0; s<kChunkFrames * 2u; ++s)
            master_buf[s] += bus_buf[s];
    }

    // Master FX chain
    master_fx_chain_.process(master_buf, kChunkFrames, sample_rate_);

    // safety soft-clipper (tanhf) + peak metering (accurate tail detection even when volume_ is 0) + player output volume.
    float const out_vol = volume_;
    float       peak    = 0.f;
    for (uint32_t s=0; s<kChunkFrames * 2u; ++s) {
        float const clipped = tanhf(master_buf[s]);
        float const mag     = fabsf(clipped);
        if (mag > peak)
            peak = mag;
        master_buf[s] = clipped * out_vol;
    }


    // advance by exactly the rendered kChunkFrames.
    song_cycle_ += (double)kChunkFrames * cycles_per_frame;
    pending_offset_ = 0;
    pending_frames_ = kChunkFrames;

    if (past_end) {
        tail_rendered_frames_ += kChunkFrames;
        if (peak < kTailSilenceThresh)
            tail_silent_frames_ += kChunkFrames;
        else
            tail_silent_frames_ = 0;

        uint32_t const hold_frames = (sample_rate_ > 0)? (sample_rate_ / 5u             ) : 9600u;  // ~200ms 연속 무음
        uint32_t const max_frames  = (sample_rate_ > 0)? (sample_rate_ * kMaxTailSeconds) : (48000u * kMaxTailSeconds);
        if (tail_silent_frames_ >= hold_frames || tail_rendered_frames_ >= max_frames)
            tail_finished_ = true;
    }
#endif  // #ifndef NO_GRAPHICS
}


bool GroovePlayerRuntime::_pumpOneChunk () {
#ifndef NO_GRAPHICS
    _renderOneChunk();
    return _flushPendingFrames();
#else  // #ifndef NO_GRAPHICS
    return false;
#endif  // #ifndef NO_GRAPHICS
}


void GroovePlayerRuntime::_renderTrackChunk (
        GrooveTrackRuntime& trk_rt,
        uint32_t            trk_idx,
        float*              out_buf,
        uint32_t            frames,
        double              start_song_cycle,
        double              cycles_per_frame
) {
#ifndef NO_GRAPHICS
    auto const& trk    = song_->tracks()[trk_idx];
    auto const& events = trk.events;
    double const trk_len = (trk.total_cycles > 0.0) ? trk.total_cycles : 1.0;

    if (events.len == 0) {
        tsf_render_float(trk_rt.synth, out_buf, (int)frames, 0);
        return;
    }

    auto trigger_event = [&](GrooveTrackEvent const& ev) {
        if (ev.is_note_on)
            tsf_note_on(trk_rt.synth, trk.preset_index, ev.midi_note, ev.velocity);
        else
            tsf_note_off(trk_rt.synth, trk.preset_index, ev.midi_note);
    };

    uint32_t rendered      = 0;
    double   cur_song_cyc  = start_song_cycle;

    while (rendered < frames) {
        uint32_t const remaining = frames - rendered;
        double const   cur_local = fmod(cur_song_cyc, trk_len);

        // wrapped to a new loop cycle: flush any trailing events (NoteOff) & reset cursor
        if (cur_local < trk_rt.last_local_cycle) {
            while (trk_rt.cursor < events.len)
                trigger_event(events[trk_rt.cursor++]);

            if (loop_ == false && cur_song_cyc >= song_length_cycles_) {
                tsf_render_float(trk_rt.synth, out_buf + rendered * 2u, (int)remaining, 0);
                break;
            }
            trk_rt.cursor = 0;
        }
        trk_rt.last_local_cycle = cur_local;

        // cap this sub-step so we don't cross the loop boundary in one render call
        double const dist_to_wrap = trk_len - cur_local;
        uint32_t step_frames      = remaining;
        double   step_end_local   = cur_local + (double)remaining * cycles_per_frame;

        if (step_end_local >= trk_len) {
            uint32_t const frames_to_wrap = (uint32_t)ceil(dist_to_wrap / cycles_per_frame);
            step_frames    = (frames_to_wrap > 0 && frames_to_wrap < remaining) ? frames_to_wrap : remaining;
            step_end_local = trk_len;
        }

        // check next scheduled event inside [cur_local, step_end_local)
        if (trk_rt.cursor < events.len) {
            double const ev_cyc = events[trk_rt.cursor].cycle;

            // due right now -> fire all simultaneous events at this timestamp
            if (ev_cyc <= cur_local + 1e-9) {
                while (trk_rt.cursor < events.len && events[trk_rt.cursor].cycle <= cur_local + 1e-9)
                    trigger_event(events[trk_rt.cursor++]);
                continue;
            }

            // due inside this sub-step -> render up to the exact sample first
            if (ev_cyc < step_end_local) {
                uint32_t frames_until_ev = (uint32_t)((ev_cyc - cur_local) / cycles_per_frame);
                if (frames_until_ev == 0) {
                    double const batch_t = ev_cyc;
                    while (trk_rt.cursor < events.len && events[trk_rt.cursor].cycle <= batch_t + 1e-9)
                        trigger_event(events[trk_rt.cursor++]);
                    continue;
            }
                if (frames_until_ev < step_frames)
                    step_frames = frames_until_ev;
            }
        }

        tsf_render_float(trk_rt.synth, out_buf + rendered * 2u, (int)step_frames, 0);
        rendered     += step_frames;
        cur_song_cyc += (double)step_frames * cycles_per_frame;
    }
#endif
}


} // namespace fun_groovebox