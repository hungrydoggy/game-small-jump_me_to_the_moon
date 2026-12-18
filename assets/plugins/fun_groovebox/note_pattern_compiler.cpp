#include "./note_pattern_compiler.h"

#include <algorithm>
#include <ctype.h>
#include <stdlib.h>
#include <string.h>
#include <vector>

#include <common/core/log.h>
#include <common/core/math.h>
#include <common/ecs/stack_allocator.h>
#include <common/op/ecs_array.h>
#include <common/common_types.h>



using namespace fun_gate;


namespace fun_groovebox {
namespace NotePatternCompiler {


namespace {

struct NoteSpan {
    double  start_cycle;
    double  end_cycle;
    uint8_t midi_note;
    float   velocity;
};


static inline bool __isSpace (char c) {
    return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}


static void __trim (char const*& beg, char const*& end) {
    while (beg < end && __isSpace(*beg)) ++beg;
    while (end > beg && __isSpace(*(end - 1))) --end;
}


// monotonically increasing swing warp on 8th notes (1 cycle = 4 pairs): swing 0.0 = straight, 1.0 = 2:1 triplet.
static double __applySwing (double t, float swing) {
    if (swing <= 0.f)
        return t;

    double const s        = math::clamp((double)swing, 0.0, 1.0);
    double const pair_len = 0.25;  // 1/4 cycle = 2 eighth notes.
    double const pair_idx = math::floord(t / pair_len);
    double const u        = (t - pair_idx * pair_len) / pair_len; // [0, 1)
    double const mid      = 0.5 + s * (1.0 / 6.0);                // 0.5 ~ 0.6667

    double warped_u =
            (u < 0.5)?
                (u * (mid / 0.5)):
                (mid + (u - 0.5) * ((1.0 - mid) / 0.5));

    return (pair_idx + warped_u) * pair_len;
}


static bool __parseDrumName (uint8_t& out_note, char const* beg, char const* end) {
    size_t len = (size_t)(end - beg);
    if (len == 0 || len >= 16)
        return false;

    char lower[16];
    for (size_t i=0; i<len; ++i)
        lower[i] = (char)tolower((unsigned char)beg[i]);
    lower[len] = '\0';

    switch (hashString64(lower)) {
        case hashString64("bd"   ):
        case hashString64("kick" ): out_note = 36; return true;
        case hashString64("rim"  ): out_note = 37; return true;
        case hashString64("sd"   ):
        case hashString64("snare"): out_note = 38; return true;
        case hashString64("cp"   ):
        case hashString64("clap" ): out_note = 39; return true;
        case hashString64("hh"   ):
        case hashString64("ch"   ): out_note = 42; return true;
        case hashString64("lt"   ): out_note = 45; return true;
        case hashString64("oh"   ): out_note = 46; return true;
        case hashString64("mt"   ): out_note = 47; return true;
        case hashString64("cr"   ):
        case hashString64("crash"): out_note = 49; return true;
        case hashString64("ht"   ): out_note = 50; return true;
        case hashString64("rd"   ):
        case hashString64("ride" ): out_note = 51; return true;
        case hashString64("cb"   ): out_note = 56; return true;
        default: return false;
    }
}


static bool __parsePitch (uint8_t& out_note, char const* beg, char const* end, bool is_drum) {
    if (beg >= end)
        return false;

    if (is_drum && __parseDrumName(out_note, beg, end))
        return true;


    // case: pure MIDI number (e.g., "60", "36").
    if (isdigit((unsigned char)*beg)) {
        int val = 0;
        for (char const* p=beg; p<end; ++p) {
            if (!isdigit((unsigned char)*p))
                return false;
            val = val * 10 + (*p - '0');
            if (val > 127)
                return false;
        }
        out_note = (uint8_t)val;
        return true;
    }


    // case: note name + accidental (#/s/b) + octave (e.g., c5, f#4, bb3, c-1).
    char const note_ch = (char)tolower((unsigned char)*beg);
    int semitone = -1;
    switch (note_ch) {
        case 'c': semitone =  0; break;
        case 'd': semitone =  2; break;
        case 'e': semitone =  4; break;
        case 'f': semitone =  5; break;
        case 'g': semitone =  7; break;
        case 'a': semitone =  9; break;
        case 'b': semitone = 11; break;
        default: return false;
    }

    char const* p = beg + 1;
    if (p < end) {
        if (*p == '#' || *p == 's' || *p == 'S') {
            semitone += 1;
            ++p;
        } else if (*p == 'b' || *p == 'B') {
            semitone -= 1;
            ++p;
        }
    }

    if (p >= end)
        return false;

    int sign = 1;
    if (*p == '-') {
        sign = -1;
        ++p;
    }
    if (p >= end || isdigit((unsigned char)*p) == 0)
        return false;

    int octave = 0;
    while (p < end) {
        if (isdigit((unsigned char)*p) == 0)
            return false;
        octave = octave * 10 + (*p - '0');
        ++p;
    }
    octave *= sign;

    int const midi = (octave + 1) * 12 + semitone;
    if (midi < 0 || midi > 127)
        return false;

    out_note = (uint8_t)midi;
    return true;
}


struct SeqItem {
    char const* body_beg;
    char const* body_end;
    uint32_t    repeat;
    bool        is_group; // [...]
};


static bool __compileExpr (
        std::vector<NoteSpan>&  out_spans,
        char const*             beg,
        char const*             end,
        double                  t0,
        double                  t1,
        bool                    is_drum
);


static bool __compileSequence (
        std::vector<NoteSpan>&  out_spans,
        char const*             beg,
        char const*             end,
        double                  t0,
        double                  t1,
        bool                    is_drum
) {

    __trim(beg, end);
    if (beg >= end)
        return true;



    /// parse items
    std::vector<SeqItem> items;
    char const* p = beg;

    while (p < end) {
        while (p < end && __isSpace(*p))
            ++p;

        if (p >= end)
            break;

        SeqItem item{};
        item.repeat = 1;

        if (*p == '[') {
            int depth = 0;
            char const* group_start = p + 1;
            char const* q = p;
            while (q < end) {
                if (*q == '[') {
                    ++depth;
                }else if (*q == ']') {
                    --depth;
                    if (depth == 0)
                        break;
                }
                ++q;
            }
            if (depth != 0) {
                LOG_ERROR("NotePatternCompiler: unmatched '[' in pattern");
                return false;
            }
            item.body_beg = group_start;
            item.body_end = q;
            item.is_group = true;
            p = q + 1;
        } else {
            char const* tok_start = p;
            while (p < end && !__isSpace(*p) && *p != '[' && *p != ']' && *p != '*')
                ++p;
            if (p == tok_start) {
                LOG_ERROR("NotePatternCompiler: unexpected character '%c'", *p);
                return false;
            }
            item.body_beg = tok_start;
            item.body_end = p;
            item.is_group = false;
        }

        // parse optional *N repetition (e.g., hh*4, [c5 e5]*2).
        if (p < end && *p == '*') {
            ++p;
            char const* num_start = p;
            uint32_t rep = 0;
            while (p < end && isdigit((unsigned char)*p)) {
                rep = rep * 10 + (uint32_t)(*p - '0');
                ++p;
            }
            if (p == num_start || rep == 0) {
                LOG_ERROR("NotePatternCompiler: invalid '*N' repeat modifier");
                return false;
            }
            item.repeat = rep;
        }

        items.push_back(item);
    }

    if (items.empty())
        return true;



    /// parse each item
    double const step = (t1 - t0) / (double)items.size();
    for (size_t ii=0; ii<items.size(); ++ii) {
        auto const& itm = items[ii];
        double const item_t0 = t0 + step * (double)ii;
        double const item_t1 = t0 + step * (double)(ii + 1);
        double const rep_step = (item_t1 - item_t0) / (double)itm.repeat;

        for (uint32_t ri=0; ri<itm.repeat; ++ri) {
            double const r0 = item_t0 + rep_step * (double)ri;
            double const r1 = item_t0 + rep_step * (double)(ri + 1);

            if (itm.is_group) {
                if (__compileExpr(out_spans, itm.body_beg, itm.body_end, r0, r1, is_drum) == false)
                    return false;
            } else {
                size_t const len = (size_t)(itm.body_end - itm.body_beg);

                // rest (~).
                if (len == 1 && *itm.body_beg == '~')
                    continue;

                // extend previous note duration (_ or standalone -).
                if (len == 1 && (*itm.body_beg == '_' || *itm.body_beg == '-')) {
                    for (auto& sp : out_spans) {
                        if (math::abs(sp.end_cycle - r0) < 1e-7)
                            sp.end_cycle = r1;
                    }
                    continue;
                }

                uint8_t midi = 0;
                if (__parsePitch(midi, itm.body_beg, itm.body_end, is_drum) == false) {
                    LOG_ERROR("NotePatternCompiler: unknown note token '%.*s'", (int)len, itm.body_beg);
                    return false;
                }

                out_spans.push_back(NoteSpan{ r0, r1, midi, 0.85f });
            }
        }
    }

    return true;
}


// split concurrent voices (chords/layers) by top-level ',' and compile each layer over the same interval [t0, t1).
static bool __compileExpr (
        std::vector<NoteSpan>&  out_spans,
        char const*             beg,
        char const*             end,
        double                  t0,
        double                  t1,
        bool                    is_drum
) {
    int depth = 0;
    char const* seg_start = beg;

    for (char const* p = beg; p < end; ++p) {
        if (*p == '[') {
            ++depth;

        }else if (*p == ']') {
            --depth;

        }else if (*p == ',' && depth == 0) {
            if (__compileSequence(out_spans, seg_start, p, t0, t1, is_drum) == false)
                return false;
            seg_start = p + 1;
        }
    }

    return __compileSequence(out_spans, seg_start, end, t0, t1, is_drum);
}

} // anonymous namespace


bool compile (
        ecs::Array<GrooveTrackEvent>*   out_events,
        double*                         out_total_cycles,
        ecs::StackAllocator*            alloc,
        RelArray<RelString> const&      note_lines,
        bool                            is_drum,
        float                           swing
) {
    out_events->ptr = nullptr;
    out_events->len = 0;

    if (note_lines.len == 0) {
        *out_total_cycles = 1.0;
        return true;
    }


    double const total_cycles = (double)note_lines.len;
    *out_total_cycles = total_cycles;


    std::vector<NoteSpan> spans;
    spans.reserve(note_lines.len * 8);
    for (uint32_t li=0; li<note_lines.len; ++li) {
        char const* line = note_lines[li].ptr.get();
        if (line == nullptr || line[0] == '\0')
            continue;

        size_t line_len = 0;
        while (line_len < note_lines[li].len && line[line_len] != '\0')
            ++line_len;
        if (line_len == 0)
            continue;

        double const c0 = (double)li;
        double const c1 = (double)(li + 1);
        if (__compileExpr(spans, line, line + line_len, c0, c1, is_drum) == false) {
            LOG_ERROR("cannot compile note expression of notes[%d]", li);
            return false;
        }
    }
    if (spans.empty())
        return true;


    std::vector<GrooveTrackEvent> events;
    events.reserve(spans.size() * 2);
    for (auto const& sp : spans) {
        double on_t  = __applySwing(sp.start_cycle, swing);
        double off_t = __applySwing(sp.end_cycle  , swing) - 1e-4;

        if (off_t < on_t + 1e-4)
            off_t = on_t + 1e-4;
        if (off_t >= total_cycles - 1e-6)
            off_t = total_cycles - 1e-6;

        events.push_back(GrooveTrackEvent{ on_t , sp.midi_note, 1, sp.velocity });
        events.push_back(GrooveTrackEvent{ off_t, sp.midi_note, 0, 0.f         });
    }


    // sort chronologically (execute NoteOff(0) before NoteOn(1) on ties).
    std::sort(
            events.begin(),
            events.end(),
            [](GrooveTrackEvent const& a, GrooveTrackEvent const& b) {
                if (a.cycle != b.cycle)
                    return a.cycle < b.cycle;
                if (a.is_note_on != b.is_note_on)
                    return a.is_note_on < b.is_note_on;
                return a.midi_note < b.midi_note;
            }
    );

    ecs::ArrayOp::createArray(out_events, alloc, (uint32_t)events.size());
    memcpy(out_events->ptr, events.data(), events.size() * sizeof(GrooveTrackEvent));

    return true;
}


} // namespace NotePatternCompiler
} // namespace fun_groovebox