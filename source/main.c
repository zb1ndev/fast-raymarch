#include <core/core.h>
#include <base/base.h>
#include <scene/scene.h>
#include <render/render.h>

int32_t main(int32_t argc, const char** argv) {

    err_t err           = CORE_SUCCESS;
    frm_state_t state   = empty_frm_state_t;
    frm_scene_t scene   = empty_frm_scene_t;
    frm_render_t render = empty_frm_render_t;

    if (frm_start_from_args(&err, argc, argv, &state) != EXIT_SUCCESS)
        goto l_exit;

    if (frm_scene_load_from_file(state.target_scene, &scene) != EXIT_SUCCESS)
        goto l_exit;

    if (frm_render_init(&render, state.render_width, state.render_height) != EXIT_SUCCESS)
        goto l_exit;

    while (!cwindow_get_closed(&err, state.window_handle)) {

        if (cinput_get_key(&err, CORE_KEYCODE_ESC) || err != CORE_SUCCESS)
            cwindow_close(&err, state.window_handle);
        if (cinput_get_key(&err, CORE_KEYCODE_R) || err != CORE_SUCCESS)
            if (frm_load_rm_shader(&render, FRM_RAYMARCH_SHADER_PATH) != EXIT_SUCCESS)
                cwindow_close(&err, state.window_handle);
        cwindow_update(&err);

        cgraf_draw_start(NULL, state.window_handle);

            GLint groups_x = (state.render_width  + 7) / 8;
            GLint groups_y = (state.render_height + 7) / 8;

            glUseProgram(render.raymarch_program);

            if (frm_update_uniforms(&state, &render, &scene) != EXIT_SUCCESS)
                cwindow_close(&err, state.window_handle);

            glDispatchCompute(groups_x, groups_y, 1);
            glMemoryBarrier(GL_FRAMEBUFFER_BARRIER_BIT);

            glBlitNamedFramebuffer(render.blit_frame_buffer_object, 0,
                0, 0, state.render_width, state.render_height,
                0, 0, state.window_width, state.window_height,
                GL_COLOR_BUFFER_BIT, GL_LINEAR
            );

        cgraf_draw_end(NULL, state.window_handle);

    }

l_exit:

    frm_render_deinit(&render);

    ccatch(&err, frm_stop(&err, &state),
        return EXIT_FAILURE; 
    );  return EXIT_SUCCESS;

}

/* AoC Day 2:

    uint32_t program_count = 0;
    char* data = frm_open_and_read_file("./program.txt", &program_count);

    uint32_t program_idx_map[255] = {0};
    program_idx_map['r'] = 0;
    program_idx_map['o'] = 1;
    program_idx_map['y'] = 2;
    program_idx_map['g'] = 3;
    program_idx_map['b'] = 4;
    program_idx_map['v'] = 5;

    const uint32_t distance_table[6][6] = {
        {6,1,2,3,4,5},
        {5,6,1,2,3,4},
        {4,5,6,1,2,3},
        {3,4,5,6,1,2},
        {2,3,4,5,6,1},
        {1,2,3,4,5,6},
    };

    uint32_t start = 'r';
    uint32_t total_distance = 0;
    for (uint32_t i = 0; i < program_count; i++) {
        uint32_t end = data[i];
        total_distance += distance_table[program_idx_map[start]][program_idx_map[end]];
        start = end;
    }
        
    printf("distance: %u\n", total_distance);

    frm_close_file(data, program_count);

*/