#pragma once

#include <common/core/log.h>
#include <common/common_types.h>

#include "./trait_callback_manager.h"



namespace fun_gate {

struct ViewDefHeader;
struct ViewDefLoadInfo;

using OnAddViewComponentFunc = bool (*) (GpuTaskRunnerHandle runner, ViewDefLoadInfo* vdinf);


namespace ViewCallbackManager {


void registerFuncs (
        char const* view_type,
        OnAddViewComponentFunc on_add_view_component,
        OnGetSpecificUpdateFuncIdFunc on_get_specific_update_func_id
);

bool dispatchOnAddViewComponent (GpuTaskRunnerHandle runner, ViewDefLoadInfo* vdinf);
void* dispatchOnGetSpecificUpdateFuncId (TraitDefHeader* trait_def);

char const* getViewTypeName (ViewTypeHash view_type_hash);

void clear ();


} // namespace ViewCallbackManager
} // namespace fun_gate