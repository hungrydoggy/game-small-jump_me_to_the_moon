#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <common/core/assert.h>
#include <common/font/glyph.h>
#include <common/render/fill_render_data_context.h>
#include <common/render/fill_render_data_object.h>
#include <common/component/color.h>
#include <common/component/transform_matrix.h>
#include <common/component/view.h>
#include <common/op/ecs_string.h>
#include <common/common_types.h>
#include <def/gpu/gpu_task_config_def.h>
#include <def/object/object_def.h>
#include <def/view/text_view_def.h>

#include "../core/view_callback_manager.h"
#include "../object.h"
#include "../object_load_context.h"
#include "../scene.h"
#include "./text_view_data.h"
#include "./view_trait_loader.h"



namespace fun_gate {


extern ComponentID g_transform_matrix_component_id;
extern ComponentID g_color_component_id;
extern ComponentID g_view_component_id;


static void __text_view_onFillRenderData (FillRenderDataObject* obj, FillRenderDataContext* ctx);


static bool __addViewComponent (GpuTaskRunnerHandle runner, ViewDefLoadInfo* vdinf) {
#ifndef NO_GRAPHICS
    auto view_def = (TextViewDef*)vdinf->view_def;
    view_def->header.view_header.on_fill_render_data = __text_view_onFillRenderData;
    view_def->header.view_header.max_render_data_count = view_def->max_text_len;


    // make TextViewData
    auto world = g_engine_api.GpuTaskRunner_get_world(runner);
    auto world_alloc = g_engine_api.World_getStackAllocator(world);
    auto wmark = ecs::StackAllocatorOp::getMarker(world_alloc);

    auto txtv_data = ecs::StackAllocatorOp::push<TextViewData>(world_alloc);

    txtv_data->mtsdf_header.outline_width       =   view_def->header.outline_width    / view_def->font_size;
    txtv_data->mtsdf_header.shadow_spread       =   view_def->header.shadow_spread    / view_def->font_size;
    txtv_data->mtsdf_header.shadow_uv_offset[0] =   view_def->header.shadow_offset[0] / view_def->font_size;
    txtv_data->mtsdf_header.shadow_uv_offset[1] = - view_def->header.shadow_offset[1] / view_def->font_size;
    memcpy(txtv_data->mtsdf_header.outline_color, view_def->header.outline_color, sizeof(float) * 4);
    memcpy(txtv_data->mtsdf_header.shadow_color , view_def->header.shadow_color , sizeof(float) * 4);

    ecs::ArrayOp::createStackArray(&txtv_data->codepoints, world_alloc, view_def->max_text_len);
    txtv_data->codepoints.count = view_def->max_text_len;
    ecs::U32StringOp::convertUtf8ToUtf32(txtv_data->codepoints.ptr, view_def->text.ptr.get(), view_def->text.len);

    txtv_data->font_size         = view_def->font_size;
    txtv_data->space_scale       = view_def->space_scale;
    txtv_data->line_height_scale = view_def->line_height_scale;
    txtv_data->advance_scale     = view_def->advance_scale;
    memcpy(txtv_data->pivot, view_def->pivot, sizeof(float) * 2);


    // load font
    auto memory = g_engine_api.GpuTaskRunner_get_memory(runner);
    txtv_data->font = g_engine_api.Font_loadFont(world, memory, view_def->font_path.ptr.get());
    if (txtv_data->font == nullptr) {
        ecs::StackAllocatorOp::popToMarker(world_alloc, wmark);
        return false;
    }
    txtv_data->mtsdf_header.basic_font_resolution_scale = g_engine_api.Font_get_basic_font_resolution_scale(txtv_data->font);
    txtv_data->mtsdf_header.msdf_pixel_range            = g_engine_api.Font_get_msdf_pixel_range           (txtv_data->font);


    // add view component
    auto view = ViewTraitLoaderOp::addViewComponent(runner, vdinf, txtv_data);
    if (view == nullptr)
        return false;

#endif // #ifndef NO_GRAPHICS

    return true;
}


static void* __onGetSpecificUpdateFuncId (TraitDefHeader* trait_def) {
    return nullptr;
}


void FunGateRegister__TextView () {
    ViewCallbackManager::registerFuncs("Text", __addViewComponent, __onGetSpecificUpdateFuncId);
}


static void __text_view_onFillRenderData (FillRenderDataObject* obj, FillRenderDataContext* ctx) {
#ifndef NO_GRAPHICS
    auto view = obj->view;
    ASSERT(view->mesh_handle.isValid(), "mesh_handle is invalid");

    auto tvd = (TextViewData*)obj->user_data;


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


    // fill render data
    auto& tex_handle = view->texture_handles[0];
    auto& sam_handle = view->sampler_handles[0];
    auto& codepoint_glyph_map = *(ecs::FixedHashMap<uint32_t, Glyph>*)g_engine_api.Font_get_codepoint_glyph_map(tvd->font);
    float offset_x = 0.f;
    float offset_y = -tvd->font_size * tvd->line_height_scale;
    float text_area_width  = 0.f;
    float text_area_height = 0.f;
    auto render_data_start_idx = ctx->render_data->count;
    for (uint32_t ci=0; ci<tvd->codepoints.count; ++ci) {
        auto codepoint = tvd->codepoints[ci];
        if (codepoint == 0)
            break;

        // special codepoints
        switch (codepoint) {
            case ecs::U32StringOp::kSpace:
                offset_x += tvd->font_size * tvd->space_scale * tvd->advance_scale;
                continue;
            case ecs::U32StringOp::kTab:
                offset_x += tvd->font_size * tvd->space_scale * tvd->advance_scale * 4;
                continue;
            case ecs::U32StringOp::kNewLine:
                offset_x = 0;
                offset_y -= tvd->font_size * tvd->line_height_scale;
                continue;
            case ecs::U32StringOp::kCarriageReturn:
                continue;
            default:
                break;
        }


        auto glyph = codepoint_glyph_map.find(codepoint);

        auto rd = ctx->render_data->push({});
        rd->entity = obj->entity;
        rd->mesh_handle = view->mesh_handle;
        rd->texture_data_count = 1;
        {
            auto& td = rd->texture_data[0];
            td.texture_page_idx = tex_handle.page_idx;
            td.texture_rect     = tex_handle.region;
            td.sampler_idx      = sam_handle.idx;

            auto& tex_rect = td.texture_rect;
            if (glyph != nullptr) {
                tex_rect.set(
                        tex_rect.x() + glyph->region.x() * tex_handle.region.w(),
                        tex_rect.y() + glyph->region.y() * tex_handle.region.h(),
                        glyph->region.w() * tex_handle.region.w(),
                        glyph->region.h() * tex_handle.region.h()
                );
            }
        }
        rd->color_scale = color;
        rd->material_hash = view->material_hash;


        /// set transform
        rd->transform = glm::mat4(1.f);

        // offset
        Lrtb<float> glyph_plane = (glyph)? glyph->plane : Lrtb<float>{ -0.24f, 0.5f, 0.75f, 0.f };
        rd->transform =
                glm::translate(
                    rd->transform,
                    glm::vec3(
                        offset_x + glyph_plane.l() * tvd->font_size,
                        offset_y + glyph_plane.b() * tvd->font_size,
                        0.f
                    )
                );

        // image size
        rd->transform =
                glm::scale(
                    rd->transform,
                    glm::vec3(
                        (glyph_plane.r() - glyph_plane.l()) * tvd->font_size,
                        (glyph_plane.t() - glyph_plane.b()) * tvd->font_size,
                        1.f
                    )
                );


        // to next
        auto glyph_advance = (glyph)? glyph->advance : 0.8f;
        offset_x += tvd->font_size * glyph_advance * tvd->advance_scale;
        text_area_width  = math::max(text_area_width ,  offset_x);
        text_area_height = math::max(text_area_height, -offset_y);
    }


    // apply pivot
    float pivot_offset_x = -tvd->pivot[0] * text_area_width;
    float pivot_offset_y = (1.f - tvd->pivot[1]) * text_area_height;
    for (uint32_t ri=render_data_start_idx; ri<ctx->render_data->count; ++ri) {
        auto& rd = ctx->render_data->ptr[ri];
        rd.transform = glm::translate(transform_matrix, glm::vec3(pivot_offset_x, pivot_offset_y, 0.f)) * rd.transform;
    }
#endif  // #ifndef NO_GRAPHICS
}


} // namespace fun_gate