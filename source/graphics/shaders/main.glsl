
vec3 march_ray ( out bool escaped ) {

    escaped = false;
    uint  closest_point_id = 0;
    float closest_distance = INFINITY;

    // @note find the closest point
    for ( uint i = 0; i < view.object_count; i++ ) {
        float point_distance = distance(ray.position, objects[i].position) - objects[i].scale;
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

        ray.direction = reflect(ray.direction, normalize(ray.position - objects[closest_point_id].position));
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