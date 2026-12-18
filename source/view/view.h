#if !defined( FRM_VIEW_H )
#define FRM_VIEW_H

#include <core/core.h>
#include <base/base.h>
#include <config/config.h>
#include <window/window.h>
#include <graphics/graphics.h>

typedef struct frm_object_t frm_object_t;
struct frm_object_t {

    // @todo    make them 3 vec4s so that we can make
    //          a transformation matrix in the shader.
    
    vec3                position;                   __pad_4_bytes(0);
    vec3                rotation;                   __pad_4_bytes(1);
    vec3                scale;

    uint32_t            material_id;

    #define FRM_MAX_OBJECT_COUNT                    ( 1024U )
    #define FRM_OBJECTS_BLOCK_SIZE                  ( sizeof(frm_object_t) * FRM_MAX_OBJECT_COUNT )

    #define empty_frm_object_t                      ( frm_object_t ) { 0 }

};

typedef struct frm_material_t frm_material_t;
struct frm_material_t {

    vec3                tint;
    float               roughness;

    #define FRM_MAX_MATERIAL_COUNT                  ( 32U )
    #define FRM_MATERIALS_BLOCK_SIZE                ( sizeof(frm_material_t) * FRM_MAX_MATERIAL_COUNT )

    #define empty_frm_material_t                    ( frm_material_t ) { 0 }

};

typedef struct frm_aabb_t frm_aabb_t;
struct frm_aabb_t {

    vec3                min;
    uint32_t            id_start;

    vec3                max;
    uint32_t            id_count;

    #define FRM_MAX_AABB_COUNT                      ( FRM_MAX_OBJECT_COUNT + ( FRM_MAX_OBJECT_COUNT - 1 ) )
    #define FRM_AABB_BLOCK_SIZE                     ( sizeof(frm_aabb_t) * ( FRM_MAX_AABB_COUNT ) )

    #define empty_ffrm_aabb_t                       ( frm_aabb_t ) { 0 }

};

typedef struct frm_scene_t frm_scene_t;
struct frm_scene_t {

    frm_object_t*       object_data;
    frm_aabb_t*         bvh_data;

    uint32_t            object_data_size,
                        bvh_data_size;

    #define FRM_MAX_BVH_DEPTH                       ( 10U )

    #define empty_frm_scene_t                       ( frm_scene_t ) { 0 }

};

int32_t                 frm_view_start              ( frm_view_t* view, frm_window_t* window, frm_graphics_t* graphics );
int32_t                 frm_view_update             ( frm_view_t* view, frm_config_t* config, frm_window_t* window, frm_graphics_t* graphics );
int32_t                 frm_view_late_update        ( frm_view_t* view, frm_config_t* config, frm_window_t* window, frm_graphics_t* graphics );
int32_t                 frm_view_end                ( frm_view_t* view, frm_graphics_t* graphics );

#endif // FRM_VIEW_H