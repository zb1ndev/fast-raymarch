#include <render/render.h>

int32_t frm_render_init(frm_render_t* render, uint16_t render_width, uint16_t render_height) {

    if (render == NULL && render_width > 0 && render_height > 0) {
        cdbg_err("invalid parameters");
        return EXIT_FAILURE;
    }

    // @note create objects
    glCreateFramebuffers(1, (GLuint*)&render->blit_frame_buffer_object);
    glCreateTextures(GL_TEXTURE_2D, 1, (GLuint*)&render->render_texture_object);

    // @note setup render target
    glTextureStorage2D((GLuint)render->render_texture_object, 1, GL_RGBA16F, render_width, render_height);
    glBindImageTexture(0, (GLuint)render->render_texture_object, 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_RGBA16F);
    
    // @note setup frame buffer object
    glNamedFramebufferTexture(
        (GLuint)render->blit_frame_buffer_object, GL_COLOR_ATTACHMENT0, 
        (GLuint)render->render_texture_object, 0
    );

    if (glCheckNamedFramebufferStatus((GLuint)render->blit_frame_buffer_object, GL_READ_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        cdbg_err("failed to create named framebuffer");
        return EXIT_FAILURE;
    }

    if (frm_load_rm_shader(render, FRM_RAYMARCH_SHADER_PATH) != EXIT_SUCCESS) {
        cdbg_err("failed to load raymarch compute shader");
        return EXIT_FAILURE;
    }

    render->field_of_view_location      = glGetUniformLocation(render->raymarch_program, "field_of_view");
    render->step_count_location         = glGetUniformLocation(render->raymarch_program, "step_count");
    render->num_objects_location        = glGetUniformLocation(render->raymarch_program, "num_objects");
    render->camera_position_location    = glGetUniformLocation(render->raymarch_program, "camera_position");
    render->camera_direction_location   = glGetUniformLocation(render->raymarch_program, "camera_direction");

    if (render->field_of_view_location      == -1 
    ||  render->step_count_location         == -1 
    ||  render->num_objects_location        == -1 
    ||  render->camera_position_location    == -1 
    ||  render->camera_direction_location   == -1
    ) cdbg_warn("one or more uniforms were either misspelled or unused");

    return EXIT_SUCCESS;

}

int32_t frm_load_rm_shader(frm_render_t* render, const char* file_name) {

    if (render == NULL || file_name == NULL) {
        cdbg_err("invalid parameters");
        return EXIT_FAILURE;
    }

    GLint is_valid = GL_FALSE;
    glValidateProgram(render->raymarch_program);
    glGetProgramiv(render->raymarch_program, GL_VALIDATE_STATUS, &is_valid);
    if (is_valid == GL_TRUE)
        glDeleteProgram(render->raymarch_program);

    uint32_t cs_size = 0;
    const char* cs_data = frm_open_and_read_file(file_name, &cs_size);
    if (cs_data == NULL) {
        cdbg_err("failed to read compute shader file");
        return EXIT_FAILURE;
    }

    GLint cs_length         = (GLint)cs_size;
    GLuint compute_shader   = glCreateShader(GL_COMPUTE_SHADER);
    
    glShaderSource(compute_shader, 1, &cs_data, &cs_length);
    frm_close_file((char*)cs_data, cs_size);

    int32_t success     = 0;
    char info_log[1024] = {0};
    glCompileShader(compute_shader);
    glGetShaderiv(compute_shader, GL_COMPILE_STATUS, &success);
    if (success != GL_TRUE) {
        glGetShaderInfoLog(compute_shader, sizeof(info_log), NULL, info_log);
        cdbg_errf("%s", info_log);
        glDeleteShader(compute_shader);
        return EXIT_FAILURE;
    }

    render->raymarch_program = glCreateProgram();
    glAttachShader(render->raymarch_program, compute_shader);
    glLinkProgram(render->raymarch_program);
    glGetProgramiv(render->raymarch_program, GL_LINK_STATUS, &success);
    glDeleteShader(compute_shader);

    if (success != GL_TRUE) {
        glGetProgramInfoLog(render->raymarch_program, sizeof(info_log), NULL, info_log);
        cdbg_errf("%s", info_log);
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;

}

int32_t frm_update_uniforms(frm_state_t* state, frm_render_t* render, frm_scene_t* scene) {

    if (state == NULL || render == NULL || scene == NULL) {
        cdbg_err("invalid parameters");
        return EXIT_FAILURE;
    }

    #define vec3_expand(v) v[0], v[1], v[2]

    glUniform1f(render->field_of_view_location, state->field_of_view);
    glUniform1ui(render->step_count_location, state->max_step_count);
    glUniform1ui(render->num_objects_location, scene->object_count);

    glUniform3f(render->camera_position_location, vec3_expand(render->camera_position));
    glUniform3f(render->camera_direction_location, vec3_expand(render->camera_direction));

    return EXIT_SUCCESS;

}

void frm_render_deinit(frm_render_t* render) {

    if (render == NULL) {
        cdbg_err("invalid parameters");
        return;
    }

    cdbg_warn("nothing to deinit");

}

