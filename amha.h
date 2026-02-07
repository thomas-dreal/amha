/**
 * AMHA - Adaptive Multi-Heap Architecture
 * 
 * Referenzimplementierung zur Bachelor-Thesis
 * "Effiziente Multi-Haufen-Systeme"
 * 
 * Author: Thomas D'Real
 * License: MIT
 */

#ifndef AMHA_H
#define AMHA_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Konfiguration */
#define AMHA_SMALL_THRESHOLD    256     /* Bytes */
#define AMHA_MEDIUM_THRESHOLD   65536   /* 64 KB */
#define AMHA_SLAB_SIZE          4096    /* Page size */
#define AMHA_CACHE_LINE         64      /* Cache line size */

/* Größenklassen für Small Heap */
typedef enum {
    AMHA_SIZE_8    = 0,
    AMHA_SIZE_16   = 1,
    AMHA_SIZE_32   = 2,
    AMHA_SIZE_64   = 3,
    AMHA_SIZE_128  = 4,
    AMHA_SIZE_256  = 5,
    AMHA_SIZE_COUNT
} amha_size_class_t;

/* Heap-Typen */
typedef enum {
    AMHA_HEAP_SMALL,
    AMHA_HEAP_MEDIUM,
    AMHA_HEAP_LARGE
} amha_heap_type_t;

/* Statistiken */
typedef struct {
    uint64_t alloc_count;
    uint64_t free_count;
    uint64_t bytes_allocated;
    uint64_t bytes_freed;
    uint64_t cache_hits;
    uint64_t cache_misses;
} amha_stats_t;

/* Initialisierung und Cleanup */
int amha_init(void);
void amha_destroy(void);

/* Allokation und Deallokation */
void* amha_malloc(size_t size);
void* amha_calloc(size_t nmemb, size_t size);
void* amha_realloc(void* ptr, size_t size);
void amha_free(void* ptr);

/* Aligned Allocation */
void* amha_aligned_alloc(size_t alignment, size_t size);

/* Statistiken */
void amha_get_stats(amha_stats_t* stats);
void amha_print_stats(void);

/* Thread-lokaler Cache */
void amha_thread_init(void);
void amha_thread_cleanup(void);

/* Debug/Profiling */
size_t amha_usable_size(void* ptr);
amha_heap_type_t amha_get_heap_type(void* ptr);

#ifdef __cplusplus
}
#endif

#endif /* AMHA_H */
