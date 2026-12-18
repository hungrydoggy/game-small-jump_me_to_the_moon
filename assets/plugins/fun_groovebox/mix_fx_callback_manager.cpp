#include "./mix_fx_callback_manager.h"

#include <inttypes.h>
#include <unordered_map>

#include <common/core/log.h>

#include "./mix_fx.h"
#include "./mix_fx_def_header.h"



namespace fun_groovebox {


using namespace fun_gate;


namespace MixFxCallbackManager {


namespace {
    struct RegistryData {
        OnMixFxLoadFunc              on_load;
        OnComputeMixFxStateBytesFunc on_compute_state_bytes;
        OnMixFxInitStateFunc         on_init_state;
        OnMixFxResetStateFunc        on_reset_state;
        OnMixFxProcessFunc           on_process;
    };
}


using std::unordered_map;

static unordered_map<MixFxTypeHash, RegistryData> g_typehash_registry_map;


void registerFuncs (
        MixFxTypeHash                type_hash,
        OnMixFxLoadFunc              on_load,
        OnComputeMixFxStateBytesFunc on_compute_state_bytes,
        OnMixFxInitStateFunc         on_init_state,
        OnMixFxResetStateFunc        on_reset_state,
        OnMixFxProcessFunc           on_process
) {
    g_typehash_registry_map[type_hash] = {
            on_load,
            on_compute_state_bytes,
            on_init_state,
            on_reset_state,
            on_process,
    };
}


MixFx* dispatchOnLoad (MixFxLoadContext* ctx, MixFxDefHeader* fx_def) {
    if (fx_def == nullptr)
        return nullptr;

    auto itr = g_typehash_registry_map.find(fx_def->type_hash);
    if (itr == g_typehash_registry_map.end() || itr->second.on_load == nullptr) {
        LOG_ERROR("cannot find OnMixFxLoadFunc --- %" PRIu64, fx_def->type_hash);
        return nullptr;
    }

    return itr->second.on_load(ctx, fx_def);
}


uint32_t dispatchOnComputeStateBytes (MixFx const* fx, uint32_t sample_rate) {
    if (fx == nullptr)
        return 0;

    auto itr = g_typehash_registry_map.find(fx->type_hash);
    if (itr == g_typehash_registry_map.end()) {
        LOG_ERROR("cannot find OnComputeMixFxStateBytesFunc --- %" PRIu64, fx->type_hash);
        return 0;
    }

    if (itr->second.on_compute_state_bytes == nullptr)
        return 0;

    return itr->second.on_compute_state_bytes(fx, sample_rate);
}


void dispatchOnInitState (MixFx const* fx, MixFxState* state, uint32_t sample_rate) {
    if (fx == nullptr)
        return;

    auto it = g_typehash_registry_map.find(fx->type_hash);
    if (it == g_typehash_registry_map.end()) {
        LOG_ERROR("cannot find OnMixFxInitStateFunc --- %" PRIu64, fx->type_hash);
        return;
    }

    if (it->second.on_init_state != nullptr)
        it->second.on_init_state(fx, state, sample_rate);
}


void dispatchOnResetState (MixFx const* fx, MixFxState* state) {
    if (fx == nullptr)
        return;

    auto it = g_typehash_registry_map.find(fx->type_hash);
    if (it == g_typehash_registry_map.end()) {
        LOG_ERROR("cannot find OnMixFxResetStateFunc --- %" PRIu64, fx->type_hash);
        return;
    }

    if (it->second.on_reset_state != nullptr)
        it->second.on_reset_state(fx, state);
}


void dispatchOnProcess (
        MixFx const* fx,
        MixFxState*  state,
        float*       interleaved_buf,
        uint32_t     frames,
        uint32_t     sample_rate
) {
    if (fx == nullptr || interleaved_buf == nullptr || frames == 0)
        return;

    auto it = g_typehash_registry_map.find(fx->type_hash);
    if (it == g_typehash_registry_map.end() || it->second.on_process == nullptr) {
        LOG_ERROR("cannot find OnMixFxProcessFunc --- %" PRIu64, fx->type_hash);
        return;
    }

    it->second.on_process(fx, state, interleaved_buf, frames, sample_rate);
}


void clear () {
    g_typehash_registry_map.clear();
}


} // namespace MixFxCallbackManager
} // namespace fun_groovebox