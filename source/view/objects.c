#include <view/view.h>

internal frm_scene_t scene = empty_frm_scene_t;

internal void frm_object_get_min ( frm_object_t* object, vec3* out ) {

    // @note currently, we only support spheres so this is extremely simple

    float half_radius = glm_vec3_norm(object->position);
    (*out)[0] = object->position[0] - half_radius;
    (*out)[1] = object->position[1] - half_radius;
    (*out)[2] = object->position[2] - half_radius;

}

internal void frm_object_get_max ( frm_object_t* object, vec3* out ) {
    
    // @note currently, we only support spheres so this is extremely simple

    float half_radius = glm_vec3_norm(object->position);
    (*out)[0] = object->position[0] + half_radius;
    (*out)[1] = object->position[1] + half_radius;
    (*out)[2] = object->position[2] + half_radius;

}

internal int32_t frm_scene_from_objects ( frm_object_t* objects, uint32_t object_count ) {

    if ( objects == NULL || object_count <= 0 ) {
        cdbg_err("invalid parameters");
        return -1;
    }

    if ( object_count > FRM_MAX_OBJECT_COUNT )
        object_count = FRM_MAX_OBJECT_COUNT;

    scene.object_data_size  = object_count;
    scene.bvh_data_size     = ( scene.object_data_size + ( scene.object_data_size - 1 ) );

    cdbg_logf("BVH Object allocation: %lu", scene.object_data_size  * sizeof(frm_object_t));
    cdbg_logf("BVH AABB allocation: %lu",   scene.bvh_data_size     * sizeof(frm_aabb_t));
    
    scene.object_data   = calloc(scene.object_data_size, sizeof(frm_object_t));
    scene.bvh_data      = calloc(scene.bvh_data_size, sizeof(frm_aabb_t));

    if ( scene.object_data == NULL || scene.bvh_data == NULL) {
        cdbg_err("failed to allocate space for scene");
        return -1;
    }

    uint32_t depth = (  uint32_t )roundf(log2f((float)scene.bvh_data_size) + 1.0f);
    if ( depth > FRM_MAX_BVH_DEPTH ) depth = FRM_MAX_BVH_DEPTH;

    vec3    global_max      = { 0.0f, 0.0f, 0.0f },
            global_min      = { 0.0f, 0.0f, 0.0f },
            global_center   = { 0.0f, 0.0f, 0.0f },
            
            current_max     = { 0.0f, 0.0f, 0.0f },
            current_min     = { 0.0f, 0.0f, 0.0f };

    // @note find the absolute min and max bounds of the scene

    frm_object_get_max(&objects[0], &global_max);
    frm_object_get_min(&objects[0], &global_min);

    for ( uint32_t o = 1; o < object_count; o++ ) {

        frm_object_get_max(&objects[o], &current_max);
        frm_object_get_min(&objects[o], &current_min);

        glm_vec3_maxv(global_max, current_max, global_max);
        glm_vec3_minv(global_min, current_min, global_min);
    
    }

    // @note find the center of the scene bounds, from which we will split our bvh
    
    glm_vec3_add(global_min, global_max, global_center);
    glm_vec3_scale(global_center, 0.5f, global_center);

    // @todo morton code sort...

    ignore memcpy(scene.object_data, objects, object_count * sizeof(frm_object_t));

    return 0;

}

internal int32_t frm_load_test_scene ( uint32_t width, uint32_t height, uint32_t depth ) {

    if ( width == 0 || height == 0 || depth == 0 ) {
        cdbg_err("invalid parameters");
        return -1;
    }

    uint32_t unaligned_object_count = width * height * width;
    frm_object_t* unaligned_objects = calloc(unaligned_object_count, sizeof(frm_object_t));

    if ( unaligned_objects == NULL ) {
        cdbg_err("failed to allocate space for scene objects");
        return -1;
    }

    for ( uint32_t i = 0; i < unaligned_object_count; i++ ) {

        float x = ( float )( i % width );
        float y = ( float )( (i / width) % height );
        float z = ( float )( (i / (width * height)) % depth );

        unaligned_objects[i] = ( frm_object_t ) {
            .position    = { x,    y,    z },
            .rotation    = { 0.0f, 0.0f, 0.0f },
            .scale       = { 0.2f, 0.2f, 0.2f },
            .material_id = 0
        };

    }

    if ( frm_scene_from_objects(unaligned_objects, unaligned_object_count) < 0 ) {
        cdbg_errf("failed to load %lu test objects into scene", unaligned_object_count);
        free(unaligned_objects);
        return -1;
    }
    
    free(unaligned_objects);
    return 0;

}
