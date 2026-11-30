#include <common/content_entry.h>

#include <common/core/log.h>
#include <common/core/math.h>
#include <common/game_loop/game_loop_data.h>
#include <common/init/content_init_data.h>
#include <common/engine_api.h>
#include <fun_tree/funtree_generated_code_entry.h>
#include <fun_tree/funtree_generated_lambda_entry.h>

#include "./core/var.h"
#include "./project.h"
#include "./scene.h"



namespace fun_gate {


struct KeyEvent;
struct PointerEvent;



#if defined(CONTENT_NO_EXPORTS)
extern EngineAPI g_engine_api;
#else
EngineAPI g_engine_api;
#endif

Project g_project;

ComponentID g_action_state_component_id = 0;
ComponentID g_color_component_id = 0;
ComponentID g_hierarchy_component_id = 0;
ComponentID g_transform_component_id = 0;
ComponentID g_transform_matrix_component_id = 0;
ComponentID g_view_component_id = 0;


extern void ContentPlugin_RegisterAll ();


extern "C" {
    bool ContentEntry_init (EngineAPI* engine_api, ContentInitData* content_init_data) {

        g_engine_api = *engine_api;

        g_action_state_component_id     = g_engine_api.ComponentIDManager_registerComponentID(hashString64("ActionState"    ));
        g_color_component_id            = g_engine_api.ComponentIDManager_registerComponentID(hashString64("Color"          ));
        g_hierarchy_component_id        = g_engine_api.ComponentIDManager_registerComponentID(hashString64("Hierarchy"      ));
        g_transform_component_id        = g_engine_api.ComponentIDManager_registerComponentID(hashString64("Transform"      ));
        g_transform_matrix_component_id = g_engine_api.ComponentIDManager_registerComponentID(hashString64("TransformMatrix"));
        g_view_component_id             = g_engine_api.ComponentIDManager_registerComponentID(hashString64("View"           ));

        FuntreeGeneratedCode_load  ();
        FuntreeGeneratedLambda_load();

        ContentPlugin_RegisterAll();

        auto prj_inited =
                g_project.init(
                        content_init_data->fps,
                        content_init_data->window_width,
                        content_init_data->window_height,
                        content_init_data->main_scene_path,
                        content_init_data->global_def
                );
        if (prj_inited == false)
            return false;

        LOG_TRACE("content initialized.");

        return true;
    }


    void ContentEntry_shutdown () {
        g_project.shutdown();

        FuntreeGeneratedLambda_unload();
        FuntreeGeneratedCode_unload  ();
    }


    void ContentEntry_shutdownFast () {
        g_project.shutdownFast();
    }


    void ContentEntry_onGameLoop (GameLoopData* loop_data) {

        int win_w = g_engine_api.App_get_window_width ();
        int win_h = g_engine_api.App_get_window_height();
        auto window_reshaped = win_w > 0 && win_h > 0 && (win_w != g_project.window_width() || win_h != g_project.window_height());
        if (window_reshaped)
            g_project.reshapeWindow(win_w, win_h);


        g_project.processInput(
                loop_data->key_events,
                loop_data->key_event_count,
                loop_data->pointer_events,
                loop_data->pointer_event_count
        );

        g_project.update(loop_data->delta_time);


        // for scenes
        auto start_idx = math::max(g_project.getSceneCount() - g_project.active_scene_count(), (size_t)0);
        for (auto si=start_idx; si<g_project.getSceneCount(); ++si) {
            auto scene = g_project.getScene(si);
            SceneVarAllocator::cur_world = scene->world();
            scene->update(loop_data->delta_time, loop_data->present_data);
        }

    }
}  // extern "C"



} // namespace fun_gate