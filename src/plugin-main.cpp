/*===========================================================================
  plugin-main.cpp — OBS module entry point for obs-framebridge
  ---------------------------------------------------------------------------
  Optionally exposes a Qt6 inspector under OBS → Docks → FrameBridge where the
  user can choose:
    • which source/scene to capture
    • capture resolution
    • enable/disable toggle
===========================================================================*/

#include <obs-module.h>
#include <obs-frontend-api.h>

#include <atomic>

#include "frame-capture.hpp"
#include "reference-image.hpp"
#include "lua-api.hpp"
#ifdef FRAMEBRIDGE_INSPECTOR
#include "inspection-dock.hpp"
#endif

OBS_DECLARE_MODULE()
OBS_MODULE_USE_DEFAULT_LOCALE("obs-framebridge", "en-US")

#ifndef PLUGIN_VERSION
#define PLUGIN_VERSION "0.0.0"
#endif

// ────────────────────────────────────────────────────────────────────────────
// Module globals
// ────────────────────────────────────────────────────────────────────────────

static FrameCapture   *g_fc = nullptr;
static ReferenceStore *g_rs = nullptr;
static std::atomic_bool g_obs_finished_loading{false};

// Number of ticks to skip after FINISHED_LOADING before starting capture.
// Gives the OBS render pipeline a few frames to finish initialising sources
// before we call obs_source_video_render().  Prevents a segfault on OBS 30
// where the first render call on a freshly-loaded source can crash.
static std::atomic<int>  g_stable_ticks{0};
static constexpr int     STABLE_TICKS_REQUIRED = 5;

// Settings key constants
#define S_SOURCE_NAME  "source_name"
#define S_CAP_WIDTH    "cap_width"
#define S_CAP_HEIGHT   "cap_height"
#define S_ENABLED      "enabled"

// Forward declaration (defined at bottom of file)
static void on_frontend_event(enum obs_frontend_event event, void *data);

// ────────────────────────────────────────────────────────────────────────────
// Tick callback — runs every frame on the video thread
// ────────────────────────────────────────────────────────────────────────────

static void on_tick(void * /*data*/, float /*seconds*/)
{
    if (!g_fc || !g_obs_finished_loading.load(std::memory_order_acquire))
        return;

    // Defer the first real tick until STABLE_TICKS_REQUIRED frames have
    // elapsed after FINISHED_LOADING.  This ensures obs_source_video_render()
    // is never called while sources are still mid-initialisation.
    int ticks = g_stable_ticks.fetch_add(1, std::memory_order_relaxed);
    if (ticks < STABLE_TICKS_REQUIRED) {
        if (ticks == 0)
            blog(LOG_INFO,
                 "[obs-framebridge] Deferring capture for %d warm-up ticks",
                 STABLE_TICKS_REQUIRED);
        return;
    }
    if (ticks == STABLE_TICKS_REQUIRED)
        blog(LOG_INFO, "[obs-framebridge] Warm-up complete — capture active");

    g_fc->tick();
}

// ────────────────────────────────────────────────────────────────────────────
// obs_module_load  (module initialisation)
// ────────────────────────────────────────────────────────────────────────────

bool obs_module_load(void)
{
    blog(LOG_INFO, "[obs-framebridge] Loading v" PLUGIN_VERSION);

    g_obs_finished_loading.store(false, std::memory_order_release);

    g_fc = new FrameCapture();
    g_rs = new ReferenceStore();

    lua_api_register(g_fc, g_rs);
#ifdef FRAMEBRIDGE_INSPECTOR
    inspection_dock_register(g_fc);
#endif

    obs_add_tick_callback(on_tick, nullptr);
    obs_frontend_add_event_callback(on_frontend_event, nullptr);

    blog(LOG_INFO, "[obs-framebridge] Loaded");
    return true;
}

// ────────────────────────────────────────────────────────────────────────────
// obs_module_post_load  (called after all modules are loaded)
// ────────────────────────────────────────────────────────────────────────────

void obs_module_post_load(void)
{
    // Nothing extra needed; source names are resolved lazily each tick.
}

// ────────────────────────────────────────────────────────────────────────────
// obs_module_unload  (module teardown)
// ────────────────────────────────────────────────────────────────────────────

void obs_module_unload(void)
{
    g_obs_finished_loading.store(false, std::memory_order_release);

    obs_remove_tick_callback(on_tick, nullptr);
    // Always remove the frontend callback, including after OBS_FRONTEND_EVENT_EXIT:
    // a callback left registered across module unload would call into freed state.
    obs_frontend_remove_event_callback(on_frontend_event, nullptr);
#ifdef FRAMEBRIDGE_INSPECTOR
    inspection_dock_unregister();
#endif

    lua_api_unregister();

    if (g_fc) {
        g_fc->destroy_graphics();
        delete g_fc;
        g_fc = nullptr;
    }

    if (g_rs) {
        delete g_rs;
        g_rs = nullptr;
    }

    blog(LOG_INFO, "[obs-framebridge] Unloaded");
}

// ────────────────────────────────────────────────────────────────────────────
// Frontend event hook — load defaults and react to scene-collection changes
// ────────────────────────────────────────────────────────────────────────────

static void on_frontend_event(enum obs_frontend_event event, void * /*data*/)
{
#ifdef FRAMEBRIDGE_INSPECTOR
    inspection_dock_event(event);
#endif
    switch (event) {
    case OBS_FRONTEND_EVENT_SCENE_COLLECTION_CHANGED:
        g_stable_ticks.store(0, std::memory_order_relaxed);
        g_obs_finished_loading.store(true, std::memory_order_release);
        blog(LOG_INFO,
             "[obs-framebridge] Scene collection changed — "
             "plugin ready.");
        break;

    case OBS_FRONTEND_EVENT_FINISHED_LOADING:
        g_stable_ticks.store(0, std::memory_order_relaxed);
        g_obs_finished_loading.store(true, std::memory_order_release);
        blog(LOG_INFO,
             "[obs-framebridge] OBS finished loading — "
             "plugin ready.");
        break;

    case OBS_FRONTEND_EVENT_SCENE_COLLECTION_CHANGING:
        g_obs_finished_loading.store(false,std::memory_order_release);
        break;
    case OBS_FRONTEND_EVENT_SCENE_COLLECTION_CLEANUP:
        // The user switched scene collection: reset capture so we don't keep
        // a stale source pointer.
        if (g_fc) g_fc->set_source_name("");
        blog(LOG_INFO,
             "[obs-framebridge] Scene collection changed — source reset.");
        break;

    case OBS_FRONTEND_EVENT_EXIT:
        g_obs_finished_loading.store(false,std::memory_order_release);
        break;
    default:
        break;
    }
}
