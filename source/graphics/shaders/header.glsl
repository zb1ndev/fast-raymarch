#version 460 core

layout(local_size_x = 8, local_size_y = 8, local_size_z = 1) in;
layout(rgba16f, binding = 0) uniform writeonly image2D image_output;

const float INFINITY            = uintBitsToFloat(0x7F800000u);
const float NEG_INFINITY        = uintBitsToFloat(0xFF800000u);
const float PI                  = 3.14159265;
const float COLLISION_DISTANCE  = 0.01;
const float MAX_STEP_DISTANCE   = 1000.0;

vec3 aces_tonemap ( vec3 x ) {

    return clamp((x * (2.51 * x + 0.03)) 
        / (x * (2.43 * x + 0.59) + 0.14), 0.0, 1.0);

}

struct ray_t {

    vec3                position;
    vec3                direction;

} ray;

vec3                    light_direction;

uniform double          time_elapsed;
uniform uint            step_count;
uniform float           fov_rad;

layout(std140, binding = 0) uniform view_state {

    vec3                position;
    vec3                forward;
    
} view;

vec3 get_pixel_direction_from_view ( vec2 pixel_coord, ivec2 resolution ) {

    // @note    convert pixel coordinates to NDC (-1.0 - 1.0)
    //          adding 0.5 centers the ray in the middle of the pixel
    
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
    vec3            rotation;    
    vec3            scale;
    uint            material_id;

};

struct frm_material_t {
    
    vec3            tint;
    float           roughness;

};

struct frm_bvh_t {

    vec4            aabb_min,                       // @note w component needs bit-cast to uint 
                    aabb_max;                       // @note w component needs bit-cast to uint

};

layout(std430, binding = 0) readonly buffer objs { frm_object_t     objects[];   };
layout(std430, binding = 1) readonly buffer mats { frm_material_t   materials[]; };
layout(std430, binding = 2) readonly buffer bvhs { frm_bvh_t        bvh_data[];  };

vec3 sample_object ( uint object_id ) { 

    return materials[objects[object_id].material_id].tint;

}
