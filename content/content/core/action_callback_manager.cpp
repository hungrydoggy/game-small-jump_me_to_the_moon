#include "./action_callback_manager.h"

#include <inttypes.h>
#include <unordered_map>

#include <common/core/log.h>
#include <def/action/action_def_header.h>



namespace fun_gate {
namespace ActionCallbackManager {


namespace {
    struct RegistryData {
        OnActionLoadFunc on_load;
        OnComputeActionDataBytesFunc on_compute_action_data_bytes;
        OnActionToStartFunc on_action_to_start;
        OnActionToEndFunc on_action_to_end;
        OnActionUpdateFunc on_action_update;
    };
}


using std::unordered_map;

static unordered_map<ActionTypeHash, RegistryData> g_typehash_registry_map;


void registerFuncs (
        ActionTypeHash type_hash,
        OnActionLoadFunc on_load,
        OnComputeActionDataBytesFunc on_compute_action_data_bytes,
        OnActionToStartFunc on_action_to_start,
        OnActionToEndFunc on_action_to_end,
        OnActionUpdateFunc on_action_update
) {
    g_typehash_registry_map[type_hash] = {
            on_load,
            on_compute_action_data_bytes,
            on_action_to_start,
            on_action_to_end,
            on_action_update,
    };
}


Action* dispatchOnLoad (ActionLoadContext* ctx, ActionDefHeader* action_def) {
    if (g_typehash_registry_map.contains(action_def->type_hash) == false) {
        LOG_ERROR("cannot find OnActionLoadFunc --- %" PRIu64, action_def->type_hash);
        return nullptr;
    }

    return g_typehash_registry_map[action_def->type_hash].on_load(ctx, action_def);
}


uint32_t dispatchOnComputeActionDataBytes (EcsWorldHandle world, ActionDefHeader* action_def) {
    if (g_typehash_registry_map.contains(action_def->type_hash) == false) {
        LOG_ERROR("cannot find OnComputeActionDataBytesFunc --- %" PRIu64, action_def->type_hash);
        return 0;
    }

    return g_typehash_registry_map[action_def->type_hash].on_compute_action_data_bytes(world, action_def);
}


void dispatchOnActionToStartFunc (Object* owner, Action* action, ActionData* data) {
    if (g_typehash_registry_map.contains(action->type_hash) == false) {
        LOG_ERROR("cannot find OnActionToStartFunc --- %" PRIu64, action->type_hash);
        return;
    }

    return g_typehash_registry_map[action->type_hash].on_action_to_start(owner, action, data);
}


void dispatchOnActionToEndFunc (Object* owner, Action* action, ActionData* data) {
    if (g_typehash_registry_map.contains(action->type_hash) == false) {
        LOG_ERROR("cannot find OnActionToEndFunc --- %" PRIu64, action->type_hash);
        return;
    }

    return g_typehash_registry_map[action->type_hash].on_action_to_end(owner, action, data);
}


float dispatchOnActionUpdateFunc (Object* owner, Action* action, ActionData* data, float delta_time) {
    if (g_typehash_registry_map.contains(action->type_hash) == false) {
        LOG_ERROR("cannot find OnActionUpdateFunc --- %" PRIu64, action->type_hash);
        return 0.f;
    }

    return g_typehash_registry_map[action->type_hash].on_action_update(owner, action, data, delta_time);
}


void clear () {
    g_typehash_registry_map.clear();
}


} // namespace ActionCallbackManager
} // namespace fun_gate