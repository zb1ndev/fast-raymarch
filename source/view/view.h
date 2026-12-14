#if !defined( FRM_VIEW_H )
#define FRM_VIEW_H

#include <core/core.h>
#include <base/base.h>
#include <config/config.h>
#include <window/window.h>
#include <graphics/graphics.h>

int32_t                 frm_view_start              ( frm_view_t* view, frm_graphics_t* graphics );
int32_t                 frm_view_update             ( frm_view_t* view, frm_config_t* config, frm_window_t* window, frm_graphics_t* graphics );
int32_t                 frm_view_late_update        ( frm_view_t* view, frm_config_t* config, frm_window_t* window, frm_graphics_t* graphics );
int32_t                 frm_view_end                ( frm_view_t* view, frm_graphics_t* graphics );

#endif // FRM_VIEW_H