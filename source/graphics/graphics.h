#if !defined( FRM_GRAPHICS_H )
#define FRM_GRAPHICS_H

#include <window/window.h>

typedef struct frm_view_t frm_view_t;
struct frm_view_t {

    vec3                position;                   __pad_4_bytes(0);
    vec3                forward;                    __pad_4_bytes(1);

    #define empty_frm_view_t                        ( frm_view_t ) { 0 }

};

typedef struct frm_graphics_t frm_graphics_t;
struct frm_graphics_t {

    GLuint              raymarch_program,
                        render_texture_object,
                        blit_frame_buffer_object,
                        object_uniform_buffer_object,
                        view_uniform_buffer_object;
    
    GLuint              field_of_view_location,
                        step_count_location,
                        time_location;

    #define empty_frm_graphics_t                    ( frm_graphics_t ) { 0 }

};

int32_t                 frm_graphics_initialize     ( frm_graphics_t* out, frm_config_t* config, frm_window_t* window,  uint32_t file_count, const char** shader_files );
int32_t                 frm_shader_program_from     ( GLuint* out, uint32_t file_count, const char** files );
int32_t                 frm_graphics_update         ( frm_graphics_t* graphics, frm_window_t* window, frm_config_t* config );

#endif // FRM_GRAPHICS_H