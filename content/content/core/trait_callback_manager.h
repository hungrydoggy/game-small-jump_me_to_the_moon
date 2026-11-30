#pragma once

#include <common/core/log.h>
#include <common/common_types.h>



namespace fun_tree {
    struct ParamBuffer;
} // namespace fun_tree


namespace fun_gate {

struct Object;
struct ObjectDef;
struct ObjectLoadContext;
struct TraitDefHeader;

class Trait;

using OnAddComponentPoolsFunc = void (*) (EcsWorldHandle world, TraitDefHeader* trait_def);
using OnAfterChildrenObjsLoadFunc = bool (*) (ObjectLoadContext* ctx, Object* obj, ObjectDef* obj_def, TraitDefHeader* trait_def);
using OnGetSpecificUpdateFuncIdFunc = void* (*) (TraitDefHeader* trait_def);
using OnTraitLoadFunc = Trait* (*) (ObjectLoadContext* ctx, Object* obj, ObjectDef* obj_def, TraitDefHeader* trait_def);
using OnTraitPostLoadFunc = bool (*) (ObjectLoadContext* ctx, Object* obj, ObjectDef* obj_def, TraitDefHeader* trait_def);
using OnTraitReceiveMessageFunc = bool (*) (Trait* trait, StringHash64 name, fun_tree::ParamBuffer* param_buffer);
using OnTraitSetActiveFunc = void (*) (Trait* trait, bool v);

enum class OnTraitUpdateType {
    NONE,
    SHARED,
    SEPARATED,
    SPECIFIC,
};


namespace TraitCallbackManager {


void registerOnLoad (char const* type_name, OnTraitLoadFunc func, uint16_t max_instances, OnTraitUpdateType trait_update_type);
Trait* dispatchOnLoad (ObjectLoadContext* ctx, Object* obj, ObjectDef* obj_def, TraitDefHeader* trait_def);
char const* getTypeName (TraitTypeHash type_hash);
uint16_t getMaxInstances (TraitTypeHash type_hash);
OnTraitUpdateType getOnTraitUpdateType (TraitTypeHash type_hash);

void registerOnGetSpecificUpdateFuncId (TraitTypeHash type_hash, OnGetSpecificUpdateFuncIdFunc func);
void* dispatchOnGetSpecificUpdateFuncId (TraitDefHeader* trait_def);

void registerOnAddComponentPools (TraitTypeHash type_hash, OnAddComponentPoolsFunc func);
void dispatchOnAddComponentPools (EcsWorldHandle world, TraitDefHeader* trait_def);

void registerOnAfterChildrenObjsLoad (TraitTypeHash type_hash, OnAfterChildrenObjsLoadFunc func);
bool dispatchOnAfterChildrenObjsLoad (ObjectLoadContext* ctx, Object* obj, ObjectDef* obj_def, TraitDefHeader* trait_def);

void registerOnTraitReceiveMessage (TraitTypeHash type_hash, OnTraitReceiveMessageFunc func);
bool dispatchOnTraitReceiveMessage (Trait* trait, StringHash64 name, fun_tree::ParamBuffer* param_buffer);

void registerOnTraitSetActive (TraitTypeHash type_hash, OnTraitSetActiveFunc func);
void dispatchOnTraitSetActive (Trait* trait, bool v);

void registerOnPostLoad (TraitTypeHash type_hash, OnTraitPostLoadFunc func);
bool dispatchOnPostLoad (ObjectLoadContext* ctx, Object* obj, ObjectDef* obj_def, TraitDefHeader* trait_def);

void clear ();


} // namespace TraitCallbackManager
} // namespace fun_gate