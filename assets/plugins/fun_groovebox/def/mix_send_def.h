#pragma once

#include <def/op/rel_array.h>
#include <def/op/rel_string.h>

#include "../mix_fx_def_header.h"



namespace fun_groovebox {


struct MixSendDef {
    fun_gate::RelString bus;            // target MixBus name
    float               amount = 0.0f;  // 0.0 ~ 1.0+
};


} // namespace fun_groovebox