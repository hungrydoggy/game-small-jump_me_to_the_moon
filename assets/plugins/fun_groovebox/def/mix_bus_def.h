#pragma once

#include <def/op/rel_array.h>
#include <def/op/rel_string.h>

#include "../mix_fx_def_header.h"



namespace fun_groovebox {


struct MixBusDef {
    fun_gate::RelString                                  name;
    fun_gate::RelArray<fun_gate::RelPtr<MixFxDefHeader>> mix;
};


} // namespace fun_groovebox