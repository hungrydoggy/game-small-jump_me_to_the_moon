#pragma once

#include <def/action/common.h>



namespace fun_gate {


template <class T, int kSize>
struct ActionValueSetter {
    OnSetActionValueFunc<T> set_value_func;
    OnMakeActionValueUserDataFunc make_user_data_func;
    void* set_value_func_user_data = nullptr;
};


} // namespace fun_gate