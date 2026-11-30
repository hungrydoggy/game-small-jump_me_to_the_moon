#pragma once

#include <functional>



namespace fun_gate {


struct ScopeGuard {
    std::function<void()> on_scope_exit;


    ScopeGuard (std::function<void()> on_scope_exit)
    :on_scope_exit(on_scope_exit)
    {
    }

    ~ScopeGuard () {
        if (on_scope_exit != nullptr)
            on_scope_exit();
    }
};


} // namespace fun_gate