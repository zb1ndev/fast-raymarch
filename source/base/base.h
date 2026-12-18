#if !defined( FRM_BASE_H )
#define FRM_BASE_H

#include <core/core.h>

#define __pad_4_bytes(n)                            float _pad_0 ## n
#define ignore                                      ( void )

#define is_pow2(v)                                  ((((v)-1)&(v))==0)
#define ull_nrst_pow2(v)                            (1ULL << (64 - __builtin_clzll((v) - 1)))
#define vec3_expand(v)                              (v)[0], (v)[1], (v)[2]

#include <time.h>
#include <sys/stat.h>
#include <sys/mman.h>

typedef struct frm_file_t frm_file_t;
struct frm_file_t {

#if defined(CORE_PLATFORM_LINUX)

    const char*         data;
    uint64_t            size;

#endif // CORE_PLATFORM_LINUX

    #define empty_frm_file_t                        ( frm_file_t ) { 0 }

};

int32_t                 frm_file_open               ( frm_file_t* out, const char* file_path );
int32_t                 frm_file_close              ( frm_file_t* file );

typedef struct frm_arena_t frm_arena_t;
struct frm_arena_t {

    void*               data;
    uint64_t            size,
                        offset;

    #define empty_frm_arena_t                       ( frm_arena_t ) { 0 }

};

int32_t                 frm_arena_create            ( frm_arena_t* out, uint64_t size );
void*                   frm_arena_alloc             ( frm_arena_t* arena, uint64_t size, uint64_t alignment );
int32_t                 frm_arena_free              ( frm_arena_t* arena );

typedef struct frm_string_t frm_string_t;
struct frm_string_t {
    
    char*               data;
    uint64_t            length,
                        capacity;                   // @note treated as a string view when capacity is 0 

    #define empty_frm_string_t                      ( frm_string_t ) { 0 }

};

int32_t                 frm_string_from             ( frm_arena_t* arena, frm_string_t* out, const char* fmt, ... );
int32_t                 frm_string_drop             ( frm_arena_t* arena, frm_string_t* string );

#endif // FRM_BASE_H