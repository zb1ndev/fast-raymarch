#include <core/core.h>
#include <base/base.h>
#include <scene/scene.h>
#include <render/render.h>

void frm_update_camera_position(vec3 position, vec3 direction, vec2 input_vector, float speed) {
    
    vec3 forward, right, move;
    vec3 world_up = { 0.0f, 1.0f, 0.0f };

    // @note normalize forward direction (free-fly)
    glm_vec3_normalize_to(direction, forward);

    // @note compute horizontal right vector: normalize(cross(forward, world_up))
    glm_vec3_crossn(forward, world_up, right);

    // @note combine forward/back (input_vector[1]) and right/left (input_vector[0])
    glm_vec3_scale(forward, input_vector[1], move);
    glm_vec3_muladds(right, input_vector[0], move);

    // @note normalize combined move vector (prevents fast diagonal movement) and apply speed * dt
    if (glm_vec3_norm2(move) > 0.0001f) {
        glm_vec3_normalize(move);
        glm_vec3_muladds(move, speed, position);
    }

}

int32_t frm_handle_input(err_t* err, frm_state_t* state, frm_view_t* view, frm_render_t* render) {

    if (err == NULL || state == NULL || view == NULL || render == NULL) {
        cdbg_err("invalid parameters");
        return EXIT_FAILURE;
    }

    if (cinput_get_key(err, CORE_KEYCODE_ESC) || *err != CORE_SUCCESS)
        return EXIT_FAILURE;

    if (cinput_get_key(err, CORE_KEYCODE_R) || *err != CORE_SUCCESS) {
        if (frm_load_rm_shader(render, FRM_RAYMARCH_SHADER_PATH) != EXIT_SUCCESS)
            return EXIT_FAILURE;
    }

    local_persist bool  can_unlock  = false,
                        locked      = false;

    if (!can_unlock && cinput_get_key(NULL, CORE_KEYCODE_C)) {
        locked = !locked;
        cwindow_set_cursor(NULL, state->window_handle, locked, locked);
        can_unlock = true;
    }

    if (can_unlock && !cinput_get_key(NULL, CORE_KEYCODE_C))
        can_unlock = false;

    /* @note handle movement */ {

        vec2 mouse_axis, input_vector = {

            cinput_get_key(NULL, CORE_KEYCODE_D)  ? 1.0f 
            : cinput_get_key(err, CORE_KEYCODE_A) ? -1.0f
            : 0.0f,

            cinput_get_key(NULL, CORE_KEYCODE_W)  ? 1.0f 
            : cinput_get_key(err, CORE_KEYCODE_S) ? -1.0f
            : 0.0f,

        };

        local_persist float pitch   = 0.0, 
                            yaw     = 0.0;
        cinput_get_mouse_axis(NULL, &mouse_axis);

        #define FRM_MAX_CAMERA_PITCH                (70.0f)

        yaw     += mouse_axis[0] * state->sensitivity;
        pitch   -= mouse_axis[1] * state->sensitivity;

        if (pitch > FRM_MAX_CAMERA_PITCH)  pitch = FRM_MAX_CAMERA_PITCH;
        if (pitch < -FRM_MAX_CAMERA_PITCH) pitch = -FRM_MAX_CAMERA_PITCH;

        float yaw_rad   = yaw   * (M_PI / 180.0f);
        float pitch_rad = pitch * (M_PI / 180.0f);

        view->direction[0] = cosf(yaw_rad) * cosf(pitch_rad);
        view->direction[1] = sinf(pitch_rad);
        view->direction[2] = sinf(yaw_rad) * cosf(pitch_rad);
        
        frm_update_camera_position(view->position, view->direction, input_vector, 0.2f);

    }
    
    return EXIT_SUCCESS;

}

int32_t main(int32_t argc, const char** argv) {

    err_t err           = CORE_SUCCESS;
    
    alignas(16) 
    frm_view_t view     = empty_frm_view_t;
    frm_state_t state   = empty_frm_state_t;
    frm_scene_t scene   = empty_frm_scene_t;
    frm_render_t render = empty_frm_render_t;

    if (frm_start_from_args(&err, argc, argv, &state) != EXIT_SUCCESS)
        goto l_exit;

    if (frm_scene_load_from_file(state.target_scene, &scene) != EXIT_SUCCESS)
        goto l_exit;

    if (frm_render_init(&render, state.render_width, state.render_height) != EXIT_SUCCESS)
        goto l_exit;

    view.position[0] = 0.0f;
    view.position[1] = 10.0f;
    view.position[2] = 0.0f;

    while (!cwindow_get_closed(&err, state.window_handle)) {

        if (frm_handle_input(&err, &state, &view, &render) != EXIT_SUCCESS)
            cwindow_close(&err, state.window_handle);
        
        if (frm_render_frame(&err, &state, &view, &render, &scene) != EXIT_SUCCESS)
            cwindow_close(&err, state.window_handle);

    }

l_exit:

    frm_render_deinit(&render);

    ccatch(&err, frm_stop(&err, &state),
        return EXIT_FAILURE; 
    );  return EXIT_SUCCESS;

}

/* AoC Day 2:

    uint32_t program_count = 0;
    char* data = frm_open_and_read_file("./program.txt", &program_count);

    uint32_t program_idx_map[255] = {0};
    program_idx_map['r'] = 0;
    program_idx_map['o'] = 1;
    program_idx_map['y'] = 2;
    program_idx_map['g'] = 3;
    program_idx_map['b'] = 4;
    program_idx_map['v'] = 5;

    const uint32_t distance_table[6][6] = {
        {6,1,2,3,4,5},
        {5,6,1,2,3,4},
        {4,5,6,1,2,3},
        {3,4,5,6,1,2},
        {2,3,4,5,6,1},
        {1,2,3,4,5,6},
    };

    uint32_t start = 'r';
    uint32_t total_distance = 0;
    for (uint32_t i = 0; i < program_count; i++) {
        uint32_t end = data[i];
        total_distance += distance_table[program_idx_map[start]][program_idx_map[end]];
        start = end;
    }
        
    printf("distance: %u\n", total_distance);

    frm_close_file(data, program_count);

*/