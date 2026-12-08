#pragma once

#include <common/common_types.h>
#include <def/core/code_call_info_def.h>



using namespace fun_gate;

struct Cooldown;


struct CooldownDef {
    float time_scale = 1.f;
    float duration;

    CodeCallInfoDef on_update;
    CodeCallInfoDef on_expire;
};