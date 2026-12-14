#version 460 core

const float INFINITY            = uintBitsToFloat(0x7F800000u);
const float NEG_INFINITY        = uintBitsToFloat(0xFF800000u);
const float PI                  = 3.14159265;

struct ray_t {

    vec3                position;
    vec3                direction;
    bool                reflected;

} ray;

vec3 light_direction;

vec3 aces_tonemap ( vec3 x ) {
    return clamp((x * (2.51 * x + 0.03)) 
        / (x * (2.43 * x + 0.59) + 0.14), 0.0, 1.0);
}

layout(local_size_x = 8, local_size_y = 8, local_size_z = 1) in;
layout(rgba16f, binding = 0) uniform writeonly image2D image_output;

uniform double          time_elapsed;
uniform uint            step_count;
uniform float           fov_rad;

layout(std140, binding = 0) uniform view_state {
    
    vec3                position;
    uint                object_count;
    vec3                forward;

} view;

vec3 get_pixel_direction_from_view ( vec2 pixel_coord, ivec2 resolution ) {

    // @note convert pixel coordinates to NDC (-1.0 - 1.0)
    // adding 0.5 centers the ray in the middle of the pixel
    vec2 ndc = ((pixel_coord + 0.5) / vec2(resolution)) * 2.0 - 1.0;

    // @note apply aspect ratio and vertical FOV scaling
    float aspect = float(resolution.x) / float(resolution.y);
    float tan_half_fov = tan(fov_rad * 0.5);
    vec2 screen_pos = vec2(ndc.x * aspect * tan_half_fov, ndc.y * tan_half_fov);

    // @note get normalized relative directions from the camera direction
    vec3 forward = normalize(view.forward);
    vec3 world_up = abs(forward.y) > 0.999 
        ? vec3(0.0, 0.0, -1.0) 
        : vec3(0.0, 1.0, 0.0);
    vec3 right = normalize(cross(forward, world_up));
    vec3 up = cross(right, forward);

    // @note construct and normalize the final ray direction
    return normalize(forward + screen_pos.x * right + screen_pos.y * up);

}

struct frm_object_t {

    vec3            position;
    float           scale;

};

const float COLLISION_DISTANCE  = 0.01;
const float ROUGHNESS           = 0.1;

vec3 sample_object ( void ) { 

    return vec3(1.0); 

}

layout(std430, binding = 0) readonly buffer scene {

    frm_object_t    objects[];

};
