#version 460 core

layout(local_size_x = 8, local_size_y = 8, local_size_z = 1) in;
layout(rgba16f, binding = 0) uniform writeonly image2D image_output;

uniform uint            step_count;
uniform float           fov_rad;

layout(std140, binding = 0) uniform view_state {
    
    vec3                position;
    uint                num_objects;
    vec3                forward;

} view;

struct ray_t {

    vec3                position;
    vec3                direction;

} ray;

vec3 get_pixel_direction_from_view(vec2 pixel_coord, ivec2 resolution) {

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

vec3 get_pixel_color(vec2 pixel_coord, ivec2 resolution) {

    ray.direction = get_pixel_direction_from_view(pixel_coord, resolution);

    return vec3(0.2, 0.2, 0.2);

}

void main(void) {

    ivec2 texel_coord   = ivec2(gl_GlobalInvocationID.xy);
    ivec2 size          = imageSize(image_output);
    vec3 pixel_color    = view.position;

    if (any(greaterThanEqual(texel_coord, size)))
        return;
    imageStore(image_output, texel_coord, vec4(get_pixel_color(texel_coord, size), 1.0));

}