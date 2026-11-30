#pragma once

#include <common/ecs/stack_allocator.h>
#include <fun_tree/core/param_buffer.h>



namespace fun_gate::ParamBufferOp {


template <class RetType, class... Ts>
inline fun_tree::ParamBuffer* createParamBuffer (ecs::StackAllocator* alloc, Ts const&... args) {

    auto param_buffer_size = fun_tree::ParamBuffer::computeParamBufferBytes<Ts...>();
    auto param_buffer = ecs::StackAllocatorOp::push<fun_tree::ParamBuffer>(alloc);
    param_buffer->fill<RetType>(args...);

    return param_buffer;
}


} // namespace fun_gate::ParamBufferOp