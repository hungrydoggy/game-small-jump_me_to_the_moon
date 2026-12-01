#pragma once

#include <unordered_map>
#include <vector>

#include <common/ecs/stack_allocator.h>
#include <common/engine_api.h>
#include <var/var.h>



namespace fun_gate {


extern EngineAPI g_engine_api;


struct FrameVarAllocator {
    static void* alloc (size_t size) {
        return g_engine_api.FrameAllocator_push(size);
    }

    static void free (void* ptr) {
    }
};


struct SceneVarAllocator {
    inline static thread_local EcsWorldHandle cur_world = nullptr;

    static void* alloc (size_t size) {
        return g_engine_api.World_pushStackAllocator(cur_world, size);
    }

    static void free (void* ptr) {
    }
};


struct GlobalVarAllocator {
    static void* alloc (size_t size) {
        return ecs::StackAllocatorOp::push(g_engine_api.get_engine_stack_alloc(), size);
    }

    static void free (void* ptr) {
    }
};


using Var       = var::BasicVar<FrameVarAllocator , FrameVarAllocator>;
using SceneVar  = var::BasicVar<SceneVarAllocator , FrameVarAllocator>;
using GlobalVar = var::BasicVar<GlobalVarAllocator, FrameVarAllocator>;

using VarMap       = std::unordered_map<std::string, Var>;
using VarList      = std::vector<Var>;
using SceneVarMap  = std::unordered_map<std::string, SceneVar>;
using SceneVarList = std::vector<SceneVar>;
using GlobalVarMap  = std::unordered_map<std::string, GlobalVar>;
using GlobalVarList = std::vector<GlobalVar>;


} // namespace fun_gate
