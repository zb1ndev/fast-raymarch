#include <view/view.h>

#define FRM_FREE_CAM_MOVEMENT_SPEED                 ( 20.0f )
#define FRM_MAX_CAMERA_PITCH                        ( 70.0f )

internal void frm_update_camera_position(vec3 position, vec3 direction, vec2 input_vector, float speed, double dt ) {
    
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
        glm_vec3_muladds(move, speed * dt, position);
    }

}

internal void frm_handle_free_camera ( frm_view_t* view, frm_config_t* config, frm_window_t* window ) {

    vec2 mouse_axis, input_vector = {

        cinput_get_key(NULL, CORE_KEYCODE_D)  ? 1.0f 
        : cinput_get_key(NULL, CORE_KEYCODE_A) ? -1.0f
        : 0.0f,

        cinput_get_key(NULL, CORE_KEYCODE_W)  ? 1.0f 
        : cinput_get_key(NULL, CORE_KEYCODE_S) ? -1.0f
        : 0.0f,

    };

    local_persist float pitch   = 0.0, 
                        yaw     = 0.0;
    cinput_get_mouse_axis(NULL, &mouse_axis);

    yaw     += mouse_axis[0] * config->sensitivity * window->delta_time;
    pitch   -= mouse_axis[1] * config->sensitivity * window->delta_time;

    if (pitch > FRM_MAX_CAMERA_PITCH)  pitch = FRM_MAX_CAMERA_PITCH;
    if (pitch < -FRM_MAX_CAMERA_PITCH) pitch = -FRM_MAX_CAMERA_PITCH;

    float yaw_rad   = yaw   * (M_PI / 180.0f);
    float pitch_rad = pitch * (M_PI / 180.0f);

    view->forward[0] = cosf(yaw_rad) * cosf(pitch_rad);
    view->forward[1] = sinf(pitch_rad);
    view->forward[2] = sinf(yaw_rad) * cosf(pitch_rad);
    
    frm_update_camera_position(view->position, view->forward, input_vector, FRM_FREE_CAM_MOVEMENT_SPEED, window->delta_time);

}