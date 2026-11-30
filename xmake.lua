set_project("my_game")
set_version("0.0.1")


add_rules("mode.debug", "mode.release")
add_rules("plugin.compile_commands.autoupdate", {outputdir = "."})


local ENGINE_ROOT =
        os.isdir("vendor/fun-gate")
        and path.absolute("vendor/fun-gate")
        or os.getenv("FUN_GATE_ROOT")

if not ENGINE_ROOT or not os.isdir(ENGINE_ROOT) then
    target("fun_gate_sdk_missing")
        on_load(function ()
            raise("set env FUN_GATE_ROOT or install SDK to vendor/fun-gate")
        end)
    return
end

includes(path.join(ENGINE_ROOT, "sdk/common.lua"))
includes(path.join(ENGINE_ROOT, "sdk/rules.lua"))

add_rules("fun_gate.common")
add_packages("glm")

includes(path.join(ENGINE_ROOT, "sdk/game_targets.lua"))