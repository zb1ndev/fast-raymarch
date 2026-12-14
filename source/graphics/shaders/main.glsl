
vec3 march_ray ( out bool escaped, out uint hit_object ) {

    // @todo traverse BVH nodes and accumulate possible collisions
    // for ( uint i = 0; i < objects.length(); i++ ) { }

    if ( false /* @todo if there are no objects from gather step, skip */ )
        return sample_enviornment();

    
    float closest_distance = INFINITY;
    for ( uint i = 0; i < objects.length(); i++ ) { // @todo make this loop over previously gathers objects

        float point_distance = distance(ray.position, objects[i].position) - length(objects[i].scale);
        if ( point_distance < closest_distance ) {
            closest_distance = point_distance;
            hit_object = i;
        }
    
    }

    // @note early exit, we missed everything and were all doomed
    escaped = ( closest_distance > MAX_STEP_DISTANCE );
    if ( escaped == true ) return sample_enviornment();

    if ( closest_distance < COLLISION_DISTANCE ) {

        // @todo implement index of refraction and handle transparency

        ray.direction = reflect(ray.direction, normalize(ray.position - objects[hit_object].position));
        ray.position += ray.direction * (COLLISION_DISTANCE * 2.0);
        return sample_object(hit_object); 
    
    }

    ray.position += ray.direction * closest_distance;    
    return vec3(0.0);

}

vec3 get_pixel_color ( vec2 pixel_coord, ivec2 resolution ) {

    bool escaped    = false;
    vec3 result     = vec3(0.0);

    ray.position    = view.position;
    ray.direction   = get_pixel_direction_from_view(pixel_coord, resolution);

    for ( uint i = 0; i < step_count; i++ ) {

        uint hit_object;
        vec3 contribution = march_ray(escaped, hit_object);

        // @todo handle materials, currently everything is just a perfect mirror
        // also need to handle shading, which will result in another ray march

        result = mix(result, contribution, 1.0);
        if ( escaped == true ) break;

    }
        
    return result;

}

void main ( void ) {

    ivec2 texel_coord   = ivec2(gl_GlobalInvocationID.xy);
    ivec2 size          = imageSize(image_output);

    // @note rotate the sun ( day-night cycle )    
    float sun_angle     = float(time_elapsed) * (2.0 * PI / 5.0);
    light_direction     = normalize(vec3(cos(sun_angle), sin(sun_angle), 0.0));

    if ( any(greaterThanEqual(texel_coord, size)) )
        return;
    imageStore(image_output, texel_coord, vec4(get_pixel_color(texel_coord, size), 1.0));

}