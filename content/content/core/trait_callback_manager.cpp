#include "./trait_callback_manager.h"

#include <inttypes.h>
#include <unordered_map>

#include <common/core/log.h>
#include <def/common/trait_def_header.h>

#include "../trait/trait.h"
#include "../object.h"



namespace fun_gate {
namespace TraitCallbackManager {


namespace {
    struct OnLoadRegistryData {
        char const* type_name;
        OnTraitLoadFunc on_load;
        uint16_t max_instances;
        OnTraitUpdateType trait_update_type;
    };


    struct OnGetSpecificUpdateFuncIdData {
        OnGetSpecificUpdateFuncIdFunc on_get_specific_update_func_id;
    };


    struct OnAddComponentPoolsData {
        OnAddComponentPoolsFunc on_add_component_pools;
    };


    struct OnAfterChildrenObjsLoadData {
        OnAfterChildrenObjsLoadFunc on_after_children_objs_load;
    };


    struct OnTraitReceiveMessageData {
        OnTraitReceiveMessageFunc on_trait_receive_message;
    };


    struct OnTraitSetActiveFuncData {
        OnTraitSetActiveFunc on_trait_set_active;
    };


    struct OnPostLoadData {
        OnTraitPostLoadFunc on_post_load;
    };
}


using std::unordered_map;

static unordered_map<TraitTypeHash, OnLoadRegistryData           > g_typehash_onloadregistry_map;
static unordered_map<TraitTypeHash, OnGetSpecificUpdateFuncIdData> g_typehash_ongetspecificupdatefuncidregistry_map;
static unordered_map<TraitTypeHash, OnAddComponentPoolsData      > g_typehash_onaddcomponentpoolsregistry_map;
static unordered_map<TraitTypeHash, OnAfterChildrenObjsLoadData  > g_typehash_onafterchildrenobjsloadregistry_map;
static unordered_map<TraitTypeHash, OnTraitReceiveMessageData    > g_typehash_ontraitreceivemessageregistry_map;
static unordered_map<TraitTypeHash, OnTraitSetActiveFuncData     > g_typehash_ontraitsetactiveregistry_map;
static unordered_map<TraitTypeHash, OnPostLoadData               > g_typehash_onpostloadregistry_map;


void registerOnLoad (char const* type_name, OnTraitLoadFunc func, uint16_t max_instances, OnTraitUpdateType trait_update_type) {
    g_typehash_onloadregistry_map[hashString64(type_name)] = { type_name, func, max_instances, trait_update_type };
}


Trait* dispatchOnLoad (ObjectLoadContext* ctx, Object* obj, ObjectDef* obj_def, TraitDefHeader* trait_def) {
    if (g_typehash_onloadregistry_map.contains(trait_def->type_hash) == false) {
        LOG_ERROR("cannot find OnTraitLoadFunc --- %s,  %" PRIu64, obj->makeObjPath().c_str(), trait_def->type_hash);
        return nullptr;
    }

    return g_typehash_onloadregistry_map[trait_def->type_hash].on_load(ctx, obj, obj_def, trait_def);
}


char const* getTypeName (TraitTypeHash type_hash) {
    if (g_typehash_onloadregistry_map.contains(type_hash) == false) {
        LOG_ERROR("cannot find type_name --- %" PRIu64, type_hash);
        return "<unregistered>";
    }

    return g_typehash_onloadregistry_map[type_hash].type_name;
}


uint16_t getMaxInstances (TraitTypeHash type_hash) {
    if (g_typehash_onloadregistry_map.contains(type_hash) == false) {
        LOG_ERROR("cannot find OnTraitUpdateType --- %" PRIu64, type_hash);
        return 0;
    }
    return g_typehash_onloadregistry_map[type_hash].max_instances;
}


OnTraitUpdateType getOnTraitUpdateType (TraitTypeHash type_hash) {
    if (g_typehash_onloadregistry_map.contains(type_hash) == false) {
        LOG_ERROR("cannot find OnTraitUpdateType --- %" PRIu64, type_hash);
        return OnTraitUpdateType::NONE;
    }
    return g_typehash_onloadregistry_map[type_hash].trait_update_type;
}


void registerOnGetSpecificUpdateFuncId (TraitTypeHash type_hash, OnGetSpecificUpdateFuncIdFunc func) {
    g_typehash_ongetspecificupdatefuncidregistry_map[type_hash] = { func };
}


void* dispatchOnGetSpecificUpdateFuncId (TraitDefHeader* trait_def) {
    if (g_typehash_ongetspecificupdatefuncidregistry_map.contains(trait_def->type_hash) == false)
        return nullptr;

    return g_typehash_ongetspecificupdatefuncidregistry_map[trait_def->type_hash].on_get_specific_update_func_id(trait_def);
}


void registerOnAddComponentPools (TraitTypeHash type_hash, OnAddComponentPoolsFunc func) {
    g_typehash_onaddcomponentpoolsregistry_map[type_hash] = { func };
}


void dispatchOnAddComponentPools (EcsWorldHandle world, TraitDefHeader* trait_def) {
    if (g_typehash_onaddcomponentpoolsregistry_map.contains(trait_def->type_hash) == false)
        return;

    return g_typehash_onaddcomponentpoolsregistry_map[trait_def->type_hash].on_add_component_pools(world, trait_def);
}


void registerOnAfterChildrenObjsLoad (TraitTypeHash type_hash, OnAfterChildrenObjsLoadFunc func) {
    g_typehash_onafterchildrenobjsloadregistry_map[type_hash] = { func };
}


bool dispatchOnAfterChildrenObjsLoad (ObjectLoadContext* ctx, Object* obj, ObjectDef* obj_def, TraitDefHeader* trait_def) {
    if (g_typehash_onafterchildrenobjsloadregistry_map.contains(trait_def->type_hash) == false)
        return true;

    return
            g_typehash_onafterchildrenobjsloadregistry_map[trait_def->type_hash].on_after_children_objs_load(
                ctx, obj, obj_def, trait_def
            );
}


void registerOnTraitReceiveMessage (TraitTypeHash type_hash, OnTraitReceiveMessageFunc func) {
    g_typehash_ontraitreceivemessageregistry_map[type_hash] = { func };
}


bool dispatchOnTraitReceiveMessage (Trait* trait, StringHash64 name, fun_tree::ParamBuffer* param_buffer) {
    if (g_typehash_ontraitreceivemessageregistry_map.contains(trait->type_hash()) == false)
        return true;

    return
            g_typehash_ontraitreceivemessageregistry_map[trait->type_hash()].on_trait_receive_message(
                trait, name, param_buffer
            );
}


void registerOnTraitSetActive (TraitTypeHash type_hash, OnTraitSetActiveFunc func) {
    g_typehash_ontraitsetactiveregistry_map[type_hash] = { func };
}


void dispatchOnTraitSetActive (Trait* trait, bool v) {
    if (g_typehash_ontraitsetactiveregistry_map.contains(trait->type_hash()) == false)
        return;

    return
            g_typehash_ontraitsetactiveregistry_map[trait->type_hash()].on_trait_set_active(
                trait, v
            );
}


void registerOnPostLoad (TraitTypeHash type_hash, OnTraitPostLoadFunc func) {
    g_typehash_onpostloadregistry_map[type_hash] = { func };
}


bool dispatchOnPostLoad (ObjectLoadContext* ctx, Object* obj, ObjectDef* obj_def, TraitDefHeader* trait_def) {
    if (g_typehash_onpostloadregistry_map.contains(trait_def->type_hash) == false)
        return true;

    return g_typehash_onpostloadregistry_map[trait_def->type_hash].on_post_load(ctx, obj, obj_def, trait_def);
}


void clear () {
    g_typehash_onloadregistry_map                 .clear();
    g_typehash_onaddcomponentpoolsregistry_map    .clear();
    g_typehash_onafterchildrenobjsloadregistry_map.clear();
    g_typehash_ontraitreceivemessageregistry_map  .clear();
}


} // namespace TraitCallbackManager
} // namespace fun_gate