#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <common/core/getset.h>
#include <common/core/rectangle.h>
#include <common/ecs/fixed_hash_map.h>
#include <content/trait/trait.h>



using namespace fun_gate;

struct Cooldown;
struct CooldownManager;
struct CooldownManagerDef;

using OnCooldownUpdateFunc = void (*) (CooldownManager* manager, Cooldown* self, float delta_time);
using OnCooldownExpireFunc = void (*) (CooldownManager* manager, Cooldown* self);


struct Cooldown {
    float time_scale = 1.f;
    float duration;
    float elapsed_time = 0.f;

    OnCooldownUpdateFunc on_update = nullptr;
    OnCooldownExpireFunc on_expire = nullptr;


    inline void start () {
        elapsed_time = 0.f;
    }

    inline void stop () {
        elapsed_time = duration;
    }
};


class CooldownManager : public Trait {
public: // methods
    CooldownManager (EcsWorldHandle world, uint32_t size);

    virtual TraitTypeHash type_hash () const override;

    inline Cooldown* findCooldown (StringHash64 name_hash) const {
        auto cd_pp = cooldown_map_.find(name_hash);
        if (cd_pp == nullptr)
            return nullptr;

        return *cd_pp;
    }

    inline void setCooldown (StringHash64 name_hash, Cooldown* cooldown) {
        cooldown_map_.insert(name_hash, cooldown);
    }

    inline uint32_t count () const { return cooldown_map_.count; }

    template <class Func, class UserDataType=void>
    void forEach (Func&& func, UserDataType* user_data=nullptr) const {
        cooldown_map_.forEach(func, user_data);
    }

    inline bool startCooldown (char const* name) {
        return startCooldown(hashString64(name));
    }
    bool startCooldown (StringHash64 name_hash);

    inline bool stopCooldown (char const* name) {
        return stopCooldown(hashString64(name));
    }
    bool stopCooldown (StringHash64 name_hash);


private: // vars
    ecs::FixedHashMap<StringHash64, Cooldown*> cooldown_map_;
};