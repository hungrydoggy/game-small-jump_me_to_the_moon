#include "./view_trait_loader.h"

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
#include <def/view/view_def_header.h>

#include "../core/trait_callback_manager.h"
#include "../core/view_callback_manager.h"
#include "../object.h"
#include "../object_load_context.h"
#include "../scene.h"



namespace fun_gate {


extern ComponentID g_transform_matrix_component_id;
extern ComponentID g_color_component_id;
extern ComponentID g_view_component_id;


namespace ViewTraitLoaderOp {
    ViewComponent* addViewComponent (
            GpuTaskRunnerHandle runner, ViewDefLoadInfo* vdinf, void* on_fill_render_data_obj_user_data
    ) {
        auto scene = vdinf->obj->scene();
        if (scene == nullptr) {
            LOG_ERROR("scene is null --- %s", vdinf->obj->makeObjPath().c_str());
            return nullptr;
        }

#ifndef NO_GRAPHICS
        auto view_def = vdinf->view_def;
        auto conf = g_engine_api.GpuTaskRunner_findGraphicsConfigDef(runner, vdinf->obj_def->graphics_task_name_hash);


        // make tex_rects
        vector<Rectangle<float>> tex_rects;
        tex_rects.resize(view_def->textures.len);

        vector<Rectangle<float>*> tex_rect_pointers;
        for (auto& tr : tex_rects)
            tex_rect_pointers.push_back(&tr);


        // load mesh
        auto memory = g_engine_api.GpuTaskRunner_get_memory(runner);
        auto mesh_handle =
                g_engine_api.GpuTaskMemory_loadMesh(
                    memory,
                    &conf->vert_def,
                    view_def->mesh_path.ptr.get(),
                    tex_rect_pointers.size(),
                    tex_rect_pointers.data()
                );
        if (mesh_handle.isValid() == false) {
            LOG_ERROR("failed to add ViewComponent --- %s", vdinf->obj->makeObjPath().c_str());
            return nullptr;
        }


        /// make view component
        ViewComponent view{};
        view.mesh_handle = mesh_handle;
        view.texture_count = math::min(view_def->textures.len, (uint32_t)kMaxMaterialTextures);
        view.material_hash = vdinf->view_def->material_hash;
        view.view_data = on_fill_render_data_obj_user_data;

        // load textures and samplers
        for (size_t ti=0; ti<view.texture_count; ++ti) {
            auto& tex_def = view_def->textures[ti];

            auto& tr = tex_rects[ti];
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
                LOG_ERROR("failed to add ViewComponent --- %s", vdinf->obj->makeObjPath().c_str());
                return nullptr;
            }

            auto& sam = view_def->samplers[ti];
            auto sam_handle =
                    g_engine_api.GpuTaskMemory_loadSampler(
                        memory,
                        sam.mag_filter,
                        sam.min_filter,
                        sam.wrap_s,
                        sam.wrap_t,
                        sam.mip_levels,
                        sam.compare_enable
                    );
            if (sam_handle.isValid() == false) {
                LOG_ERROR("failed to add ViewComponent --- %s", vdinf->obj->makeObjPath().c_str());
                return nullptr;
            }

            view.texture_handles[ti] = tex_handle;
            view.sampler_handles[ti] = sam_handle;
        }

        // add component
        g_engine_api.World_addComponent(
                scene->world(),
                vdinf->obj->entity(),
                g_view_component_id,
                &view,
                true
        );
        
        auto registered_view_component = (ViewComponent*)g_engine_api.Pool_get(scene->view_component_pool(), vdinf->obj->entity());


        // add OnFillRenderDataFunc
        if (view_def->on_fill_render_data == nullptr)
            view_def->on_fill_render_data = default_onFillRenderData;

        auto on_fill_render_data_obj =
                (FillRenderDataObject*)g_engine_api.World_pushStackAllocator(scene->world(), sizeof(FillRenderDataObject));
        on_fill_render_data_obj->world     = scene->world();
        on_fill_render_data_obj->runner    = runner;
        on_fill_render_data_obj->entity    = vdinf->obj->entity();
        on_fill_render_data_obj->view      = registered_view_component;
        on_fill_render_data_obj->user_data = on_fill_render_data_obj_user_data;
        g_engine_api.World_addOnFillRenderDataFunc(scene->world(), vdinf->obj->entity(), on_fill_render_data_obj, view_def->on_fill_render_data);


        return registered_view_component;

#else
        auto registered_view_component = (ViewComponent*)g_engine_api.Pool_get(scene->view_component_pool(), vdinf->obj->entity());
        return registered_view_component;
#endif // #ifndef NO_GRAPHICS
    }


    void default_onFillRenderData (FillRenderDataObject* obj, FillRenderDataContext* ctx) {

        auto view = obj->view;
        ASSERT(view->mesh_handle.isValid(), "mesh_handle is invalid");

        auto rd = ctx->render_data->push({});

        rd->entity = obj->entity;

        rd->mesh_handle = view->mesh_handle;

        rd->texture_data_count = view->texture_count;
        for (uint8_t ti=0; ti<view->texture_count; ++ti) {
            ASSERT(view->texture_handles[ti].isValid(), "texture_handles[%d] is invalid", ti);

            auto& td = rd->texture_data[ti];
            td.texture_page_idx = view->texture_handles[ti].page_idx;
            td.texture_rect     = view->texture_handles[ti].region;

            td.sampler_idx = view->sampler_handles[ti].idx;
        }


        auto color_pool = g_engine_api.World_getComponentPool(obj->world, g_color_component_id);
        auto color = (ColorComponent*)g_engine_api.Pool_get(color_pool, obj->entity);
        rd->color_scale = color->computed_color_;

        auto transform_matrix_pool = g_engine_api.World_getComponentPool(obj->world, g_transform_matrix_component_id);
        auto transform_matrix = (TransformMatrixComponent*)g_engine_api.Pool_get(transform_matrix_pool, obj->entity);
        rd->transform = transform_matrix->transform_matrix;

        rd->material_hash = view->material_hash;
    }
} // namespace ViewTraitLoaderOp


static bool __addViewComponent (GpuTaskRunnerHandle runner, ViewDefLoadInfo* vdinf) {
    return ViewCallbackManager::dispatchOnAddViewComponent(runner, vdinf);
}


static Trait* __onLoad (ObjectLoadContext* ctx, Object* obj, ObjectDef* obj_def, TraitDefHeader* trait_def) {
    ctx->view_def_infos.push_back({obj, obj_def, (ViewDefHeader*)trait_def, nullptr, __addViewComponent});
    return (Trait*)1;
}


static void* __onGetSpecificUpdateFuncId (TraitDefHeader* trait_def) {
    return ViewCallbackManager::dispatchOnGetSpecificUpdateFuncId(trait_def);
}


static bool __View_onAddViewComponent (GpuTaskRunnerHandle runner, ViewDefLoadInfo* vdinf) {
    return ViewTraitLoaderOp::addViewComponent(runner, vdinf, nullptr) != nullptr;
}


static void* __View_onGetSpecificUpdateFuncId (TraitDefHeader* trait_def) {
    return nullptr;
}


void FunGateRegister__ViewTrait () {
    TraitCallbackManager::registerOnLoad("View", __onLoad, 1, OnTraitUpdateType::SPECIFIC);
    TraitCallbackManager::registerOnGetSpecificUpdateFuncId(hashString64("View"), __onGetSpecificUpdateFuncId);

    ViewCallbackManager::registerFuncs("View", __View_onAddViewComponent, __View_onGetSpecificUpdateFuncId);
}


} // namespace fun_gate