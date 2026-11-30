#include "./view_callback_manager.h"

#include <inttypes.h>
#include <unordered_map>

#include <common/core/log.h>
#include <def/view/view_def_header.h>

#include "../object_load_context.h"



namespace fun_gate {
namespace ViewCallbackManager {


namespace {
    struct RegistryData {
        char const* view_type;
        OnAddViewComponentFunc on_add_view_component;
        OnGetSpecificUpdateFuncIdFunc on_get_specific_update_func_id;
    };
}


using std::unordered_map;

static unordered_map<ViewTypeHash, RegistryData> g_typehash_registry_map;


void registerFuncs (
        char const* view_type,
        OnAddViewComponentFunc on_add_view_component,
        OnGetSpecificUpdateFuncIdFunc on_get_specific_update_func_id
) {
    g_typehash_registry_map[hashString64(view_type)] = {
            view_type,
            on_add_view_component,
            on_get_specific_update_func_id,
    };
}


bool dispatchOnAddViewComponent (GpuTaskRunnerHandle runner, ViewDefLoadInfo* vdinf) {
    if (g_typehash_registry_map.contains(vdinf->view_def->view_type_hash) == false) {
        LOG_ERROR("cannot find OnViewLoadFunc --- %" PRIu64, vdinf->view_def->view_type_hash);
        return false;
    }

    return g_typehash_registry_map[vdinf->view_def->view_type_hash].on_add_view_component(runner, vdinf);
}


void* dispatchOnGetSpecificUpdateFuncId (TraitDefHeader* trait_def) {
    auto view_def = (ViewDefHeader*)trait_def;
    if (g_typehash_registry_map.contains(view_def->view_type_hash) == false) {
        LOG_ERROR("cannot find OnViewLoadFunc --- %" PRIu64, view_def->view_type_hash);
        return nullptr;
    }

    return g_typehash_registry_map[view_def->view_type_hash].on_get_specific_update_func_id(trait_def);
}


char const* getViewTypeName (ViewTypeHash view_type_hash) {
    if (g_typehash_registry_map.contains(view_type_hash) == false) {
        LOG_ERROR("cannot find view_type_name --- %" PRIu64, view_type_hash);
        return "<unregistered>";
    }

    return g_typehash_registry_map[view_type_hash].view_type;
}


void clear () {
    g_typehash_registry_map.clear();
}


} // namespace ViewCallbackManager
} // namespace fun_gate