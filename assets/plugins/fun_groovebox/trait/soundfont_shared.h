#pragma once

#include <common/core/getset.h>
#include <common/ecs_handles.h>



struct tsf;


namespace fun_groovebox {


class SoundFontShared {
public: // get/set
    GETTER(tsf*, handle)


public: // methods
    SoundFontShared  () = default;
    ~SoundFontShared ();

    bool load (char const* asset_rel_path);


private: // vars
    tsf* handle_ = nullptr;
};


} // namespace fun_groovebox