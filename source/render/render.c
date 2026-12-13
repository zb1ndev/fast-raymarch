#include <render/render.h>

int32_t frm_render_init(frm_render_t* render, uint16_t render_width, uint16_t render_height) {

    if (render == NULL || render_width == 0 || render_height == 0) {
        cdbg_err("invalid parameters");
        return EXIT_FAILURE;
    }

    // @note create objects
    glCreateBuffers(1, (GLuint*)&render->view_uniform_buffer_object);
    glCreateFramebuffers(1, (GLuint*)&render->blit_frame_buffer_object);
    glCreateTextures(GL_TEXTURE_2D, 1, (GLuint*)&render->render_texture_object);

    // @note setup render target
    glTextureStorage2D((GLuint)render->render_texture_object, 1, GL_RGBA16F, render_width, render_height);
    glBindImageTexture(0, (GLuint)render->render_texture_object, 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_RGBA16F);

    // @note setup view ubo
    glNamedBufferStorage(render->view_uniform_buffer_object, sizeof(frm_view_t), NULL, GL_DYNAMIC_STORAGE_BIT);

    // @note setup frame buffer object
    glNamedFramebufferTexture(
        (GLuint)render->blit_frame_buffer_object, GL_COLOR_ATTACHMENT0, 
        (GLuint)render->render_texture_object, 0
    );

    // @note bind view ubo
    glBindBufferBase(GL_UNIFORM_BUFFER, 0, render->view_uniform_buffer_object);

    if (glCheckNamedFramebufferStatus((GLuint)render->blit_frame_buffer_object, GL_READ_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        cdbg_err("failed to create named framebuffer");
        return EXIT_FAILURE;
    }

    if (frm_load_rm_shader(render, FRM_RAYMARCH_SHADER_PATH) != EXIT_SUCCESS) {
        cdbg_err("failed to load raymarch compute shader");
        return EXIT_FAILURE;
    }

    render->field_of_view_location      = glGetUniformLocation(render->raymarch_program, "fov_rad");
    render->step_count_location         = glGetUniformLocation(render->raymarch_program, "step_count");
    render->time_location               = glGetUniformLocation(render->raymarch_program, "time_elapsed");

    if (render->field_of_view_location      == -1 
    ||  render->step_count_location         == -1
    ||  render->time_location               == -1
    ) cdbg_warn("one or more uniforms were either misspelled or unused");

    return EXIT_SUCCESS;

}

int32_t frm_render_frame(err_t* err, frm_state_t* state, frm_view_t* view, frm_render_t* render, frm_scene_t* scene) {

    if (err == NULL || state == NULL || view == NULL || render == NULL || scene == NULL) {
        cdbg_err("invalid parameters");
        return EXIT_FAILURE;
    }

    // @note resolve window updates
    ccatch(err, cwindow_update(err), cwindow_close(err, state->window_handle););

    cgraf_draw_start(err, state->window_handle);

        GLint groups_x = (state->render_width  + 7) / 8;
        GLint groups_y = (state->render_height + 7) / 8;

        glUseProgram(render->raymarch_program);

        if (frm_update_uniforms(state, view, render, scene) != EXIT_SUCCESS)
            cwindow_close(err, state->window_handle);

        glDispatchCompute(groups_x, groups_y, 1);
        glMemoryBarrier(GL_FRAMEBUFFER_BARRIER_BIT);

        glBlitNamedFramebuffer(render->blit_frame_buffer_object, 0,
            0, 0, state->render_width, state->render_height,
            0, 0, state->window_width, state->window_height,
            GL_COLOR_BUFFER_BIT, GL_LINEAR
        );

    cgraf_draw_end(err, state->window_handle);

    return EXIT_SUCCESS;

}

void frm_render_deinit(frm_render_t* render) {

    if (render == NULL) {
        cdbg_err("invalid parameters");
        return;
    }

    cdbg_warn("nothing to deinit");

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

int32_t frm_update_uniforms(frm_state_t* state, frm_view_t* view, frm_render_t* render, frm_scene_t* scene) {

    if (state == NULL || view == NULL || render == NULL || scene == NULL) {
        cdbg_err("invalid parameters");
        return EXIT_FAILURE;
    }

    local_persist struct timespec start_time = {0};

    struct timespec now;
    timespec_get(&now, TIME_UTC);

    if (start_time.tv_sec == 0 && start_time.tv_nsec == 0)
        start_time = now;

    double time_since_start =
        (double)(now.tv_sec - start_time.tv_sec) +
        (double)(now.tv_nsec - start_time.tv_nsec) / 1e9;

    #define vec3_expand(v) v[0], v[1], v[2]

    // @note submit const data
    glUniform1f(render->field_of_view_location, glm_rad(state->field_of_view));
    glUniform1ui(render->step_count_location, state->max_step_count);
    glUniform1d(render->time_location, time_since_start);

    // @note submit view data
    glNamedBufferSubData(render->view_uniform_buffer_object, 0, sizeof(frm_view_t), view);

    return EXIT_SUCCESS;

}