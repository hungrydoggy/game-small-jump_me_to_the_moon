#pragma once

#include <unordered_map>
#include <vector>



namespace fun_gate {


struct Object;
struct ObjectDef;
struct VertexDef;
struct ViewDefHeader;
struct ViewDefLoadInfo;


struct ObjectLoadContext {

    using AddViewComponentFunc = bool (*) (GpuTaskRunnerHandle runner, ViewDefLoadInfo* vdinf);


    std::vector<ViewDefLoadInfo> view_def_infos;
    std::unordered_map<ObjectDef*, Object*> def_obj_map;
};


struct ViewDefLoadInfo {
    Object* obj;
    ObjectDef* obj_def;
    ViewDefHeader* view_def;
    VertexDef* vertex_def;
    ObjectLoadContext::AddViewComponentFunc add_view_component_func;
};


} // namespace fun_gate
