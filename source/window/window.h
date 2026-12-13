#if !defined( FRM_WINDOW_H )
#define FRM_WINDOW_H

#include <config/config.h>

typedef struct frm_window_t frm_window_t;
struct frm_window_t {

    cwindow_t           handle;
    uint32_t            window_width,
                        window_height;
    double              delta_time,
                        time_elapsed;

    #define empty_frm_window_t                      ( frm_window_t ) { 0 }

};

int32_t                 frm_window_from_config      ( frm_window_t* out, frm_config_t* config );
int32_t                 frm_window_update           ( frm_window_t* window );
int32_t                 frm_window_destroy          ( frm_window_t* window );

#endif // FRM_WINDOW_H