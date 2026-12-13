#include <window/window.h>

int32_t frm_window_from_config ( frm_window_t* out, frm_config_t* config ) {

    err_t err = CORE_SUCCESS;
    if (out == NULL || config == NULL) {
        cdbg_err("invalid paramters");
        return -1;
    }

    *out = ( frm_window_t ) {
        .window_width   = config->window_width,
        .window_height  = config->window_height,
        .handle         = CORE_CWINDOW_INVALID,
        .delta_time     = 0.0,
        .time_elapsed   = 0.0
    };

    ivec2 window_dimensions = { config->window_width, config->window_height };
    ccatch(&err, out->handle = cwindow_create(&err, "fast-raymarch", window_dimensions), return -1; );
    ccatch(&err, (void)cgraf_opengl_hook(&err, out->handle), return -1; );

    return 0;

}

int32_t frm_window_update ( frm_window_t* window ) {

    err_t err = CORE_SUCCESS;

    if (window == NULL) {
        cdbg_err("invalid parameters");
        return -1;
    }

    local_persist struct timespec start_time = {0};
    local_persist struct timespec last_time  = {0};

    struct timespec now;
    timespec_get(&now, TIME_UTC);

    if (start_time.tv_sec == 0 && start_time.tv_nsec == 0)
        start_time = now;

    window->time_elapsed =
        (double)(now.tv_sec - start_time.tv_sec) +
        (double)(now.tv_nsec - start_time.tv_nsec) / 1e9;

    if (last_time.tv_sec == 0 && last_time.tv_nsec == 0)
        last_time = now;

    window->delta_time =
        (double)(now.tv_sec - last_time.tv_sec) +
        (double)(now.tv_nsec - last_time.tv_nsec) / 1e9;

    last_time = now;

    ccatch(&err, cwindow_update(&err), cwindow_close(&err, window->handle); );

    if (cinput_get_key(NULL, CORE_KEYCODE_ESC))
        cwindow_close(&err, window->handle);

    local_persist bool  can_unlock  = false,
                        locked      = false;

    if (!can_unlock && cinput_get_key(NULL, CORE_KEYCODE_C)) {
        locked = !locked;
        cwindow_set_cursor(NULL, window->handle, locked, locked);
        can_unlock = true;
    }

    if (can_unlock && !cinput_get_key(NULL, CORE_KEYCODE_C))
        can_unlock = false;
    
    return 0;

}

int32_t frm_window_destroy ( frm_window_t* window ) {

    if (window == NULL) {
        cdbg_err("invalid parameters");
        return -1;
    }

    cwindow_destroy(NULL, window->handle);
    return 0;

}