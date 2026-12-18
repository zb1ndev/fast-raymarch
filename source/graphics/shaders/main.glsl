
bool ray_object_intersect ( uint object_id ) {

    // @note currently this only works with spheres, 
    // but our BVH will consist of AABBs ( Axis Aligned Bounding Boxes )
    /*

        vec2 intersect_aabb(vec3 ray_origin, vec3 inv_dir, vec3 box_min, vec3 box_max) {
            vec3 t0 = (box_min - ray_origin) * inv_dir;
            vec3 t1 = (box_max - ray_origin) * inv_dir;

            vec3 tmin = min(t0, t1);
            vec3 tmax = max(t0, t1);

            float t_enter = max(max(tmin.x, tmin.y), tmin.z);
            float t_exit  = min(min(tmax.x, tmax.y), tmax.z);

            return vec2(t_enter, t_exit);
        }
        
    */

    float radius = length(objects[object_id].scale);
    vec3 to_center = objects[object_id].position - view.position;
    float d2 = dot(to_center, to_center);                           // @note fast squared distance (d^2)
    float r2 = radius * radius;                                     // @note squared radius (R^2)

    if ( d2 <= r2 ) return true;

    float alignment = dot(to_center, ray.direction);

    return ( alignment >= 0.0 ) 
        ? (d2 - alignment * alignment) <= r2
        : false;

}


uint gathered_ids[1024];
uint gathered_id_count = 0;

void gather_aligned_nodes ( void ) {

    gathered_id_count = 0;

    for ( uint i = 0; i < objects.length(); i++ ) { 
        
        if ( ray_object_intersect(i) )
            gathered_ids[gathered_id_count++] = i;

        // @todo traverse BVH nodes and accumulate possible collisions

    }

}

vec3 march_ray ( out bool escaped, out bool did_hit, out uint hit_object ) {

    did_hit = false;

    if ( gathered_id_count == 0 )
        return sample_enviornment();

    float closest_distance = INFINITY;
    for ( uint i = 0; i < gathered_id_count; i++ ) {

        frm_object_t current_object = objects[gathered_ids[i]];
        float point_distance = distance(ray.position, current_object.position) - length(current_object.scale);

        if ( point_distance < closest_distance ) {
            closest_distance = point_distance;
            hit_object = gathered_ids[i];
        }
    
    }

    // @note early exit, we missed everything and were all doomed
    escaped = ( closest_distance > MAX_STEP_DISTANCE );
    if ( escaped == true ) return sample_enviornment();

    if ( closest_distance < COLLISION_DISTANCE ) {

        // @todo implement index of refraction and handle transparency

        ray.direction = reflect(ray.direction, normalize(ray.position - objects[hit_object].position));
        ray.position += ray.direction * (COLLISION_DISTANCE * 2.0);
        did_hit = true;

        return sample_object(hit_object); 
    
    }

    ray.position += ray.direction * closest_distance;    
    return vec3(0.0);

}

vec3 get_pixel_color ( vec2 pixel_coord, ivec2 resolution ) {

    // @note with 1000 objects v1: 4 FPS, v2: ~30 FPS
    // we need to make sure that this is actually rendering right, 
    // the old version looked better.

    bool escaped    = false;
    bool did_hit    = false;
    vec3 result     = vec3(0.0);
    vec3 last_dir   = vec3(0.0);
    vec3 throughput = vec3(1.0);

    ray.position    = view.position;
    ray.direction   = get_pixel_direction_from_view(pixel_coord, resolution);

    for ( uint i = 0; i < step_count; i++ ) {

        // @note meaning we have reflected or just startedS
        if ( escaped == false && ray.direction != last_dir ) {
            last_dir = ray.direction;
            gather_aligned_nodes();
        }

        uint hit_object;
        vec3 contribution = march_ray(escaped, did_hit, hit_object);

        // @todo handle materials, currently everything is just a perfect mirror
        // also need to handle shading, which will result in another ray march

        if ( escaped == true )
            return throughput * contribution;
        if ( did_hit == true ) 
            throughput *= contribution;

    }

    // @note fallback enviornment sample
    return throughput * sample_enviornment();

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