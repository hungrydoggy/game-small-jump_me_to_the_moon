#include <common/editor_cmd_entry.h>

#include <ctime>
#include <filesystem>
#include <inttypes.h>
#include <unordered_map>
#include <set>
#include <sstream>
#include <vector>

#include <common/core/file.h>
#include <common/core/log.h>
#include <common/core/string_modifier.h>
#include <common/ecs/circular_allocator.h>
#include <common/ecs/stack_allocator.h>
#include <common/op/code_lambda_scanner.h>
#include <common/op/ecs_fixed_hash_map.h>
#include <common/common_types.h>
#include <common/editor_cmd.h>
#include <common/engine_api.h>

#ifndef NDEBUG
    #include <def/object/scene_def.h>
    #include <fun_tree/content/map.h>
    #include <fun_tree/content/value.h>
    #include <fun_tree/fun_tree.h>

    #include "./process_op.h"

#if defined(_WINDOWS)
    #define WIN32_LEAN_AND_MEAN
    #include <windows.h>
#elif defined(__APPLE__)
    #include <mach-o/dyld.h>
#else
    #include <unistd.h>
#endif

#endif  // #ifndef NDEBUG

#include "../project.h"
#include "../scene.h"



namespace fun_gate {


#ifndef NDEBUG
extern EngineAPI g_engine_api;
extern Project   g_project;

ecs::CircularAllocator g_cmd_alloc;
std::unordered_map<StringHash64, EditorCommandFunc> g_command_map;

std::string g_last_open_path;
std::set<std::string> g_last_open_file_dependencies;
int64_t g_last_try_building_time = 0;
#endif  // #ifndef NDEBUG


static void __initEditorCMD (EditorCMD* out_editor_cmd);
static void __loadReverseDepencencyMap (std::unordered_map<std::string, std::vector<string>>& out_reverse_dependency_map);
static void __registerDefaultCMDs (EditorCMD* editor_cmd);


extern "C" {
bool EditorCMDEntry_init (
        EditorCMD* out_editor_cmd, EngineAPI* engine_api
) {

#ifndef NDEBUG
    g_engine_api   = *engine_api;

    g_cmd_alloc.size = 1024 * 1024 * 10;
    g_cmd_alloc.base = new uint8_t[g_cmd_alloc.size];

    ProcessOp::enableConsoleAnsiAndUtf8();
#endif  // #ifndef NDEBUG

    __initEditorCMD(out_editor_cmd);

    return true;
}

void EditorCMDEntry_shutdown () {
#ifndef NDEBUG
    delete[] g_cmd_alloc.base;
    g_cmd_alloc.base = nullptr;
    g_cmd_alloc.size = 0;
#endif  // #ifndef NDEBUG
}
}  // extern "C"




static ecs::CircularAllocator* __getCMDAllocator () {
#ifndef NDEBUG
    return &g_cmd_alloc;
#else
    return nullptr;
#endif  // #ifndef NDEBUG
}


static char const* __get_last_open_path () {
#ifndef NDEBUG
    return g_last_open_path.c_str();
#else
    return nullptr;
#endif  // #ifndef NDEBUG
}


static inline bool __isAssetUpdated (string const& asset_path, string const& dep_path) {
#ifndef NDEBUG
    auto asset_lwt = File::getLastWriteTime(asset_path.c_str());
    if (asset_lwt <= g_last_try_building_time)
        return false;

    if (File::exists(dep_path.c_str()) == true) {
        auto dep_lwt = File::getLastWriteTime(dep_path.c_str());
        if (asset_lwt <= dep_lwt)
            return false;
    }

    return true;
#else
    return false;
#endif  // #ifndef NDEBUG
}


static bool __isLastOpenFileUpdated () {
#ifndef NDEBUG
    if (g_last_open_path == "")
        return false;


    std::stringstream ss;
    ss << g_engine_api.get_project_root_path() << "/assets/";
    auto assets_dir = ss.str();

    ss.str("");
    ss << g_engine_api.get_project_root_path() << "/funtree_generated/dep_gen/";
    auto dep_dir = ss.str();

    for (auto& file_path : g_last_open_file_dependencies) {
        ss.str("");
        ss << assets_dir << file_path;
        auto asset_path = ss.str();

        ss.str("");
        ss << dep_dir << std::to_string(hashString64(file_path.c_str())) << ".dep";
        auto dep_path = ss.str();

        auto is_dep_outdated = __isAssetUpdated(asset_path, dep_path);
        if (is_dep_outdated)
            return true;
    }
#endif  // #ifndef NDEBUG

    return false;
}


static bool __isLastOpenFileCodeLambdaUpdated () {
#ifndef NDEBUG
    if (g_last_open_path == "")
        return false;


    std::stringstream ss;
    ss << g_engine_api.get_project_root_path() << "/assets/";
    auto assets_dir = ss.str();

    ss.str("");
    ss << g_engine_api.get_project_root_path() << "/funtree_generated/code_lambda_hash_gen/";
    auto code_lambda_hash_dir = ss.str();

    for (auto& file_path : g_last_open_file_dependencies) {
        ss.str("");
        ss << assets_dir << file_path;
        auto asset_path = ss.str();

        ss.str("");
        ss << code_lambda_hash_dir << std::to_string(hashString64(file_path.c_str())) << ".hash";
        auto code_lambda_hash_path = ss.str();


        // make code_lambda_hash
        StringHash64 code_lambda_hash = 0;
        {
            if (File::exists(asset_path.c_str()) == false)
                return true;
            
            size_t file_size;
            File::getFileSize(&file_size, asset_path.c_str());

            string content;
            content.resize(file_size);
            File::readFile((uint8_t*)content.data(), asset_path.c_str(), file_size);

            code_lambda_hash = CodeLambdaScannerOp::scanAndMakeHash(content.c_str());
        }


        // load last_code_lambda_hash
        StringHash64 last_code_lambda_hash = 0;
        {
            if (File::exists(code_lambda_hash_path.c_str()) == false)
                return true;

            size_t file_size;
            File::getFileSize(&file_size, code_lambda_hash_path.c_str());
            if (file_size != sizeof(StringHash64))
                return true;

            File::readFile((uint8_t*)&last_code_lambda_hash, code_lambda_hash_path.c_str(), sizeof(StringHash64));
        }


        if (code_lambda_hash != last_code_lambda_hash)
            return true;
    }
#endif  // #ifndef NDEBUG


    return false;
}


static ExecuteCommandResult __executeCommand (StringHash64 command_hash, CommandArg const* args, uint32_t arg_count) {
#ifndef NDEBUG
    if (g_command_map.contains(command_hash) == false) {
        LOG_ERROR("unknown command --- %" PRIu64, command_hash);
        return ExecuteCommandResult::UNKNOWN_COMMAND;
    }

    return g_command_map[command_hash](args, arg_count);
#else
    return ExecuteCommandResult::SUCCESS;
#endif  // #ifndef NDEBUG
}


static bool __hasCommand (StringHash64 command_hash) {
#ifndef NDEBUG
    return g_command_map.contains(command_hash);
#else
    return true;
#endif  // #ifndef NDEBUG
}


static void __registerCommand (StringHash64 command_hash, EditorCommandFunc func) {
#ifndef NDEBUG
    g_command_map[command_hash] = func;
#endif  // #ifndef NDEBUG
}


static void __unregisterCommand (StringHash64 command_hash, EditorCommandFunc func) {
#ifndef NDEBUG
    g_command_map.erase(command_hash);
#endif  // #ifndef NDEBUG
}


static void __initEditorCMD (EditorCMD* editor_cmd) {
    #define APPLY_API(NAME) \
        editor_cmd->NAME  = __ ## NAME

    APPLY_API(getCMDAllocator);
    APPLY_API(get_last_open_path);
    APPLY_API(isLastOpenFileUpdated);
    APPLY_API(isLastOpenFileCodeLambdaUpdated);
    APPLY_API(executeCommand);
    APPLY_API(hasCommand);
    APPLY_API(registerCommand);
    APPLY_API(unregisterCommand);

    #undef APPLY_API


#ifndef NDEBUG
    __registerDefaultCMDs(editor_cmd);
#endif  // #ifndef NDEBUG
}


#ifndef NDEBUG
constexpr uint32_t kMaxArgs = 31;
constexpr uint32_t kInvalidArgIdx = 0xFFFFFFFF;
static uint32_t __findEmptyArgIdxByMask (uint32_t essential_mask, uint32_t arg_count, uint32_t idx, char const* correct_format) {
    for (uint32_t ai=0; ai<arg_count; ++ai) {
        if ((essential_mask & (1 << ai)) == 0)
            return ai;
    }

    
    LOG_ERROR("invalid args[%u] --- too many args\ncorrect format:  %s", idx, correct_format);
    return kInvalidArgIdx;
}


static uint32_t __findArgIdxInValidationFormat (
        std::vector<CommandArg> const& format, StringHash64 key_hash, uint32_t idx, char const* correct_format
) {
    for (uint32_t ai=0; ai<format.size(); ++ai) {
        if (format[ai].key_hash == key_hash)
            return ai;
    }


    LOG_ERROR("invalid args[%u] --- no arg for key\ncorrect format:  %s", idx, correct_format);
    return kInvalidArgIdx;
}


static bool __validationArgs (
        std::vector<CommandArg>& out,
        uint32_t essential_count,
        CommandArg const* args,
        uint32_t arg_count,
        char const* correct_format
) {
    // validation
    uint32_t essential_mask = 0;
    for (uint32_t ai=0; ai<arg_count; ++ai) {
        auto& a = args[ai];

        uint32_t target_idx;
        if (a.key_hash == 0)
            target_idx = __findEmptyArgIdxByMask(essential_mask, out.size(), ai, correct_format);
        else
            target_idx = __findArgIdxInValidationFormat(out, a.key_hash, ai, correct_format);
        if (target_idx == kInvalidArgIdx)
            return false;

        essential_mask |= 1 << target_idx;

        auto& t = out[target_idx];
        if (t.type != a.type) {
            LOG_ERROR("invalid type of args[%u]\ncorrect format:  %s", ai, correct_format);
            return false;
        }

        t = a;
    }


    // check essential
    for (uint32_t ei=0; ei<essential_count; ++ei) {
        if ((essential_mask & (1 << ei)) == 0) {
            LOG_ERROR("omit essential arg --- args[%u]\ncorrect format:  %s", ei, correct_format);
            return false;
        }
    }
    return true;
}



static void __loadDependencies (std::set<std::string>& out_dependencies, string const& file_path) {

    if (out_dependencies.contains(file_path))
        return;

    out_dependencies.insert(file_path);

    // read dep file
    std::stringstream ss;
    ss      << g_engine_api.get_project_root_path() << "/funtree_generated/dep_gen/"
            << std::to_string(hashString64(file_path.c_str())) << ".dep";
    auto dep_path = ss.str();
    if (File::exists(dep_path.c_str()) == false)
        return;
    
    size_t file_size;
    File::getFileSize(&file_size, dep_path.c_str());

    string content;
    content.resize(file_size);
    File::readFile((uint8_t*)content.data(), dep_path.c_str(), file_size);


    // parse dependencies
    std::vector<std::string> dependencies;
    StringModifier(content).split(dependencies, '\n');


    for (auto& dep : dependencies) {
        if (dep != "")
            __loadDependencies(out_dependencies, dep);
    }
}

static void __updateLastOpenPath (char const* path) {

    g_last_open_path = path;

    g_last_open_file_dependencies.clear();
    __loadDependencies(g_last_open_file_dependencies, g_last_open_path);
}


static ExecuteCommandResult __loadAsset_scene (char const* path) {

    // load scene def
    auto engine_alloc = g_engine_api.get_engine_stack_alloc();
    ecs::ScopedMarker engine_alloc_scoped(engine_alloc);
    auto def = ecs::StackAllocatorOp::push<SceneDef>(engine_alloc);
    auto def_loaded = fun_tree::FunTree::load(def, (FunTreeStackAllocator*)engine_alloc, path);
    if (def_loaded == false) {
        LOG_ERROR("cannot load scene def --- %s", path);
        return ExecuteCommandResult::FAILURE;
    }


    // pop all scenes
    while (g_project.popScene())
        ;


    // load scene
    auto scene = std::make_shared<Scene>();
    auto scene_loaded = scene->load(def);
    if (scene_loaded == false) {
        LOG_ERROR("cannot load scene --- %s", path);
        return ExecuteCommandResult::FAILURE;
    }


    // push scene
    g_project.pushScene(scene);
    __updateLastOpenPath(path);

    return ExecuteCommandResult::SUCCESS;
}


static ExecuteCommandResult __loadAsset_withShell (char const* shell_path, char const* path) {

    auto engine_alloc = g_engine_api.get_engine_stack_alloc();
    ecs::ScopedMarker engine_alloc_scoped(engine_alloc);


    // set 'this' of ref_map
    fun_tree::FunTree::ScopedStackAlloc scoped_alloc((FunTreeStackAllocator*)engine_alloc);
    auto ref_map = fun_tree::FunTree::allocate<fun_tree::Map>(path);
    ref_map->add("this", fun_tree::FunTree::allocate<fun_tree::Value>(fun_tree::Var(path), path));


    // load shell
    auto def = ecs::StackAllocatorOp::push<SceneDef>(engine_alloc);
    auto def_loaded = fun_tree::FunTree::load(def, (FunTreeStackAllocator*)engine_alloc, shell_path, ref_map);
    if (def_loaded == false) {
        LOG_ERROR("cannot load shell def --- %s", shell_path);
        return ExecuteCommandResult::FAILURE;
    }


    // pop all scenes
    while (g_project.popScene())
        ;


    // load scene
    auto scene = std::make_shared<Scene>();
    auto scene_loaded = scene->load(def);
    if (scene_loaded == false) {
        LOG_ERROR("cannot load --- %s", path);
        return ExecuteCommandResult::FAILURE;
    }


    // push scene
    g_project.pushScene(scene);
    __updateLastOpenPath(path);

    return ExecuteCommandResult::SUCCESS;
}


static std::string __revisePathForLoadAsset (char const* in_path) {
    std::stringstream ss;
    ss << g_engine_api.get_project_root_path() << "/assets/";
    auto asset_dir = ss.str();

    auto path = StringModifier(in_path).replace("\\", "/").str();
    if (path.starts_with(asset_dir.c_str())) {
        if (File::exists(path.c_str()))
            return StringModifier(path).substr(asset_dir.length()).str();

        LOG_ERROR("file not exists --- %s", path.c_str());
        return "";
    }

    if (path.starts_with("assets/"))
        path = path.substr(7);

    ss.str("");
    ss << asset_dir << path;
    if (File::exists(ss.str().c_str()))
        return path;

    ss.str("");
    ss << asset_dir << "scenes/" << path << ".scn";
    if (File::exists(ss.str().c_str())) {
        ss.str("");
        ss << "scenes/" << path << ".scn";
        return ss.str();
    }

    LOG_ERROR("file not exists --- %s", path.c_str());
    return "";
}


static ExecuteCommandResult __cmd_loadAsset (CommandArg const* in_args, uint32_t in_arg_count) {
    std::vector<CommandArg> args{
            CommandArg{
                hashString64("path"),
                CommandArgType::STRING,
            },
    };
    auto validation_ok = __validationArgs(args, 1, in_args, in_arg_count, "path:<string>");
    if (validation_ok == false)
        return ExecuteCommandResult::INVALID_PARAMS;

    auto path = __revisePathForLoadAsset(args[0].s_val);
    if (path == "")
        return ExecuteCommandResult::INVALID_PARAMS;

    auto ext = StringModifier(path).substr(-4).str();
    switch (hashString64(ext.c_str())) {
        case hashString64(".scn"):
            return __loadAsset_scene(path.c_str());
        case hashString64(".obj"):
            return __loadAsset_withShell("system/shells/obj.shell", path.c_str());
        default:
            break;
    }


    ext = ext.substr(1);
    std::stringstream ss;
    ss << "system/shells/" << ext << ".shell";
    auto shell_path = __revisePathForLoadAsset(ss.str().c_str());
    if (shell_path == "") {
        LOG_ERROR("unopenable ext with editor --- %s", ext.c_str());
        return ExecuteCommandResult::INVALID_PARAMS;
    }


    return __loadAsset_withShell(shell_path.c_str(), path.c_str());
}


static ExecuteCommandResult __cmd_reloadAsset (CommandArg const* in_args, uint32_t in_arg_count) {
    std::vector<CommandArg> args{};
    auto validation_ok = __validationArgs(args, 0, in_args, in_arg_count, "");
    if (validation_ok == false)
        return ExecuteCommandResult::INVALID_PARAMS;

    if (g_last_open_path == "") {
        LOG_ERROR("no asset opened");
        return ExecuteCommandResult::FAILURE;
    }

    auto path_arg =
            CommandArg{
                hashString64("path"),
                CommandArgType::STRING,
                {.s_val=g_last_open_path.c_str()}
            };
    return __cmd_loadAsset(&path_arg, 1);
}


static ExecuteCommandResult __cmd_quit (CommandArg const* in_args, uint32_t in_arg_count) {
    std::vector<CommandArg> args{};
    auto validation_ok = __validationArgs(args, 0, in_args, in_arg_count, "");
    if (validation_ok == false)
        return ExecuteCommandResult::INVALID_PARAMS;


    g_engine_api.App_set_is_running(false);
    return ExecuteCommandResult::SUCCESS;
}


namespace {
    struct ProcessStep {
        char const* name;
        char const* command;
    };
}


static std::filesystem::path __getHostExeDir () {
#if defined(_WINDOWS)
    char buf[MAX_PATH] = {};
    DWORD len = GetModuleFileNameA(nullptr, buf, MAX_PATH);
    return std::filesystem::path(std::string(buf, len)).parent_path();
#elif defined(__APPLE__)
    char buf[4096] = {};
    uint32_t size = sizeof(buf);
    _NSGetExecutablePath(buf, &size);
    return std::filesystem::path(buf).parent_path();
#else
    char buf[4096] = {};
    ssize_t len = readlink("/proc/self/exe", buf, sizeof(buf) - 1);
    return std::filesystem::path(std::string(buf, len > 0 ? len : 0)).parent_path();
#endif
}


static ExecuteCommandResult __cmd_build (CommandArg const* in_args, uint32_t in_arg_count) {
    std::vector<CommandArg> args{};
    auto validation_ok = __validationArgs(args, 0, in_args, in_arg_count, "");
    if (validation_ok == false)
        return ExecuteCommandResult::INVALID_PARAMS;


    g_last_try_building_time = std::time(nullptr);


    // prepare to gen & build
    std::string project_root = g_engine_api.get_project_root_path();
    std::string dll_dir      = g_engine_api.get_dll_dir();
#if defined(_WINDOWS)
    auto gen_exe = (__getHostExeDir() / "fun_tree_gen.exe").string();
#else
    auto gen_exe = (__getHostExeDir() / "fun_tree_gen").string();
#endif

    std::string gen_cmd   = "\"" + gen_exe + "\" code --project \"" + project_root + "\" --dll-dir \"" + dll_dir + "\"";
    std::string build_cmd = "xmake b -P \"" + project_root + "\" content";


    // gen & build
    ProcessStep steps[] = {
        { "generate code"    , gen_cmd  .c_str() },
        { "build content.dll", build_cmd.c_str() },
    };
    for (auto& st : steps) {
        LOG_TRACE("start --- %s", st.name);
        auto res = ProcessOp::runProcessCaptureMerged(st.command, project_root.c_str());
        if (res.exit_code != 0) {
            LOG_ERROR("Command failed (exit %d): %s (%s)", res.exit_code, st.name, st.command);
            std::cout << res.output << std::endl;
            return ExecuteCommandResult::FAILURE;
        }
        LOG("success --- %s", st.name);
    }


    return ExecuteCommandResult::SUCCESS;
}


static ExecuteCommandResult __cmd_updateLastTryBuildingTime (CommandArg const* in_args, uint32_t in_arg_count) {
    std::vector<CommandArg> args{};
    auto validation_ok = __validationArgs(args, 0, in_args, in_arg_count, "");
    if (validation_ok == false)
        return ExecuteCommandResult::INVALID_PARAMS;


    g_last_try_building_time = std::time(nullptr);


    return ExecuteCommandResult::SUCCESS;
}


static ExecuteCommandResult __cmd_test (CommandArg const* in_args, uint32_t in_arg_count) {
    std::vector<CommandArg> args{};
    auto validation_ok = __validationArgs(args, 0, in_args, in_arg_count, "");
    if (validation_ok == false)
        return ExecuteCommandResult::INVALID_PARAMS;


    std::filesystem::last_write_time(
            std::filesystem::path(g_engine_api.get_dll_dir()) / "content.dll",
            std::filesystem::file_time_type::clock::now()
    );


    return ExecuteCommandResult::SUCCESS;
}


static void __registerDefaultCMDs (EditorCMD* editor_cmd) {
    #define REGISTER_ALIAS(NAME, ALIAS) \
        editor_cmd->registerCommand(hashString64(#ALIAS), __cmd_ ## NAME)

    #define REGISTER_CMD(NAME)  REGISTER_ALIAS(NAME, NAME)


    REGISTER_CMD  (loadAsset);
    REGISTER_ALIAS(loadAsset, load);
    REGISTER_ALIAS(loadAsset, l   );
    REGISTER_CMD  (reloadAsset);
    REGISTER_ALIAS(reloadAsset, reload);
    REGISTER_ALIAS(reloadAsset, r     );
    REGISTER_CMD  (quit);
    REGISTER_ALIAS(quit, q   );
    REGISTER_ALIAS(quit, exit);
    REGISTER_CMD  (build);
    REGISTER_ALIAS(build, b);
    REGISTER_CMD  (updateLastTryBuildingTime);
    REGISTER_CMD  (test);

    #undef REGISTER_CMD
}
#endif  // #ifndef NDEBUG


}  // namespace fun_gate