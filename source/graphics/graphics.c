#include <graphics/graphics.h>

int32_t frm_graphics_initialize ( frm_graphics_t* out, frm_config_t* config, frm_window_t* window,  uint32_t file_count, const char** shader_files ) {

    if (out == NULL || config == NULL || window == NULL) {
        cdbg_err("invalid parameters");
        return -1;   
    }

    // @note create objects
    glCreateBuffers(1, &out->view_uniform_buffer_object);
    glCreateFramebuffers(1, &out->blit_frame_buffer_object);
    glCreateTextures(GL_TEXTURE_2D, 1, &out->render_texture_object);

    // @note setup render target
    glTextureStorage2D(out->render_texture_object, 1, GL_RGBA16F, config->render_width, config->render_height);
    glBindImageTexture(0, out->render_texture_object, 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_RGBA16F);

    // @note setup view ubo
    glNamedBufferStorage(out->view_uniform_buffer_object, sizeof(frm_view_t), NULL, GL_DYNAMIC_STORAGE_BIT);

    // @note setup frame buffer object
    glNamedFramebufferTexture(
        out->blit_frame_buffer_object, GL_COLOR_ATTACHMENT0, 
        out->render_texture_object, 0
    );

    // @note bind view ubo
    glBindBufferBase(GL_UNIFORM_BUFFER, 0, out->view_uniform_buffer_object);

    if (glCheckNamedFramebufferStatus(out->blit_frame_buffer_object, GL_READ_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        cdbg_err("failed to create named framebuffer");
        return EXIT_FAILURE;
    }

    if (frm_shader_program_from(&out->raymarch_program, file_count, shader_files) < 0) 
        return -1;

    return 0;

}

internal bool frm_is_shader_program_valid ( GLuint program ) {

    GLint is_valid = GL_FALSE;
    glValidateProgram(program);
    glGetProgramiv(program, GL_VALIDATE_STATUS, &is_valid);
    return is_valid == GL_TRUE;
    
}

internal int32_t frm_compile_shader ( GLuint shader ) {

    int32_t success     = 0;
    char info_log[1024] = { 0 };

    glCompileShader(shader);
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    
    if (success != GL_TRUE) {

        glGetShaderInfoLog(shader, sizeof(info_log), NULL, info_log);
        cdbg_errf("%s", info_log);
        glDeleteShader(shader);
        return -1;
    
    }

    return 0;

}

internal int32_t frm_link_shader ( GLuint* out, GLuint shader ) {

    int32_t success     = 0;
    char info_log[1024] = { 0 };

    *out = glCreateProgram();
    glAttachShader(*out, shader);

    glLinkProgram(*out);
    glGetProgramiv(*out, GL_LINK_STATUS, &success);
    glDeleteShader(shader);

    if (success != GL_TRUE) {

        glGetProgramInfoLog(*out, sizeof(info_log), NULL, info_log);
        cdbg_errf("%s", info_log);
        return -1;
    
    }

    return 0;

}

int32_t frm_shader_program_from ( GLuint* out, uint32_t file_count, const char** files ) {

    if (file_count == 0 || files == NULL) {
        cdbg_err("invalid parameters");
        return -1;
    }

    if (frm_is_shader_program_valid(*out))
        glDeleteProgram(*out);

    frm_file_t* sources = calloc(file_count, sizeof(frm_file_t));
    if (sources == NULL) {
        cdbg_err("failed to allocate space for shader source files");
        return -1;
    }

    char path_buffer[1024] = { 0 };
    uint64_t cumulative_length = 0;

    for ( uint32_t i = 0; i < file_count; i++ ) {

        memset(path_buffer, 0, 1024);
        if (snprintf(path_buffer, 1024, "%s%s", FRM_SHADERS_PATH, files[i]) < 0) {
            cdbg_err("failed to constuct shader file path");
            return -1;
        } 

        if (frm_file_open(&sources[i], path_buffer) < 0)
            return -1;
        cumulative_length += sources[i].size;

    }

    frm_string_t shader_source = ( frm_string_t ) {
        .data = calloc(cumulative_length + 1, sizeof(char)),
        .capacity = cumulative_length + 1,
    };


    for ( uint32_t i = 0; i < file_count; i++ ) {
        memcpy(shader_source.data + shader_source.length, sources[i].data, sources[i].size);
        shader_source.length += sources[i].size;
    }

    for ( uint32_t i = 0; i < file_count; i++ )
        if (frm_file_close(&sources[i]) < 0)
            cdbg_warn("failed to close file");

    GLuint compute_shader = glCreateShader(GL_COMPUTE_SHADER);    
    glShaderSource(compute_shader, 1, (const char* const *)&shader_source.data, (const GLuint*)&shader_source.length);
    frm_string_drop(NULL, &shader_source);
    
    if (frm_compile_shader(compute_shader) < 0)
        return -1;
    if (frm_link_shader(out, compute_shader) < 0)
        return -1;

    return 0;

}

int32_t frm_graphics_update ( frm_graphics_t* graphics, frm_window_t* window, frm_config_t* config ) {

    if (graphics == NULL) {
        cdbg_err("invalid parameters");
        return -1;
    }

    cgraf_draw_start(NULL, window->handle);

        GLint groups_x = (config->render_width  + 7) / 8;
        GLint groups_y = (config->render_height + 7) / 8;

        glUseProgram(graphics->raymarch_program);

        // if (frm_update_uniforms(state, view, render, scene) != EXIT_SUCCESS)
        //     cwindow_close(err, state->window_handle);

        glDispatchCompute(groups_x, groups_y, 1);
        glMemoryBarrier(GL_FRAMEBUFFER_BARRIER_BIT);

        glBlitNamedFramebuffer(graphics->blit_frame_buffer_object, 0,
            0, 0, config->render_width, config->render_height,
            0, 0, window->window_width, window->window_height,
            GL_COLOR_BUFFER_BIT, GL_LINEAR
        );

    cgraf_draw_end(NULL, window->handle);

    return 0;

}