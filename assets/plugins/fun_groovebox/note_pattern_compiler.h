#pragma once

#include <stdint.h>

#include <common/ecs/array.h>
#include <def/core/rel_array.h>
#include <def/core/rel_string.h>



namespace fun_gate {
namespace ecs {
    struct StackAllocator;
}
}


namespace fun_groovebox {


struct GrooveTrackEvent {
    double  cycle;       // [0.0, total_cycles)
    uint8_t midi_note;   // 0 ~ 127
    uint8_t is_note_on;  // 1: note_on, 0: note_off
    float   velocity;    // 0.0 ~ 1.0
};


namespace NotePatternCompiler {

bool compile (
        fun_gate::ecs::Array<GrooveTrackEvent>*             out_events,
        double*                                             out_total_cycles,
        fun_gate::ecs::StackAllocator*                      alloc,
        fun_gate::RelArray<fun_gate::RelString> const&      note_lines,
        bool                                                is_drum,
        float                                               swing
);

} // namespace NotePatternCompiler


} // namespace fun_groovebox