#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <common/core/assert.h>
#include <common/core/math.h>
#include <common/render/fill_render_data_context.h>
#include <common/render/fill_render_data_object.h>
#include <common/component/color.h>
#include <common/component/transform_matrix.h>
#include <common/component/view.h>
#include <common/common_types.h>
#include <def/gpu/gpu_task_config_def.h>
#include <def/object/object_def.h>
#include <def/view/image_view_def.h>

#include "../core/view_callback_manager.h"
#include "../object.h"
#include "../object_load_context.h"
#include "../scene.h"
#include "./view_trait_loader.h"



namespace fun_gate {


extern ComponentID g_transform_matrix_component_id;
extern ComponentID g_color_component_id;
extern ComponentID g_view_component_id;


namespace {
    struct ImageViewData {
        StringHash64 type_hash = hashString64("ImageView");

        float image_size[2];
        float pivot     [2];
    };
}


static void __image_view_onFillRenderData (FillRenderDataObject* obj, FillRenderDataContext* ctx);


static bool __addViewComponent (GpuTaskRunnerHandle runner, ViewDefLoadInfo* vdinf) {
#ifndef NO_GRAPHICS
    auto view_def = (ImageViewDef*)vdinf->view_def;
    view_def->header.on_fill_render_data = __image_view_onFillRenderData;

    auto world = g_engine_api.GpuTaskRunner_get_world(runner);
    auto imgv_data = (ImageViewData*)g_engine_api.World_pushStackAllocator(world, sizeof(ImageViewData));
    memcpy(imgv_data->image_size, view_def->image_size, sizeof(float) * 2);
    memcpy(imgv_data->pivot     , view_def->pivot     , sizeof(float) * 2);

    auto view = ViewTraitLoaderOp::addViewComponent(runner, vdinf, imgv_data);
    if (view == nullptr)
        return false;


    // revise texture_region
    auto& tex_reg = view->texture_handles[0].region;
    auto& img_reg = view_def->image_region;
    tex_reg.set(
        tex_reg.x() + img_reg[0] * tex_reg.w(),
        tex_reg.y() + tex_reg.h() - img_reg[3] * tex_reg.h() - img_reg[1] * tex_reg.h(),
        img_reg[2] * tex_reg.w(),
        img_reg[3] * tex_reg.h()
    );


    // revise image_size
    if (imgv_data->image_size[0] == 0.f && imgv_data->image_size[1] == 0.f) {
        auto texture_page_width = g_engine_api.GpuTaskRunner_get_texture_book_page_width(runner);
        imgv_data->image_size[0] = tex_reg.w() * texture_page_width;
        imgv_data->image_size[1] = tex_reg.h() * texture_page_width;
    }else if (imgv_data->image_size[0] == 0.f) {
        imgv_data->image_size[0] = imgv_data->image_size[1] * tex_reg.w() / tex_reg.h();
    }else if (imgv_data->image_size[1] == 0.f) {
        imgv_data->image_size[1] = imgv_data->image_size[0] * tex_reg.h() / tex_reg.w();
    }

#endif // #ifndef NO_GRAPHICS

    return true;
}


static void* __onGetSpecificUpdateFuncId (TraitDefHeader* trait_def) {
    return nullptr;
}


void FunGateRegister__ImageView () {
    ViewCallbackManager::registerFuncs("Image", __addViewComponent, __onGetSpecificUpdateFuncId);
}


static void __image_view_onFillRenderData (FillRenderDataObject* obj, FillRenderDataContext* ctx) {

    ViewTraitLoaderOp::default_onFillRenderData(obj, ctx);

    auto& rd = ctx->render_data->top();
    auto ivd = (ImageViewData*)obj->user_data;


    /// set transform
    // image size
    rd.transform = glm::scale(rd.transform, glm::vec3(ivd->image_size[0], ivd->image_size[1], 1.f));

    // pivot
    rd.transform = glm::translate(rd.transform, glm::vec3(-ivd->pivot[0], -ivd->pivot[1], 0.f));
}


} // namespace fun_gate