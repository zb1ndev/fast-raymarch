#if !defined( FRM_CONFIG_H )
#define FRM_CONFIG_H

#include <core/core.h>
#include <base/base.h>

#define FRM_SHADERS_PATH                            "./source/graphics/shaders/"

typedef struct frm_config_t frm_config_t;
struct frm_config_t {

    uint32_t        window_width,                   // @note use -wr/--window-resolution <width> <height> to change.
                    window_height;
    float           sensitivity,                    // @note use -se/--sensitivity <value> to change.
                    field_of_view;                  // @note use -f/--fov <value> to change.
    const char*     target_scene;                   // @note use -sc/--scene <path> to load scene file ".sdfs"
    uint16_t        render_width,                   // @note use -rr/--render-resolution <width> <height> to change.
                    render_height,
                    max_step_count;                 // @note use -msc/--max-step-count <count> to change.
    bool            show_fps;                       // @note use -fps the show fps

};
#define empty_frm_config_t                          ( frm_config_t ) { 0 }

int32_t             frm_config_from_args            ( frm_config_t* out, int32_t argc, const char** argv );

#endif // FRM_CONFIG_H