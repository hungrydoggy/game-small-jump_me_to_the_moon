#pragma once

#include <common/ecs/growable_array.h>
#include <common/op/ecs_string.h>
#include <common/engine_api.h>
#include <def/action/action_value_setter_def.h>
#include <def/action/common.h>
#include <def/core/rel_string.h>

#include "../object.h"
#include "./action_value_setter.h"



namespace fun_gate {


extern EngineAPI g_engine_api;


namespace ActionValueSetterOp {


namespace {
    template <class T, int kSize>
    struct SetValueFuncUserData_byValue {
        T value[kSize];
    };

    template <class T, int kSize>
    static void __setActionValue_byValue (T* out_val, Object* owner, void* user_data) {
        auto ud = (SetValueFuncUserData_byValue<T, kSize>*)user_data;
        memcpy(out_val, ud->value, sizeof(T) * kSize);
    }


    struct SetValueFuncUserData_byDataKeyPath {
        ecs::String data_key_path;
    };

    template <class T, int kSize>
    static void __setActionValue_byDataKeyPath (T* out_val, Object* owner, void* user_data) {
        auto ud = (SetValueFuncUserData_byDataKeyPath*)user_data;

        // split
        auto frame_alloc = g_engine_api.get_FrameAllocator();
        ecs::ScopedMarker frame_scoped(frame_alloc);
        ecs::GrowableArray<ecs::String> splited;
        ecs::StringOp::split(&splited, 2, frame_alloc, ud->data_key_path.ptr, ud->data_key_path.len, ":", 1);
        if (splited.count > 2) {
            LOG_ERROR("invalid data_key_path format --- ex: <path>:<data_key>");
            return;
        }

        // find target
        Object* target = owner;
        if (splited.count == 2)
            target = owner->findByPath(splited[0].ptr);

        // get data
        auto& data = target->data_map().get(splited[splited.count - 1].ptr);

        if (kSize == 1) {
            // set
            *out_val = data.as<float>();

        }else {
            if (data.is<vector<SceneVar>>() == false) {
                LOG_ERROR("Invalid data format. requires 'vector<SceneVar>' --- %s", ud->data_key_path.ptr);
                return;
            }
            auto& value = *data.p<vector<SceneVar>>();
            if (value.size() < kSize) {
                LOG_ERROR("Invalid data format: requires 'vector<SceneVar>' (size >= %d) --- %s", kSize, ud->data_key_path.ptr);
                return;
            }

            // set
            for (int vi=0; vi<kSize; ++vi)
                out_val[vi] = value[vi].as<float>();
        }
    }
} // namespace


template <class T, int kSize>
void build (
        ActionValueSetter<T, kSize>* self,
        EcsWorldHandle world,
        ActionValueSetterDef const& value_setter,
        RelString const& data_key_path,
        T* value
) {

    if (value_setter.set_value_func.isValid() == false) {
        if (data_key_path.len <= 0) {
            // case: by value
            self->set_value_func = __setActionValue_byValue<T, kSize>;
            self->make_user_data_func = nullptr;
            auto ud =
                    new
                        (g_engine_api.World_pushStackAllocator(world, sizeof(SetValueFuncUserData_byValue<T, kSize>)))
                        SetValueFuncUserData_byValue<T, kSize>{};
            self->set_value_func_user_data = ud;
            for (int vi=0; vi<kSize; ++vi)
                ud->value[vi] = value[vi];

        }else {
            // case: by data_key_path
            self->set_value_func = __setActionValue_byDataKeyPath<T, kSize>;
            self->make_user_data_func = nullptr;
            auto ud =
                    new
                        (g_engine_api.World_pushStackAllocator(world, sizeof(SetValueFuncUserData_byDataKeyPath)))
                        SetValueFuncUserData_byDataKeyPath{};
            self->set_value_func_user_data = ud;
            ecs::StringOp::set(
                    &ud->data_key_path,
                    g_engine_api.World_getStackAllocator(world),
                    data_key_path.ptr.get(),
                    data_key_path.len
            );
        }
    }else {
        // case: by function
        auto& v_cci = value_setter.set_value_func;
        self->set_value_func =
                (OnSetActionValueFunc<T>)fun_tree::CodeSetRegistry::getCode(v_cci.path_hash, v_cci.index);

        if (value_setter.make_user_data_func.isValid()) {
            auto& d_cci = value_setter.make_user_data_func;
            self->make_user_data_func =
                    (OnMakeActionValueUserDataFunc)fun_tree::CodeSetRegistry::getCode(d_cci.path_hash, d_cci.index);
        }
    }
}


template <class T, int kSize>
void set (T* out_val, ActionValueSetter<T, kSize>* self, Object* owner) {
    
    if (self->make_user_data_func)
        self->set_value_func_user_data = self->make_user_data_func(owner);
    self->set_value_func(out_val, owner, self->set_value_func_user_data);
}


}  // namespace ActionOp
} // namespace fun_gate