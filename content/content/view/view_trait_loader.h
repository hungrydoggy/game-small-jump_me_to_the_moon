#pragma once

#include <common/gpu_types.h>



namespace fun_gate {


struct FillRenderDataContext;
struct FillRenderDataObject;
struct ViewComponent;
struct ViewDefLoadInfo;


namespace ViewTraitLoaderOp {
    ViewComponent* addViewComponent (GpuTaskRunnerHandle runner, ViewDefLoadInfo* vdinf, void* on_fill_render_data_obj_user_data);

    void default_onFillRenderData (FillRenderDataObject* obj, FillRenderDataContext* ctx);
} // namespace ViewTraitLoaderOp


} // namespace fun_gate