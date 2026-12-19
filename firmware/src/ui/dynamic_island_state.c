#include "ui/dynamic_island.h"

#include "core/deadline.h"

void dynamic_island_reset(DynamicIsland *island)
{
    island->visible = false;
    island->expanded = false;
    island->morphing = false;
    island->feedback = DYNAMIC_ISLAND_FEEDBACK_NONE;
}

void dynamic_island_sync(DynamicIsland *island, bool has_track, bool playing, uint32_t now_ms)
{
    (void)playing;
    if (!has_track) {
        dynamic_island_reset(island);
        return;
    }
    if (!island->visible) {
        island->visible = true;
        island->enter_start_ms = now_ms;
    }
}

static void morph(DynamicIsland *island, bool expanded, uint32_t now_ms)
{
    island->visible = true;
    island->expanded = expanded;
    island->morphing = true;
    island->morph_start_ms = now_ms;
    island->feedback = DYNAMIC_ISLAND_FEEDBACK_NONE;
}

void dynamic_island_open(DynamicIsland *island, uint32_t now_ms)
{
    morph(island, true, now_ms);
}

void dynamic_island_close(DynamicIsland *island, uint32_t now_ms)
{
    if (island->expanded) {
        morph(island, false, now_ms);
    }
}

void dynamic_island_feedback(DynamicIsland *island, DynamicIslandFeedback feedback,
                             uint32_t now_ms)
{
    island->feedback = (uint8_t)feedback;
    island->feedback_ms = now_ms;
}

static bool window_active(bool on, uint32_t now_ms, uint32_t start_ms, uint32_t duration_ms)
{
    return on && !deadline_elapsed(now_ms, start_ms, duration_ms);
}

bool dynamic_island_animating(const DynamicIsland *island, uint32_t now_ms)
{
    return window_active(island->morphing, now_ms, island->morph_start_ms,
                         DYNAMIC_ISLAND_MORPH_MS) ||
           window_active(island->visible && !island->expanded && !island->morphing, now_ms,
                         island->enter_start_ms, DYNAMIC_ISLAND_ENTER_MS) ||
           window_active(island->feedback != DYNAMIC_ISLAND_FEEDBACK_NONE, now_ms,
                         island->feedback_ms, DYNAMIC_ISLAND_FEEDBACK_MS);
}

void dynamic_island_settle(DynamicIsland *island, bool playing, uint32_t now_ms)
{
    (void)playing;
    if (!window_active(island->morphing, now_ms, island->morph_start_ms, DYNAMIC_ISLAND_MORPH_MS)) {
        island->morphing = false;
    }
    if (!window_active(island->feedback != DYNAMIC_ISLAND_FEEDBACK_NONE, now_ms,
                       island->feedback_ms, DYNAMIC_ISLAND_FEEDBACK_MS)) {
        island->feedback = DYNAMIC_ISLAND_FEEDBACK_NONE;
    }
}
