#pragma once

#include <common/common_types.h>



namespace fun_gate {


struct ViewDataBase {
    StringHash64 type_hash = hashString64("View");
};


} // namespace fun_gate
