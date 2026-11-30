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
#include <def/view/sprite_view_def.h>

#include "../core/view_callback_manager.h"
#include "../object.h"
#include "../object_load_context.h"
#include "../project.h"
#include "../scene.h"
#include "./sprite_view_data.h"
#include "./view_trait_loader.h"



namespace fun_gate {


extern ComponentID g_transform_matrix_component_id;
extern ComponentID g_color_component_id;
extern ComponentID g_view_component_id;
extern Project g_project;


static void __sprite_view_onFillRenderData (FillRenderDataObject* obj, FillRenderDataContext* ctx);


static void __onUpdate (SpriteViewData* svd, float delta_time) {
    if (svd->repeat_count != kSpriteInfinityRepeat && (svd->cur_repeat_idx >= svd->repeat_count || svd->cur_repeat_idx < 0))
        return;

    if (svd->is_start_frame == true) {
        svd->is_start_frame = false;
        return;
    }

    svd->elapsed_frame_time += delta_time;

    auto delta_frame = (int32_t)(svd->elapsed_frame_time * g_project.fps());
    if (delta_frame != 0)
        svd->elapsed_frame_time -= (float)delta_frame / g_project.fps();

    while (delta_frame != 0) {
        auto& cell = svd->cells[svd->cur_cell_idx];

        auto next_frame_idx = svd->cur_frame_idx + delta_frame;
        if (next_frame_idx >= 0 && next_frame_idx < cell.duration_frm) {
            // stay same cell
            svd->cur_frame_idx = next_frame_idx;
            break;
        }


        if (next_frame_idx >= cell.duration_frm) {
            // to next cell
            delta_frame -= cell.duration_frm - svd->cur_frame_idx;
            svd->cur_cell_idx += 1;
            svd->owner->scene()->should_update_render_data(true);

            // check sprite is over
            if (svd->cur_cell_idx >= svd->cells.len) {
                svd->cur_repeat_idx += 1;

                auto no_more_repeat = svd->repeat_count != kSpriteInfinityRepeat && svd->cur_repeat_idx >= svd->repeat_count;
                if (no_more_repeat == true) {
                    svd->cur_cell_idx = svd->cells.len - 1;
                    break;
                }

                if (svd->repeat_count == kSpriteInfinityRepeat)
                    svd->cur_repeat_idx -= 1;

                // to start cell
                svd->cur_cell_idx = 0;
            }
            
            svd->cur_frame_idx = 0;

        }else {
            // to prev cell
            delta_frame += svd->cur_frame_idx + 1;
            svd->cur_cell_idx -= 1;
            svd->owner->scene()->should_update_render_data(true);

            // check sprite is over
            if (svd->cur_cell_idx < 0) {
                svd->cur_repeat_idx -= 1;

                auto no_more_repeat = svd->repeat_count != kSpriteInfinityRepeat && svd->cur_repeat_idx < 0;
                if (no_more_repeat == true) {
                    svd->cur_cell_idx = 0;
                    break;
                }

                if (svd->repeat_count == kSpriteInfinityRepeat)
                    svd->cur_repeat_idx += 1;

                // to end cell
                svd->cur_cell_idx = svd->cells.len - 1;
            }
            
            svd->cur_frame_idx = svd->cells[svd->cur_cell_idx].duration_frm - 1;
        }
    }
}


static bool __addViewComponent (GpuTaskRunnerHandle runner, ViewDefLoadInfo* vdinf) {
#ifndef NO_GRAPHICS
    auto view_def = (SpriteViewDef*)vdinf->view_def;
    view_def->header.on_fill_render_data = __sprite_view_onFillRenderData;

    auto world = g_engine_api.GpuTaskRunner_get_world(runner);
    auto svd = new (g_engine_api.World_pushStackAllocator(world, sizeof(SpriteViewData))) SpriteViewData();
    svd->owner          = vdinf->obj;
    svd->repeat_count   = view_def->repeat_count;
    svd->cur_repeat_idx = view_def->start_repeat_idx;

    auto view = ViewTraitLoaderOp::addViewComponent(runner, vdinf, svd);
    if (view == nullptr)
        return false;


    auto memory = g_engine_api.GpuTaskRunner_get_memory(runner);


    /// cells
    ecs::ArrayOp::createArray(&svd->cells, g_engine_api.World_getStackAllocator(world), view_def->cells.len);
    for (uint32_t ci=0; ci<svd->cells.len; ++ci) {
        auto& def = view_def->cells[ci];
        auto& cell = svd->cells[ci];

        cell.duration_frm = def.duration_frm;

        // load texture
        if (def.texture.texture_path.len <= 0) {
            cell.texture_handle = view->texture_handles[0];

        }else {
            auto tr = Rect<float>{ 0, 0, 1, 1 };
            auto tex_region =
                    Rect<float>{
                        tr.x() + def.texture.region[0] * tr.w(),
                        tr.y() + def.texture.region[1] * tr.h(),
                        def.texture.region[2] * tr.w(),
                        def.texture.region[3] * tr.h()
                    };
            cell.texture_handle =
                    g_engine_api.GpuTaskMemory_loadTexture(
                        memory,
                        def.texture.texture_path.ptr.get(),
                        &tex_region,
                        def.texture.need_gamma_correction
                    );
            if (cell.texture_handle.isValid() == false) {
                LOG_ERROR("failed to load texture for Sprite --- %s", vdinf->obj->makeObjPath().c_str());
                return false;
            }

            auto& texture_rect = cell.texture_handle.region;
            auto& img_reg = def.image_region;
            texture_rect.set(
                texture_rect.x() + img_reg[0] * texture_rect.w(),
                texture_rect.y() + texture_rect.h() - img_reg[3] * texture_rect.h() - img_reg[1] * texture_rect.h(),
                img_reg[2] * texture_rect.w(),
                img_reg[3] * texture_rect.h()
            );
        }


        // load sampler
        if (def.sampler.mag_filter == GpuFilterMode::NONE) {
            cell.sampler_handle = view->sampler_handles[0];

        }else {
            cell.sampler_handle =
                    g_engine_api.GpuTaskMemory_loadSampler(
                        memory,
                        def.sampler.mag_filter,
                        def.sampler.min_filter,
                        def.sampler.wrap_s,
                        def.sampler.wrap_t,
                        def.sampler.mip_levels,
                        def.sampler.compare_enable
                    );
            if (cell.sampler_handle.isValid() == false) {
                LOG_ERROR("failed to load sampler for Sprite --- %s", vdinf->obj->makeObjPath().c_str());
                return false;
            }
        }


        // others
        memcpy(cell.image_size, def.image_size, sizeof(float) * 2);
        memcpy(cell.pivot     , def.pivot     , sizeof(float) * 2);
        cell.material_hash = def.material_hash;
        

        // revise image_size
        auto& tex_reg = cell.texture_handle.region;
        if (cell.image_size[0] == 0.f && cell.image_size[1] == 0.f) {
            auto texture_page_width = g_engine_api.GpuTaskRunner_get_texture_book_page_width(runner);
            cell.image_size[0] = tex_reg.w() * texture_page_width;
            cell.image_size[1] = tex_reg.h() * texture_page_width;
        }else if (cell.image_size[0] == 0.f) {
            cell.image_size[0] = cell.image_size[1] * tex_reg.w() / tex_reg.h();
        }else if (cell.image_size[1] == 0.f) {
            cell.image_size[1] = cell.image_size[0] * tex_reg.h() / tex_reg.w();
        }
    }


    // add on update func
    auto scene = vdinf->obj->scene();
    scene->addOnUpdateFunc(vdinf->obj->entity(), svd, (EcsOnUpdateObjFunc)__onUpdate);

#endif // #ifndef NO_GRAPHICS

    return true;
}


static void* __onGetSpecificUpdateFuncId (TraitDefHeader* trait_def) {
    auto view_def = (ViewDefHeader*)trait_def;
    return (void*)view_def->view_type_hash;
}


void FunGateRegister__SpriteView () {
    ViewCallbackManager::registerFuncs("Sprite", __addViewComponent, __onGetSpecificUpdateFuncId);
}


static void __sprite_view_onFillRenderData (FillRenderDataObject* obj, FillRenderDataContext* ctx) {

    auto view = obj->view;
    ASSERT(view->mesh_handle.isValid(), "mesh_handle is invalid");

    auto rd = ctx->render_data->push({});
    auto svd = (SpriteViewData*)obj->user_data;
    auto& cell = svd->cells[svd->cur_cell_idx];

    rd->entity = obj->entity;

    rd->mesh_handle = view->mesh_handle;

    rd->texture_data_count = 1;
    {
        auto& td = rd->texture_data[0];
        td.texture_page_idx = cell.texture_handle.page_idx;
        td.texture_rect     = cell.texture_handle.region;

        td.sampler_idx = cell.sampler_handle.idx;
    }


    auto color_pool = g_engine_api.World_getComponentPool(obj->world, g_color_component_id);
    auto color = (ColorComponent*)g_engine_api.Pool_get(color_pool, obj->entity);
    rd->color_scale = color->computed_color_;


    rd->material_hash = cell.material_hash;


    /// set transform
    auto transform_matrix_pool = g_engine_api.World_getComponentPool(obj->world, g_transform_matrix_component_id);
    auto transform_matrix = (TransformMatrixComponent*)g_engine_api.Pool_get(transform_matrix_pool, obj->entity);
    rd->transform = transform_matrix->transform_matrix;

    // image size
    rd->transform = glm::scale(rd->transform, glm::vec3(cell.image_size[0], cell.image_size[1], 1.f));

    // pivot
    rd->transform = glm::translate(rd->transform, glm::vec3(-cell.pivot[0], -cell.pivot[1], 0.f));
}


} // namespace fun_gate