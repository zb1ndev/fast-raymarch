#include <view/view.h>

internal frm_config_t configuration = empty_frm_config_t;
internal frm_window_t window        = empty_frm_window_t;
internal frm_graphics_t graphics    = empty_frm_graphics_t;
internal frm_view_t view            = empty_frm_view_t;

internal const char* shader_files[] = {
    "header.glsl",
    "atmosphere.glsl",
    "main.glsl"
};
internal const uint32_t file_count = (sizeof(shader_files) / sizeof(char*));

int32_t main ( int32_t argc, const char** argv ) {

    if (frm_config_from_args(&configuration, argc, argv) < 0)
        return EXIT_FAILURE;

    if (frm_window_from_config(&window, &configuration) < 0)
        return EXIT_FAILURE;

    if (frm_graphics_initialize(&graphics, &configuration, &window, file_count, shader_files) < 0) {
        frm_window_destroy(&window);
        return EXIT_FAILURE;
    }

    if (frm_view_start(&view, &window, &graphics) < 0) {
        frm_window_destroy(&window);
        return EXIT_FAILURE;
    }

    while ( !cwindow_get_closed(NULL, window.handle) ) {


        if (frm_window_update(&window) < 0)
            return EXIT_FAILURE;

        if (frm_view_update(&view, &configuration, &window, &graphics) < 0)
            return EXIT_FAILURE;

        if (frm_graphics_update(&graphics, &window, &configuration) < 0)
            return EXIT_FAILURE;

        if (frm_view_late_update(&view, &configuration, &window, &graphics) < 0)
            return EXIT_FAILURE;

    }

    (void) frm_view_end(&view, &graphics);
    return frm_window_destroy(&window) < 0 
        ? EXIT_FAILURE
        : EXIT_SUCCESS;

}