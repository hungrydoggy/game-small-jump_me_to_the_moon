#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <common/core/assert.h>
#include <common/core/math.h>
#include <common/op/ecs_array.h>
#include <common/render/fill_render_data_context.h>
#include <common/render/fill_render_data_object.h>
#include <common/component/color.h>
#include <common/component/transform_matrix.h>
#include <common/component/view.h>
#include <common/common_types.h>
#include <def/gpu/gpu_task_config_def.h>
#include <def/object/object_def.h>
#include <def/view/nine_patch_view_def.h>

#include "../core/view_callback_manager.h"
#include "../object.h"
#include "../object_load_context.h"
#include "../project.h"
#include "../scene.h"
#include "./nine_patch_view_data.h"
#include "./view_trait_loader.h"



namespace fun_gate {


extern ComponentID g_transform_matrix_component_id;
extern ComponentID g_color_component_id;
extern ComponentID g_view_component_id;
extern Project g_project;


static void __nine_patch_view_onFillRenderData (FillRenderDataObject* obj, FillRenderDataContext* ctx);


static bool __addViewComponent (GpuTaskRunnerHandle runner, ViewDefLoadInfo* vdinf) {
#ifndef NO_GRAPHICS
    auto scene = vdinf->obj->scene();
    if (scene == nullptr) {
        LOG_ERROR("scene is null --- %s", vdinf->obj->makeObjPath().c_str());
        return false;
    }


    auto view_def = (NinePatchViewDef*)vdinf->view_def;
    auto conf = g_engine_api.GpuTaskRunner_findGraphicsConfigDef(runner, vdinf->obj_def->graphics_task_name_hash);
    auto memory = g_engine_api.GpuTaskRunner_get_memory(runner);


    // load mesh
    vector<Rectangle<float>> tex_rects;
    tex_rects.resize(1);

    vector<Rectangle<float>*> tex_rect_pointers;
    for (auto& tr : tex_rects)
        tex_rect_pointers.push_back(&tr);

    auto mesh_handle =
            g_engine_api.GpuTaskMemory_loadMesh(
                memory,
                &conf->vert_def,
                view_def->header.mesh_path.ptr.get(),
                tex_rect_pointers.size(),
                tex_rect_pointers.data()
            );
    if (mesh_handle.isValid() == false) {
        LOG_ERROR("failed to add NinePatchViewComponent --- %s", vdinf->obj->makeObjPath().c_str());
        return false;
    }


    // load texture
    auto& tex_def = view_def->header.textures[0];
    auto& tr = tex_rects[0];
    auto tex_region =
            Rect<float>{
                tr.x() + tex_def.region[0] * tr.w(),
                tr.y() + tex_def.region[1] * tr.h(),
                tex_def.region[2] * tr.w(),
                tex_def.region[3] * tr.h()
            };
    auto tex_handle =
            g_engine_api.GpuTaskMemory_loadTexture(
                memory,
                tex_def.texture_path.ptr.get(),
                &tex_region,
                tex_def.need_gamma_correction
            );
    if (tex_handle.isValid() == false) {
        LOG_ERROR("failed to add NinePatchViewComponent --- %s", vdinf->obj->makeObjPath().c_str());
        return false;
    }



    /// revise view_def
    view_def->header.on_fill_render_data = __nine_patch_view_onFillRenderData;

    // revise base_size
    auto& tex_reg = tex_handle.region;
    if (view_def->base_size[0] == 0.f && view_def->base_size[1] == 0.f) {
        auto texture_page_width = g_engine_api.GpuTaskRunner_get_texture_book_page_width(runner);
        view_def->base_size[0] = tex_reg.w() * texture_page_width;
        view_def->base_size[1] = tex_reg.h() * texture_page_width;
    }else if (view_def->base_size[0] == 0.f) {
        view_def->base_size[0] = view_def->base_size[1] * tex_reg.w() / tex_reg.h();
    }else if (view_def->base_size[1] == 0.f) {
        view_def->base_size[1] = view_def->base_size[0] * tex_reg.h() / tex_reg.w();
    }

    // revise size
    view_def->size[0] = math::max(view_def->size[0], view_def->base_size[0] * (1.f - view_def->center_region[2]));
    view_def->size[1] = math::max(view_def->size[1], view_def->base_size[1] * (1.f - view_def->center_region[3]));

    // revise max_size
    view_def->max_size[0] = math::max(view_def->max_size[0], view_def->size[0]);
    view_def->max_size[1] = math::max(view_def->max_size[1], view_def->size[1]);


    // compute max_render_data_count
    view_def->header.max_render_data_count = 9;
    uint16_t base_cw_count = 1;
    uint16_t base_ch_count = 1;
    {
        auto left_right_width = view_def->base_size[0] * (1.f - view_def->center_region[2]);
        auto center_width = view_def->max_size[0] - left_right_width;
        auto base_cw = view_def->base_size[0] * view_def->center_region[2];
        base_cw_count = (uint16_t)math::ceil(center_width / base_cw);

        auto top_bottom_height = view_def->base_size[1] * (1.f - view_def->center_region[3]);
        auto center_height = view_def->max_size[1] - top_bottom_height;
        auto base_ch = view_def->base_size[1] * view_def->center_region[3];
        base_ch_count = (uint16_t)math::ceil(center_height / base_ch);
    }
    switch (view_def->l_stretch_option) {
        case StretchOption::MIRROR:
        case StretchOption::REPEAT:
            view_def->header.max_render_data_count += base_ch_count - 1;
            break;
        case StretchOption::STRETCH: break;
        default: LOG_ERROR("unhandled StretchOption --- %u", view_def->l_stretch_option); return false;
    }
    switch (view_def->r_stretch_option) {
        case StretchOption::MIRROR:
        case StretchOption::REPEAT:
            view_def->header.max_render_data_count += base_ch_count - 1;
            break;
        case StretchOption::STRETCH: break;
        default: LOG_ERROR("unhandled StretchOption --- %u", view_def->r_stretch_option); return false;
    }
    switch (view_def->t_stretch_option) {
        case StretchOption::MIRROR:
        case StretchOption::REPEAT:
            view_def->header.max_render_data_count += base_cw_count - 1;
            break;
        case StretchOption::STRETCH: break;
        default: LOG_ERROR("unhandled StretchOption --- %u", view_def->t_stretch_option); return false;
    }
    switch (view_def->b_stretch_option) {
        case StretchOption::MIRROR:
        case StretchOption::REPEAT:
            view_def->header.max_render_data_count += base_cw_count - 1;
            break;
        case StretchOption::STRETCH: break;
        default: LOG_ERROR("unhandled StretchOption --- %u", view_def->b_stretch_option); return false;
    }
    switch (view_def->c_stretch_options[0]) {
        case StretchOption::MIRROR:
        case StretchOption::REPEAT:
            view_def->header.max_render_data_count += base_cw_count - 1;
            break;
        case StretchOption::STRETCH: break;
        default: LOG_ERROR("unhandled StretchOption --- %u", view_def->c_stretch_options[0]); return false;
    }
    switch (view_def->c_stretch_options[1]) {
        case StretchOption::MIRROR:
        case StretchOption::REPEAT:
            view_def->header.max_render_data_count += base_ch_count - 1;
            break;
        case StretchOption::STRETCH: break;
        default: LOG_ERROR("unhandled StretchOption --- %u", view_def->c_stretch_options[1]); return false;
    }



    // make NinePatchViewData
    auto world = g_engine_api.GpuTaskRunner_get_world(runner);
    auto npvd = new (g_engine_api.World_pushStackAllocator(world, sizeof(NinePatchViewData))) NinePatchViewData();
    memcpy(npvd->base_size    , view_def->base_size    , sizeof(float) * 2);
    memcpy(npvd->size         , view_def->size         , sizeof(float) * 2);
    memcpy(npvd->max_size     , view_def->max_size     , sizeof(float) * 2);
    memcpy(npvd->center_region, view_def->center_region, sizeof(float) * 4);
    memcpy(npvd->pivot        , view_def->pivot        , sizeof(float) * 2);
    npvd->l_stretch_option     = view_def->l_stretch_option;
    npvd->r_stretch_option     = view_def->r_stretch_option;
    npvd->t_stretch_option     = view_def->t_stretch_option;
    npvd->b_stretch_option     = view_def->b_stretch_option;
    npvd->c_stretch_options[0] = view_def->c_stretch_options[0];
    npvd->c_stretch_options[1] = view_def->c_stretch_options[1];

    // load samplers
    SamplerDef* sampler_defs[9] {
            &view_def->lt_sampler, &view_def->t_sampler, &view_def->rt_sampler,
            &view_def->l_sampler , &view_def->c_sampler, &view_def->r_sampler ,
            &view_def->lb_sampler, &view_def->b_sampler, &view_def->rb_sampler,
    };
    for (int si=0; si<9; ++si) {
        auto sam = sampler_defs[si];
        auto sam_handle =
                g_engine_api.GpuTaskMemory_loadSampler(
                    memory,
                    sam->mag_filter,
                    sam->min_filter,
                    sam->wrap_s,
                    sam->wrap_t,
                    sam->mip_levels,
                    sam->compare_enable
                );
        if (sam_handle.isValid() == false) {
            LOG_ERROR("failed to add NinePatchViewComponent --- %s", vdinf->obj->makeObjPath().c_str());
            return false;
        }
        npvd->samplers[si] = sam_handle;
    }


    // add component
    ViewComponent view{};
    view.mesh_handle = mesh_handle;
    view.texture_count = 1;
    view.texture_handles[0] = tex_handle;
    view.material_hash = view_def->header.material_hash;

    g_engine_api.World_addComponent(
            scene->world(),
            vdinf->obj->entity(),
            g_view_component_id,
            &view,
            true
    );
    
    auto registered_view_component = (ViewComponent*)g_engine_api.Pool_get(scene->view_component_pool(), vdinf->obj->entity());


    // add OnFillRenderDataFunc
    auto on_fill_render_data_obj =
            (FillRenderDataObject*)g_engine_api.World_pushStackAllocator(scene->world(), sizeof(FillRenderDataObject));
    on_fill_render_data_obj->world     = scene->world();
    on_fill_render_data_obj->runner    = runner;
    on_fill_render_data_obj->entity    = vdinf->obj->entity();
    on_fill_render_data_obj->view      = registered_view_component;
    on_fill_render_data_obj->user_data = npvd;
    g_engine_api.World_addOnFillRenderDataFunc(
            scene->world(), vdinf->obj->entity(), on_fill_render_data_obj, view_def->header.on_fill_render_data
    );


#endif // #ifndef NO_GRAPHICS

    return true;
}


static void* __onGetSpecificUpdateFuncId (TraitDefHeader* trait_def) {
    return nullptr;
}


void FunGateRegister__NinePatchView () {
    ViewCallbackManager::registerFuncs("NinePatch", __addViewComponent, __onGetSpecificUpdateFuncId);
}


namespace {
    struct NinePatchElementData {
        float base_size[2];
        float size     [2];
        float pivot    [2];
        GpuTextureHandle texture_handle;
        GpuSamplerHandle sampler_handle;
        float scale_factors[2] { 1.f, 1.f };
    };
}


inline static NinePatchElementData __makeNinePatchElementData_lt (NinePatchViewData* npvd, GpuTextureHandle const& tex_handle) {
    NinePatchElementData data;
    data.base_size[0] = npvd->base_size[0] * npvd->center_region[0];
    data.base_size[1] = npvd->base_size[1] * (1.f - npvd->center_region[1] - npvd->center_region[3]);
    data.size[0] = data.base_size[0];
    data.size[1] = data.base_size[1];
    
    auto ch = npvd->size[1] - (1.f - npvd->center_region[3]) * npvd->base_size[1];
    data.pivot[0] = npvd->pivot[0];
    data.pivot[1] = npvd->pivot[1] - (npvd->center_region[1] * npvd->base_size[1] + ch) / npvd->size[1];

    data.texture_handle = tex_handle;
    data.sampler_handle = npvd->samplers[0];

    // revise texture_handle
    auto& tex_reg = data.texture_handle.region;
    auto img_reg =
            Rect<float> {
                0.f,
                npvd->center_region[1] + npvd->center_region[3],
                npvd->center_region[0],
                1.f - npvd->center_region[1] - npvd->center_region[3],
            };
    tex_reg.set(
        tex_reg.x() + img_reg[0] * tex_reg.w(),
        tex_reg.y() + tex_reg.h() - img_reg[3] * tex_reg.h() - img_reg[1] * tex_reg.h(),
        img_reg[2] * tex_reg.w(),
        img_reg[3] * tex_reg.h()
    );

    return data;
}


inline static NinePatchElementData __makeNinePatchElementData_t (NinePatchViewData* npvd, GpuTextureHandle const& tex_handle) {
    NinePatchElementData data;

    data.size[0] = npvd->size[0] - (1.f - npvd->center_region[2]) * npvd->base_size[0];
    data.size[1] = (1.f - npvd->center_region[1] - npvd->center_region[3]) * npvd->base_size[1];

    switch (npvd->t_stretch_option) {
        case StretchOption::MIRROR:
            data.scale_factors[0] = -1.f;
        case StretchOption::REPEAT:
            data.base_size[0] = npvd->center_region[2] * npvd->base_size[0];
            break;
        default:
            data.base_size[0] = data.size[0];
            break;
    }
    data.base_size[1] = data.size[1];

    auto ch = npvd->size[1] - (1.f - npvd->center_region[3]) * npvd->base_size[1];
    data.pivot[0] = npvd->pivot[0] - npvd->center_region[0] * npvd->base_size[0] / npvd->size[0];
    data.pivot[1] = npvd->pivot[1] - (npvd->center_region[1] * npvd->base_size[1] + ch) / npvd->size[1];

    data.texture_handle = tex_handle;
    data.sampler_handle = npvd->samplers[1];

    // revise texture_handle
    auto& tex_reg = data.texture_handle.region;
    auto img_reg =
            Rect<float> {
                npvd->center_region[0],
                npvd->center_region[1] + npvd->center_region[3],
                npvd->center_region[2],
                1.f - npvd->center_region[1] - npvd->center_region[3],
            };
    tex_reg.set(
        tex_reg.x() + img_reg[0] * tex_reg.w(),
        tex_reg.y() + tex_reg.h() - img_reg[3] * tex_reg.h() - img_reg[1] * tex_reg.h(),
        img_reg[2] * tex_reg.w(),
        img_reg[3] * tex_reg.h()
    );

    return data;
}


inline static NinePatchElementData __makeNinePatchElementData_rt (NinePatchViewData* npvd, GpuTextureHandle const& tex_handle) {
    NinePatchElementData data;
    data.base_size[0] = npvd->base_size[0] * (1.f - npvd->center_region[0] - npvd->center_region[2]);
    data.base_size[1] = npvd->base_size[1] * (1.f - npvd->center_region[1] - npvd->center_region[3]);
    data.size[0] = data.base_size[0];
    data.size[1] = data.base_size[1];

    auto cw = npvd->size[0] - (1.f - npvd->center_region[2]) * npvd->base_size[0];
    auto ch = npvd->size[1] - (1.f - npvd->center_region[3]) * npvd->base_size[1];
    data.pivot[0] = npvd->pivot[0] - (npvd->center_region[0] * npvd->base_size[0] + cw) / npvd->size[0];
    data.pivot[1] = npvd->pivot[1] - (npvd->center_region[1] * npvd->base_size[1] + ch) / npvd->size[1];

    data.texture_handle = tex_handle;
    data.sampler_handle = npvd->samplers[2];

    // revise texture_handle
    auto& tex_reg = data.texture_handle.region;
    auto img_reg =
            Rect<float> {
                npvd->center_region[0] + npvd->center_region[2],
                npvd->center_region[1] + npvd->center_region[3],
                1.f - npvd->center_region[0] - npvd->center_region[2],
                1.f - npvd->center_region[1] - npvd->center_region[3],
            };
    tex_reg.set(
        tex_reg.x() + img_reg[0] * tex_reg.w(),
        tex_reg.y() + tex_reg.h() - img_reg[3] * tex_reg.h() - img_reg[1] * tex_reg.h(),
        img_reg[2] * tex_reg.w(),
        img_reg[3] * tex_reg.h()
    );

    return data;
}


inline static NinePatchElementData __makeNinePatchElementData_l (NinePatchViewData* npvd, GpuTextureHandle const& tex_handle) {
    NinePatchElementData data;

    data.size[0] = npvd->base_size[0] * npvd->center_region[0];
    data.size[1] = npvd->size[1] - (1.f - npvd->center_region[3]) * npvd->base_size[1];

    data.base_size[0] = data.size[0];
    switch (npvd->l_stretch_option) {
        case StretchOption::MIRROR:
            data.scale_factors[1] = -1.f;
        case StretchOption::REPEAT:
            data.base_size[1] = npvd->center_region[3] * npvd->base_size[1];
            break;
        default:
            data.base_size[1] = data.size[1];
            break;
    }

    auto ch = npvd->size[1] - (1.f - npvd->center_region[3]) * npvd->base_size[1];
    data.pivot[0] = npvd->pivot[0];
    data.pivot[1] = npvd->pivot[1] - npvd->center_region[1] * npvd->base_size[1] / npvd->size[1];

    data.texture_handle = tex_handle;
    data.sampler_handle = npvd->samplers[3];

    // revise texture_handle
    auto& tex_reg = data.texture_handle.region;
    auto img_reg =
            Rect<float> {
                0.f,
                npvd->center_region[1],
                npvd->center_region[0],
                npvd->center_region[3],
            };
    tex_reg.set(
        tex_reg.x() + img_reg[0] * tex_reg.w(),
        tex_reg.y() + tex_reg.h() - img_reg[3] * tex_reg.h() - img_reg[1] * tex_reg.h(),
        img_reg[2] * tex_reg.w(),
        img_reg[3] * tex_reg.h()
    );

    return data;
}


inline static NinePatchElementData __makeNinePatchElementData_c (NinePatchViewData* npvd, GpuTextureHandle const& tex_handle) {
    NinePatchElementData data;

    data.size[0] = npvd->size[0] - (1.f - npvd->center_region[2]) * npvd->base_size[0];
    data.size[1] = npvd->size[1] - (1.f - npvd->center_region[3]) * npvd->base_size[1];

    switch (npvd->c_stretch_options[0]) {
        case StretchOption::MIRROR:
            data.scale_factors[0] = -1.f;
        case StretchOption::REPEAT:
            data.base_size[0] = npvd->center_region[2] * npvd->base_size[0];
            break;
        default:
            data.base_size[0] = data.size[0];
            break;
    }
    switch (npvd->c_stretch_options[1]) {
        case StretchOption::MIRROR:
            data.scale_factors[1] = -1.f;
        case StretchOption::REPEAT:
            data.base_size[1] = npvd->center_region[3] * npvd->base_size[1];
            break;
        default:
            data.base_size[1] = data.size[1];
            break;
    }

    data.pivot[0] = npvd->pivot[0] - npvd->center_region[0] * npvd->base_size[0] / npvd->size[0];
    data.pivot[1] = npvd->pivot[1] - npvd->center_region[1] * npvd->base_size[1] / npvd->size[1];

    data.texture_handle = tex_handle;
    data.sampler_handle = npvd->samplers[4];

    // revise texture_handle
    auto& tex_reg = data.texture_handle.region;
    auto img_reg =
            Rect<float> {
                npvd->center_region[0],
                npvd->center_region[1],
                npvd->center_region[2],
                npvd->center_region[3],
            };
    tex_reg.set(
        tex_reg.x() + img_reg[0] * tex_reg.w(),
        tex_reg.y() + tex_reg.h() - img_reg[3] * tex_reg.h() - img_reg[1] * tex_reg.h(),
        img_reg[2] * tex_reg.w(),
        img_reg[3] * tex_reg.h()
    );

    return data;
}


inline static NinePatchElementData __makeNinePatchElementData_r (NinePatchViewData* npvd, GpuTextureHandle const& tex_handle) {
    NinePatchElementData data;

    data.size[0] = (1.f - npvd->center_region[0] - npvd->center_region[2]) * npvd->base_size[0];
    data.size[1] = npvd->size[1] - (1.f - npvd->center_region[3]) * npvd->base_size[1];

    data.base_size[0] = data.size[0];
    switch (npvd->r_stretch_option) {
        case StretchOption::MIRROR:
            data.scale_factors[1] = -1.f;
        case StretchOption::REPEAT:
            data.base_size[1] = npvd->center_region[3] * npvd->base_size[1];
            break;
        default:
            data.base_size[1] = data.size[1];
            break;
    }

    auto cw = npvd->size[0] - (1.f - npvd->center_region[2]) * npvd->base_size[0];
    data.pivot[0] = npvd->pivot[0] - (npvd->center_region[0] * npvd->base_size[0] + cw) / npvd->size[0];
    data.pivot[1] = npvd->pivot[1] - npvd->center_region[1] * npvd->base_size[1] / npvd->size[1];

    data.texture_handle = tex_handle;
    data.sampler_handle = npvd->samplers[5];

    // revise texture_handle
    auto& tex_reg = data.texture_handle.region;
    auto img_reg =
            Rect<float> {
                npvd->center_region[0] + npvd->center_region[2],
                npvd->center_region[1],
                1.f - npvd->center_region[0] - npvd->center_region[2],
                npvd->center_region[3],
            };
    tex_reg.set(
        tex_reg.x() + img_reg[0] * tex_reg.w(),
        tex_reg.y() + tex_reg.h() - img_reg[3] * tex_reg.h() - img_reg[1] * tex_reg.h(),
        img_reg[2] * tex_reg.w(),
        img_reg[3] * tex_reg.h()
    );

    return data;
}


inline static NinePatchElementData __makeNinePatchElementData_lb (NinePatchViewData* npvd, GpuTextureHandle const& tex_handle) {
    NinePatchElementData data;
    data.base_size[0] = npvd->center_region[0] * npvd->base_size[0];
    data.base_size[1] = npvd->center_region[1] * npvd->base_size[1];
    data.size[0] = data.base_size[0];
    data.size[1] = data.base_size[1];

    data.pivot[0] = npvd->pivot[0];
    data.pivot[1] = npvd->pivot[1];

    data.texture_handle = tex_handle;
    data.sampler_handle = npvd->samplers[6];

    // revise texture_handle
    auto& tex_reg = data.texture_handle.region;
    auto img_reg =
            Rect<float> {
                0.f,
                0.f,
                npvd->center_region[0],
                npvd->center_region[1],
            };
    tex_reg.set(
        tex_reg.x() + img_reg[0] * tex_reg.w(),
        tex_reg.y() + tex_reg.h() - img_reg[3] * tex_reg.h() - img_reg[1] * tex_reg.h(),
        img_reg[2] * tex_reg.w(),
        img_reg[3] * tex_reg.h()
    );

    return data;
}


inline static NinePatchElementData __makeNinePatchElementData_b (NinePatchViewData* npvd, GpuTextureHandle const& tex_handle) {
    NinePatchElementData data;

    data.size[0] = npvd->size[0] - (1.f - npvd->center_region[2]) * npvd->base_size[0];
    data.size[1] = npvd->center_region[1] * npvd->base_size[1];

    switch (npvd->b_stretch_option) {
        case StretchOption::MIRROR:
            data.scale_factors[0] = -1.f;
        case StretchOption::REPEAT:
            data.base_size[0] = npvd->center_region[2] * npvd->base_size[0];
            break;
        default:
            data.base_size[0] = data.size[0];
            break;
    }
    data.base_size[1] = data.size[1];

    auto ch = npvd->size[1] - (1.f - npvd->center_region[3]) * npvd->base_size[1];
    data.pivot[0] = npvd->pivot[0] - npvd->center_region[0] * npvd->base_size[0] / npvd->size[0];
    data.pivot[1] = npvd->pivot[1];

    data.texture_handle = tex_handle;
    data.sampler_handle = npvd->samplers[7];

    // revise texture_handle
    auto& tex_reg = data.texture_handle.region;
    auto img_reg =
            Rect<float> {
                npvd->center_region[0],
                0.f,
                npvd->center_region[2],
                npvd->center_region[1],
            };
    tex_reg.set(
        tex_reg.x() + img_reg[0] * tex_reg.w(),
        tex_reg.y() + tex_reg.h() - img_reg[3] * tex_reg.h() - img_reg[1] * tex_reg.h(),
        img_reg[2] * tex_reg.w(),
        img_reg[3] * tex_reg.h()
    );

    return data;
}


inline static NinePatchElementData __makeNinePatchElementData_rb (NinePatchViewData* npvd, GpuTextureHandle const& tex_handle) {
    NinePatchElementData data;
    data.base_size[0] = (1.f - npvd->center_region[0] - npvd->center_region[2]) * npvd->base_size[0];
    data.base_size[1] = npvd->center_region[1] * npvd->base_size[1];
    data.size[0] = data.base_size[0];
    data.size[1] = data.base_size[1];

    auto cw = npvd->size[0] - (1.f - npvd->center_region[2]) * npvd->base_size[0];
    data.pivot[0] = npvd->pivot[0] - (npvd->center_region[0] * npvd->base_size[0] + cw) / npvd->size[0];
    data.pivot[1] = npvd->pivot[1];

    data.texture_handle = tex_handle;
    data.sampler_handle = npvd->samplers[8];

    // revise texture_handle
    auto& tex_reg = data.texture_handle.region;
    auto img_reg =
            Rect<float> {
                npvd->center_region[0] + npvd->center_region[2],
                0.f,
                1.f - npvd->center_region[0] - npvd->center_region[2],
                npvd->center_region[1],
            };
    tex_reg.set(
        tex_reg.x() + img_reg[0] * tex_reg.w(),
        tex_reg.y() + tex_reg.h() - img_reg[3] * tex_reg.h() - img_reg[1] * tex_reg.h(),
        img_reg[2] * tex_reg.w(),
        img_reg[3] * tex_reg.h()
    );

    return data;
}


static void __nine_patch_view_onFillRenderData (FillRenderDataObject* obj, FillRenderDataContext* ctx) {

    auto view = obj->view;
    ASSERT(view->mesh_handle.isValid(), "mesh_handle is invalid");

    auto npvd = (NinePatchViewData*)obj->user_data;


    Color color;
    {
        auto color_pool = g_engine_api.World_getComponentPool(obj->world, g_color_component_id);
        auto color_cmp = (ColorComponent*)g_engine_api.Pool_get(color_pool, obj->entity);
        color = color_cmp->computed_color_;
    }


    glm::mat4 transform_matrix;
    {
        auto transform_matrix_pool = g_engine_api.World_getComponentPool(obj->world, g_transform_matrix_component_id);
        auto tm_cmp = (TransformMatrixComponent*)g_engine_api.Pool_get(transform_matrix_pool, obj->entity);
        transform_matrix = tm_cmp->transform_matrix;
    }


    // make element_data
    auto& tex_handle = view->texture_handles[0];
    NinePatchElementData element_data[9] {
            __makeNinePatchElementData_lt(npvd, tex_handle),
            __makeNinePatchElementData_t (npvd, tex_handle),
            __makeNinePatchElementData_rt(npvd, tex_handle),
            __makeNinePatchElementData_l (npvd, tex_handle),
            __makeNinePatchElementData_c (npvd, tex_handle),
            __makeNinePatchElementData_r (npvd, tex_handle),
            __makeNinePatchElementData_lb(npvd, tex_handle),
            __makeNinePatchElementData_b (npvd, tex_handle),
            __makeNinePatchElementData_rb(npvd, tex_handle),
    };


    // fill render data
    for (int ei=0; ei<9; ++ei) {
        auto& ed = element_data[ei];

        auto height_to_render = ed.size[1];
        float offset_y = 0.f;
        float scl_x = 1.f;
        float scl_y = 1.f;

        while (height_to_render > 0.f) {
            auto base_height = math::min(height_to_render, ed.base_size[1]);
            auto width_to_render = ed.size[0];
            float offset_x = 0.f;

            while (width_to_render > 0.f) {
                auto base_width = math::min(width_to_render, ed.base_size[0]);

                auto rd = ctx->render_data->push({});
                rd->entity = obj->entity;
                rd->mesh_handle = view->mesh_handle;
                rd->texture_data_count = 1;
                {
                    auto& td = rd->texture_data[0];
                    td.texture_page_idx = ed.texture_handle.page_idx;
                    td.texture_rect     = ed.texture_handle.region;
                    td.sampler_idx = ed.sampler_handle.idx;

                    auto& tex_rect = td.texture_rect;
                    tex_rect.set(
                            tex_rect.x(),
                            tex_rect.y(),
                            tex_rect.w() * base_width  / ed.base_size[0],
                            tex_rect.h() * base_height / ed.base_size[1]
                    );
                }
                rd->color_scale = color;
                rd->material_hash = view->material_hash;


                /// set transform
                rd->transform = transform_matrix;

                // pivot
                auto add_offset_x = (scl_x > 0.f)? 0.f: base_width;
                auto add_offset_y = (scl_y > 0.f)? 0.f: base_height;
                rd->transform =
                        glm::translate(
                            rd->transform,
                            glm::vec3(
                                -ed.pivot[0] * npvd->size[0] + offset_x + add_offset_x,
                                -ed.pivot[1] * npvd->size[1] + offset_y + add_offset_y,
                                0.f
                            )
                        );

                // image size
                rd->transform = glm::scale(rd->transform, glm::vec3(base_width * scl_x, base_height * scl_y, 1.f));


                offset_x += base_width;
                scl_x *= ed.scale_factors[0];
                width_to_render = math::max(width_to_render - ed.base_size[0], 0.f);
            }


            offset_y += base_height;
            scl_y *= ed.scale_factors[1];
            height_to_render = math::max(height_to_render - ed.base_size[1], 0.f);
        }
    }

}


} // namespace fun_gate