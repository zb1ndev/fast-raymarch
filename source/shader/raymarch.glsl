#version 460 core

layout(local_size_x = 8, local_size_y = 8, local_size_z = 1) in;
layout(rgba16f, binding = 0) uniform writeonly image2D image_output;

struct object_t {
    vec3                position;
    uint                flags;
};

uniform float   field_of_view;                              // @note constant
uniform uint    step_count,                                 // @note constant
                num_objects;                                // @note mutable
uniform vec3    camera_position,                            // @note mutable
                camera_direction;                           // @note mutable

// @todo get this working lol.
layout(std140) uniform objects { object_t data[1024]; };    // @note mutable

void main(void) {

    ivec2 texel_coord   = ivec2(gl_GlobalInvocationID.xy);
    ivec2 size          = imageSize(image_output);
    vec3 pixel_color    = vec3(0.2, 0.2, 0.2);

    if (any(greaterThanEqual(texel_coord, size)))
        return;
    imageStore(image_output, texel_coord, vec4(pixel_color, 1.0));

}