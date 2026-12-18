#include "./soundfont_shared.h"

#include <string.h>

#include <common/core/log.h>
#include <common/ecs/stack_allocator.h>
#include <common/engine_api.h>

#ifndef NO_GRAPHICS
#include "../tsf/tsf.h"
#endif



using namespace fun_gate;


namespace fun_gate {
    extern EngineAPI g_engine_api;
}


namespace fun_groovebox {


SoundFontShared::~SoundFontShared () {
#ifndef NO_GRAPHICS
    if (handle_ != nullptr) {
        tsf_close(handle_);
        handle_ = nullptr;
    }
#endif
}


bool SoundFontShared::load (char const* asset_rel_path) {
    if (asset_rel_path == nullptr || asset_rel_path[0] == '\0') {
        LOG_ERROR("SoundFontShared::load missing soundfont path");
        return false;
    }

#ifndef NO_GRAPHICS
    ecs::ScopedMarker frame_mark(g_engine_api.get_FrameAllocator());

    bool const is_abs     = (asset_rel_path[0] == '/') || (asset_rel_path[0] != '\0' && asset_rel_path[1] == ':');
    bool const has_assets = (strncmp(asset_rel_path, "assets/", 7) == 0 || strncmp(asset_rel_path, "assets\\", 7) == 0);

    char* full_path = nullptr;
    if (is_abs) {
        size_t len = strlen(asset_rel_path);
        full_path  = (char*)g_engine_api.FrameAllocator_push(len + 1);
        memcpy(full_path, asset_rel_path, len + 1);
    } else {
        char const* prj_root = g_engine_api.get_project_root_path();
        char const* mid      = has_assets ? "/" : "/assets/";
        size_t len_root = strlen(prj_root);
        size_t len_mid  = strlen(mid);
        size_t len_rel  = strlen(asset_rel_path);

        full_path = (char*)g_engine_api.FrameAllocator_push(len_root + len_mid + len_rel + 1);
        memcpy(full_path,                      prj_root      , len_root);
        memcpy(full_path + len_root,           mid           , len_mid );
        memcpy(full_path + len_root + len_mid, asset_rel_path, len_rel + 1);
    }

    handle_ = tsf_load_filename(full_path);
    if (handle_ == nullptr) {
        LOG_ERROR("SoundFontShared::load failed tsf_load_filename --- %s", full_path);
        return false;
    }
#endif

    return true;
}


} // namespace fun_groovebox