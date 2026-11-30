#pragma

#include <common/core/math.h>
#include <common/ecs/array.h>
#include <common/ecs/string.h>
#include <common/common_types.h>



namespace fun_gate {


struct ActionLoadContext;
struct TemporalDefHeader;


namespace action {
struct TemporalHeader {
    ActionTypeHash type_hash;

    ecs::Array<StringHash64> target_path_hash_arr;
    ProgressInterpolationFunc interpolation;
    float duration;
};
} // namespace action


namespace action_data {
struct TemporalHeader {
    Object* target;
    float elapsed_time;
};
} // namespace action_data


namespace temporal_action {
void loadTemporalHeader (ActionLoadContext* ctx, action::TemporalHeader* tmph, TemporalDefHeader* def);

void toStart (Object* owner, Action* action, ActionData* data);

inline void toEnd (Object* owner, Action* action, ActionData* data) {
    auto act = (action     ::TemporalHeader*)action;
    auto ad  = (action_data::TemporalHeader*)data;
    ad->elapsed_time = act->duration;
}

inline float beginUpdate (Action* action, ActionData* data, float delta_time) {
    auto act = (action     ::TemporalHeader*)action;
    auto ad  = (action_data::TemporalHeader*)data;

    ad->elapsed_time += delta_time;

    return act->interpolation(math::clamp(ad->elapsed_time / act->duration, 0.f, 1.f));
}

inline float endUpdate (Action* action, ActionData* data) {
    auto act = (action     ::TemporalHeader*)action;
    auto ad  = (action_data::TemporalHeader*)data;

    // check end
    if (ad->elapsed_time > act->duration) {
        auto overflow = ad->elapsed_time - act->duration;
        ad->elapsed_time = act->duration;
        return overflow;
    }else if (ad->elapsed_time < 0.f) {
        auto underflow = ad->elapsed_time;
        ad->elapsed_time = 0.f;
        return underflow;
    }

    return 0.f;
}


} // namespace temporal_action


} // namespace fun_gate
