#pragma once



struct Cooldown;
struct CooldownData;

class CooldownManager;

using OnCooldownUpdateFunc = void (*) (CooldownManager* manager, Cooldown* self, CooldownData* data, float delta_time);
using OnCooldownExpireFunc = void (*) (CooldownManager* manager, Cooldown* self, CooldownData* data);


struct Cooldown {
    float duration;

    OnCooldownUpdateFunc on_update = nullptr;
    OnCooldownExpireFunc on_expire = nullptr;
};