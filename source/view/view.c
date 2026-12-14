#include <view/freecam.c>

#define FRM_MAX_OBJECT_COUNT                        ( 128U )
#define FRM_MAX_MATERIAL_COUNT                      ( 32U )
#define FRM_MAX_BVH_DEPTH                           ( (FRM_MAX_OBJECT_COUNT / 2) * (FRM_MAX_OBJECT_COUNT + 1) )

internal int32_t        current_block   = 0;
internal GLsync         fences[3]       = {0};

internal void* frm_create_ssbo ( GLuint* handle, uint64_t block_size ) {

    glGenBuffers(1, handle);
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, *handle);

    GLbitfield flags = GL_MAP_WRITE_BIT | GL_MAP_PERSISTENT_BIT | GL_MAP_COHERENT_BIT;
    glBufferStorage(GL_SHADER_STORAGE_BUFFER, block_size * 3, NULL, flags);
    return glMapBufferRange(GL_SHADER_STORAGE_BUFFER, 0, block_size * 3, flags);

}

typedef struct frm_object_t frm_object_t;
struct frm_object_t {

    vec3                position;
    float               scale;
    
    #define FRM_OBJECTS_BLOCK_SIZE                  ( sizeof(frm_object_t) * FRM_MAX_OBJECT_COUNT )

    #define empty_frm_object_t                      ( frm_object_t ) { 0 }

};

typedef struct frm_material_t frm_material_t;
struct frm_material_t {

    vec3                tint;
    float               roughness;

    #define FRM_MATERIALS_BLOCK_SIZE                ( sizeof(frm_material_t) * FRM_MAX_MATERIAL_COUNT )

    #define empty_frm_material_t                    ( frm_material_t ) { 0 }

};

typedef struct frm_bvh_t frm_bvh_t;
struct frm_bvh_t {

    vec3                position,
                        scale;

    #define FRM_BVH_BLOCK_SIZE                      ( sizeof(frm_bvh_t) * FRM_MAX_BVH_DEPTH )

    #define empty_frm_bvh_t                         ( frm_bvh_t ) { 0 }

};

internal GLuint         objects_ssbo    = -1;
internal uint32_t       object_count    = 0;
internal frm_object_t*  objects         = NULL;

internal GLuint         materials_ssbo  = -1;
internal uint32_t       material_count  = 0;
internal frm_object_t*  materials       = NULL;

internal GLuint         vbh_ssbo        = -1;
internal uint32_t       vbh_count       = 0;
internal frm_object_t*  vbh             = NULL;     // @note will be a heap as each node will only ever have 2 children

int32_t frm_view_start ( frm_view_t* view, frm_graphics_t* graphics ) {

    objects     = frm_create_ssbo(&objects_ssbo, FRM_OBJECTS_BLOCK_SIZE);
    materials   = frm_create_ssbo(&materials_ssbo, FRM_MATERIALS_BLOCK_SIZE);
    vbh         = frm_create_ssbo(&vbh_ssbo, FRM_BVH_BLOCK_SIZE);

    graphics->field_of_view_location      = glGetUniformLocation(graphics->raymarch_program, "fov_rad");
    graphics->step_count_location         = glGetUniformLocation(graphics->raymarch_program, "step_count");
    graphics->time_location               = glGetUniformLocation(graphics->raymarch_program, "time_elapsed");

    if (graphics->field_of_view_location      == -1 
    ||  graphics->step_count_location         == -1
    ||  graphics->time_location               == -1
    ) cdbg_warn("one or more uniforms were either misspelled or unused");

    return 0;

}

int32_t frm_view_update ( frm_view_t* view, frm_config_t* config, frm_window_t* window, frm_graphics_t* graphics ) {

    local_persist uint64_t  last_second = 0,
                            frames_elapsed = 0;

    uint64_t current_second = (uint64_t)window->time_elapsed;
    if (last_second != current_second) {
        if (config->show_fps)
            cdbg_logf("frames per second: %lu", frames_elapsed);
        last_second = current_second;
        frames_elapsed = 0;
    }

    // @note update free camera view
    frm_handle_free_camera(view, config, window);
    view->num_objects = object_count;

    // @note upload constants and view data
    glUniform1f(graphics->field_of_view_location, glm_rad(config->field_of_view));
    glUniform1ui(graphics->step_count_location, config->max_step_count);
    glUniform1d(graphics->time_location, window->time_elapsed);
    glNamedBufferSubData(graphics->view_uniform_buffer_object, 0, sizeof(frm_view_t), view);

    // @note check if we are waiting on the GPU for SSBOs
    if (fences[current_block] != NULL) {
        while (glClientWaitSync(fences[current_block], GL_SYNC_FLUSH_COMMANDS_BIT, 1000000) == GL_TIMEOUT_EXPIRED);
        glDeleteSync(fences[current_block]);
    }
    
    local_persist frm_object_t object_data[2] = {
        {{5.0f,  2.0f, 0.0f}, 1.0f},
        {{-5.0f, 2.0f, 0.0f}, 1.0f}
    };
    object_count = sizeof(object_data) / sizeof(frm_object_t);

    uint64_t offset = current_block * FRM_OBJECTS_BLOCK_SIZE;
    memcpy((void*)objects + offset, object_data, object_count * sizeof(frm_object_t));
        
    glBindBufferRange(GL_SHADER_STORAGE_BUFFER, 0, objects_ssbo, offset, object_count * sizeof(frm_object_t));

    frames_elapsed++;
    return 0;

} 

int32_t frm_view_late_update ( frm_view_t* view, frm_config_t* config, frm_window_t* window, frm_graphics_t* graphics ) {

    fences[current_block] = glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE, 0);
    current_block = (current_block + 1) % 3;
    return 0;

}

int32_t frm_view_end ( frm_view_t* view, frm_graphics_t* graphics ) {



}