#version 460 core

const float INFINITY            = uintBitsToFloat(0x7F800000u);
const float NEG_INFINITY        = uintBitsToFloat(0xFF800000u);

const float COLLISION_DISTANCE  = 0.01;
const float ROUGHNESS           = 0.1;

const vec3  LIGHT_DIRECTION     = normalize(vec3(0., -1.0, 0.));
const vec3  LIGHT_COLOR         = vec3(1.,  1.,  1.);

struct sdf_point_t {

    vec3            position;
    float           radius;
    int             operation;  // @note 0: normal, 1: negative

};

// @note the following objects are just test objects
sdf_point_t points[2] = sdf_point_t[2] (
    sdf_point_t(vec3(5.0,  2.0, 0.0), 1.0, 0),
    sdf_point_t(vec3(-5.0, 2.0, 0.0), 1.0, 1)
);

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
    bool                reflected;

} ray;

vec3 sample_object ( void ) { 

    return vec3(1.0); 

}

vec3 sample_enviornment ( void ) {

    const vec3 horizon_color = vec3(0.8, 0.85, 1.0);
    const vec3 zenith_color  = vec3(0.15, 0.35, 0.7);

    float horizon = 1.0 - abs(ray.direction.y);
    float sky_intensity = pow(max(ray.direction.y, 0.0), 0.5);
    vec3 atmosphere = mix(horizon_color, zenith_color, sky_intensity);

    float sun_dot = max(dot(ray.direction, -LIGHT_DIRECTION), 0.0);
    float sun = pow(sun_dot, 512.0);
    float sun_glow = pow(sun_dot, 16.0);

    return atmosphere + LIGHT_COLOR * (sun * 20.0 + sun_glow * 0.5);
}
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

vec3 march_ray ( out bool escaped ) {

    escaped = false;
    uint  closest_point_id = 0;
    float closest_distance = INFINITY;

    // @note find the closest point
    for ( uint i = 0; i < 2; i++ ) {
        float point_distance = distance(ray.position, points[i].position) - points[i].radius;
        if ( point_distance < closest_distance ) {
            closest_distance = point_distance;
            closest_point_id = i;
        }
    }

    const float max_distance = 1000.0;
    if ( closest_distance > max_distance ) {
        escaped = true;
        return ray.reflected
            ? sample_enviornment() * (1 - ROUGHNESS)
            : sample_enviornment();
    }

    // @note handle collision
    if ( closest_distance < COLLISION_DISTANCE ) {

        ray.direction = reflect(ray.direction, normalize(ray.position - points[closest_point_id].position));
        ray.position += ray.direction * (COLLISION_DISTANCE * 2.0);
        
        vec3 result = ray.reflected
            ? sample_object() * (1 - ROUGHNESS)
            : sample_object() * ROUGHNESS;

        ray.reflected = true;
        return result; 
    
    }

    // @note handle miss
    ray.position += ray.direction * closest_distance;
    return vec3(0.0);

}

vec3 get_pixel_color ( vec2 pixel_coord, ivec2 resolution ) {

    bool escaped    = false;
    vec3 result     = vec3(0.0);

    ray.reflected   = false;
    ray.position    = view.position;
    ray.direction   = get_pixel_direction_from_view(pixel_coord, resolution);

    for ( uint i = 0; i < step_count; i++ ) {
        result = mix(result, march_ray(escaped), 1.0);
        if (escaped) break;
    }
        
    return result;

}

void main ( void ) {

    ivec2 texel_coord   = ivec2(gl_GlobalInvocationID.xy);
    ivec2 size          = imageSize(image_output);

    if (any(greaterThanEqual(texel_coord, size)))
        return;
    imageStore(image_output, texel_coord, vec4(get_pixel_color(texel_coord, size), 1.0));

}