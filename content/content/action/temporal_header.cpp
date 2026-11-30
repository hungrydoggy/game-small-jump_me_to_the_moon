#include "./temporal_header.h"

#include <common/op/ecs_string.h>
#include <common/op/progress_interpolation.h>
#include <common/common_types.h>
#include <common/engine_api.h>
#include <def/action/temporal_def_header.h>

#include "../core/action_load_context.h"
#include "../object.h"
#include "./action_state_op.h"



namespace fun_gate {


extern EngineAPI g_engine_api;


namespace temporal_action {


void loadTemporalHeader (ActionLoadContext* ctx, action::TemporalHeader* tmph, TemporalDefHeader* def) {

    // make target_path_hash_arr
    ActionStateComponentOp::loadTargetPathHashArr(tmph->target_path_hash_arr, ctx, def->target_path.ptr.get(), def->target_path.len);


    // others
    tmph->interpolation = (def->interpolation != nullptr)? def->interpolation : ProgressInterpolationOp::linear;
    tmph->duration = def->duration;
}


void toStart (Object* owner, Action* action, ActionData* data) {
    auto act = (action     ::TemporalHeader*)action;
    auto ad  = (action_data::TemporalHeader*)data;

    ad->target = owner->findByPathHashArray(act->target_path_hash_arr.ptr, act->target_path_hash_arr.len);

    ad->elapsed_time = 0.f;
}


} // namespace temporal_action


} // namespace fun_gate