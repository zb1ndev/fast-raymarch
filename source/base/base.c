#include <base/base.h>

int32_t frm_file_open ( frm_file_t* out, const char* file_path ) {

    if (out == NULL || file_path == NULL) {
        cdbg_err("invalid parameters");
        return -1;
    }

    FILE* file = fopen(file_path, "rb");
    if (file == NULL) {
        cdbg_errf("failed to open file: %s", file_path);
        return -1;
    }

    struct stat fd_stat;
    int fd = fileno(file);
    if (fstat(fd, &fd_stat) < 0) {
        cdbg_errf("failed to get file size %s", file_path);
        fclose(file);
        return -1;
    }

    char* result = mmap(NULL, fd_stat.st_size, PROT_READ, MAP_PRIVATE, fd, 0);
    fclose(file);

    if (result == MAP_FAILED) {
        cdbg_errf("failed to map file: %s", file_path);
        return -1;
    }

    out->size = fd_stat.st_size;
    out->data = result;
    return 0;

}

int32_t frm_file_close ( frm_file_t* file ) {

    if (file == NULL) {
        cdbg_err("invalid parameters");
        return -1;
    }

    munmap((void*)file->data, file->size);
    return 0;

}

int32_t frm_arena_create ( frm_arena_t* out, uint64_t size ) {

    if (out == NULL || size == 0) {
        cdbg_err("invalid parameters");
        return -1;
    }

    void* data = calloc(size, 1);
    if (data == NULL) {
        cdbg_err("failed to allocate space for arena");
        return -1;
    }

    out->data   = data;
    out->size   = size;
    out->offset = 0;
    return 0;

}

void* frm_arena_alloc ( frm_arena_t* arena, uint64_t size, uint64_t alignment ) {

    if (arena == NULL || size == 0) {
        cdbg_err("invalid parameters");
        return NULL;
    }

    uint64_t algn = alignment > 0 
        ? ALIGN(arena->data + arena->offset, alignment)
        : 0;

    if (arena->offset + algn + size >= arena->size) {
        cdbg_err("arena out of memory");
        return NULL;
    }
    
    void* result = arena->data + arena->offset + algn; 
    arena->offset += algn + size;
    return result;

}

int32_t frm_arena_free ( frm_arena_t* arena ) {

    if (arena == NULL) {
        cdbg_err("invalid parameters");
        return -1;
    }

    if (arena->data != NULL)
        free(arena->data);
    *arena = empty_frm_arena_t;
    
    return 0;

}

int32_t frm_string_from ( frm_arena_t* arena, frm_string_t* out, const char* fmt, ... ) {
    
    if (out == NULL || fmt == NULL) {
        cdbg_err("invalid parameters");
        return -1;
    }

    va_list list;
    va_start(list, fmt);
    out->capacity = vsnprintf(NULL, 0, fmt, list) + 1;
    va_end(list);

    if (arena == NULL) /* we need to do an independent allocation */ {

        out->data = calloc(out->capacity, sizeof(char));
        if (out->data == NULL) {
            cdbg_err("failed to allocate space for string");
            return -1;
        }

        goto finish;

    }

    out->data = frm_arena_alloc(arena, out->capacity, 0);
    if (out->data == NULL) {
        cdbg_err("arena failed to allocate space for string");
        return -1;
    }

finish:

    va_start(list, fmt);
    vsnprintf(out->data, out->capacity, fmt, list);
    va_end(list);

    out->length = out->capacity - 1;
    return 0;

}

int32_t frm_string_drop ( frm_arena_t* arena, frm_string_t* string ) {

    if (string == NULL) {
        cdbg_err("invalid parameters");
        return -1;
    }

    if (arena != NULL)
        return 0;

    if (string->data != NULL)
        free(string->data);
    *string = empty_frm_string_t;

    return 0;

}