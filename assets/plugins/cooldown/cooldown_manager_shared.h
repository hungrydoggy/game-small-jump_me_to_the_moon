#pragma once

#include "common/common_types.h"
#include "common/ecs/stack_allocator.h"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <common/core/getset.h>
#include <common/core/rectangle.h>
#include <common/ecs/fixed_hash_map.h>
#include <content/trait/trait.h>



using namespace fun_gate;

struct Cooldown;
struct CooldownManagerDef;


class CooldownManagerShared {
public: // methods
    CooldownManagerShared () = default;

    inline Cooldown* findCooldown (StringHash64 name_hash, uint32_t* out_idx=nullptr) const {
        auto cd_pp = cooldown_map_.find(name_hash, out_idx);
        if (cd_pp == nullptr)
            return nullptr;

        return *cd_pp;
    }

    inline Cooldown* findCooldown (char const* name, uint32_t* out_idx=nullptr) const {
        return findCooldown(hashString64(name), out_idx);
    }

    inline uint32_t count () const { return cooldown_map_.count; }

    template <class Func, class UserDataType=void>
    void forEach (Func&& func, UserDataType* user_data=nullptr) const {
        cooldown_map_.forEach(func, user_data);
    }

    bool load (ecs::StackAllocator* world_alloc, CooldownManagerDef* def);


private: // vars
    ecs::FixedHashMap<StringHash64, Cooldown*> cooldown_map_;
};