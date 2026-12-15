#pragma once

#include <common/core/getset.h>
#include <common/ecs/array.h>
#include <common/ecs/stack_allocator.h>
#include <content/trait/trait.h>

#include "./cooldown.h"



using namespace fun_gate;

struct CooldownManagerDef;

class CooldownManagerShared;


struct CooldownData {
    float time_scale   = 1.f;
    float elapsed_time = 0.f;
};


class CooldownManager : public Trait {
public: // get/set
    GETTER(CooldownManagerShared const*, shared)


public: // methods
    CooldownManager () = default;

    virtual TraitTypeHash type_hash () const override {
        return hashString64("CooldownManager");
    }

    inline bool startCooldown (char const* name) {
        return startCooldown(hashString64(name));
    }
    bool startCooldown (StringHash64 name_hash);

    inline bool stopCooldown (char const* name) {
        return stopCooldown(hashString64(name));
    }
    bool stopCooldown (StringHash64 name_hash);

    inline CooldownData* getCooldownData (uint32_t idx) {
        return &cooldown_data_list_.ptr[idx];
    }

    bool load (ecs::StackAllocator* world_alloc, CooldownManagerShared const* shared, CooldownManagerDef* def);


private: // vars
    CooldownManagerShared const* shared_;
    ecs::Array<CooldownData> cooldown_data_list_;
};