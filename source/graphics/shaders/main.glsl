#version 460 core

layout(local_size_x = 8, local_size_y = 8, local_size_z = 1) in;
layout(rgba16f, binding = 0) uniform writeonly image2D image_output;

uniform uint            step_count;
uniform float           fov_rad;
uniform double          time_elapsed;

layout(std140, binding = 0) uniform view_state {
    
    vec3                position;
    uint                num_objects;
    vec3                forward;

} view;

// @note math constants
const float INFINITY            = uintBitsToFloat(0x7F800000u);
const float NEG_INFINITY        = uintBitsToFloat(0xFF800000u);
const float PI                  = 3.14159265;

struct sdf_point_t {

    vec3            position;
    float           radius;

};

const float COLLISION_DISTANCE  = 0.01;
const float ROUGHNESS           = 0.1;

// @note the following objects are just test objects
sdf_point_t points[2] = sdf_point_t[2] (
    sdf_point_t(vec3(5.0,  2.0, 0.0), 1.0),
    sdf_point_t(vec3(-5.0, 2.0, 0.0), 1.0)
);

struct ray_t {

    vec3                position;
    vec3                direction;
    bool                reflected;

} ray;

vec3 light_direction;

vec3 sample_object ( void ) { 

    return vec3(1.0); 

}

float air_mass ( float cos_zenith ) {

    cos_zenith = clamp(cos_zenith, 0.0, 1.0);
    float z_deg = degrees(acos(cos_zenith));
    return 1.0 / (cos_zenith + 0.50572 * pow(96.07995 - z_deg, -1.6364));

}

vec3 aces_tonemap ( vec3 x ) {
    
    return clamp((x * (2.51 * x + 0.03)) / (x * (2.43 * x + 0.59) + 0.14), 0.0, 1.0);
    
}

vec3 sample_enviornment(void) /* AI GENERATED PBR SKY SHADER */ {

    const vec3  TAU_R                   = vec3(0.043, 0.100, 0.245);
    const vec3  TAU_M                   = vec3(0.030);
    const vec3  TAU_O                   = vec3(0.0104, 0.0300, 0.0014);
    const float SKY_EXPOSURE            = 16.0;

    const float MIE_EXTINCTION_SCALE    = 1.1;                              // @note extinction = scattering / 0.9, aerosols also absorb a bit
    const float MIE_G                   = 0.998;                            // @note Henyey-Greenstein anisotropy, closer to 1.0 = tighter glow around the sun
    const float MIE_DENOMINATOR_MIN     = 0.001;                            // @note keeps pow() base positive when looking straight at the sun
    const float AIR_MASS_DIFF_MIN       = 1e-3;                             // @note avoids divide by zero when view and sun air masses match

    const float HORIZON_FADE_START      = -0.06;                            // @note sun gone below this sun height
    const float HORIZON_FADE_END        = 0.04;                             // @note sun at full strength above this sun height

    const float TWILIGHT_START          = -0.25;                            // @note no glow below this sun height
    const float TWILIGHT_END            = -0.02;                            // @note full glow above this sun height
    const vec3  TWILIGHT_COLOR          = vec3(0.015, 0.035, 0.09);
    const float TWILIGHT_ZENITH_WEIGHT  = 0.4;                              // @note glow strength straight up
    const float TWILIGHT_HORIZON_GAIN   = 0.2;                              // @note extra glow added toward the horizon

    vec3 tau_ext = TAU_R + TAU_M * MIE_EXTINCTION_SCALE + TAU_O;
    vec3 sun_dir = -light_direction;

    float view_air_mass = air_mass(ray.direction.y);
    float sun_air_mass  = air_mass(sun_dir.y);
    float horizon_fade  = smoothstep(HORIZON_FADE_START, HORIZON_FADE_END, sun_dir.y);

    vec3 sun_transmittance = exp(-tau_ext * sun_air_mass) * horizon_fade;
    vec3 attenuated_sun    = vec3(1.0) * sun_transmittance;

    float cos_theta      = dot(ray.direction, sun_dir);
    float rayleigh_phase = 3.0 / (16.0 * PI) * (1.0 + cos_theta * cos_theta);

    float mie_phase = (1.0 - MIE_G * MIE_G)
        / (4.0 * PI * pow(max(1.0 + MIE_G * MIE_G - 2.0 * MIE_G * cos_theta, MIE_DENOMINATOR_MIN), 1.5));

    float d = view_air_mass - sun_air_mass;
    vec3 inscatter = (abs(d) < AIR_MASS_DIFF_MIN)
        ? view_air_mass * exp(-tau_ext * sun_air_mass)
        : view_air_mass * (exp(-tau_ext * sun_air_mass) - exp(-tau_ext * view_air_mass)) / (tau_ext * d);

    vec3 phase_term = TAU_R * rayleigh_phase + TAU_M * mie_phase;
    vec3 sky_color  = vec3(1.0) * phase_term * inscatter * SKY_EXPOSURE * horizon_fade;
    float twilight = smoothstep(TWILIGHT_START, TWILIGHT_END, sun_dir.y) * (1.0 - horizon_fade);
    sky_color += TWILIGHT_COLOR * twilight * (TWILIGHT_ZENITH_WEIGHT + TWILIGHT_HORIZON_GAIN * (1.0 - abs(ray.direction.y)));

    return aces_tonemap(sky_color);
    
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
    
    float sun_angle = float(time_elapsed) * (2.0 * PI / 5.0);
    light_direction = normalize(vec3(cos(sun_angle), sin(sun_angle), 0.0));

    if (any(greaterThanEqual(texel_coord, size)))
        return;
    imageStore(image_output, texel_coord, vec4(get_pixel_color(texel_coord, size), 1.0));

}