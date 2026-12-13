#if !defined(FRM_RENDER_H)
#define FRM_RENDER_H

#include <core/core.h>
#include <base/base.h>
#include <scene/scene.h>

typedef struct frm_render_t frm_render_t;
struct frm_render_t {

    // @note opengl object handles
    uint32_t            raymarch_program,
                        render_texture_object,
                        blit_frame_buffer_object,
                        object_uniform_buffer_object,
                        view_uniform_buffer_object;
    
    // @note uniform locations
    uint32_t            field_of_view_location,
                        step_count_location,
                        time_location;

    #define FRM_RAYMARCH_SHADER_PATH                "./source/shader/raymarch.glsl"

};
#define empty_frm_render_t                          (frm_render_t) {0}

typedef struct frm_view_t frm_view_t;
struct frm_view_t {

    vec3                position;
    uint32_t            num_objects;
    vec3                direction;

};
#define empty_frm_view_t                            (frm_view_t) {0}

int32_t                 frm_render_init             (frm_render_t* render, uint16_t render_width, uint16_t render_height);
int32_t                 frm_render_frame            (err_t* err, frm_state_t* state, frm_view_t* view, frm_render_t* render, frm_scene_t* scene);
void                    frm_render_deinit           (frm_render_t* render);

int32_t                 frm_load_rm_shader          (frm_render_t* render, const char* file_name);
int32_t                 frm_update_uniforms         (frm_state_t* state, frm_view_t* view, frm_render_t* render, frm_scene_t* scene);

#endif // FRM_RENDER_H