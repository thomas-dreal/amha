/**
 * AMHA - Adaptive Multi-Heap Architecture
 * Hauptimplementierung
 */

#include "amha.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <pthread.h>
#include <sys/mman.h>

/* Thread-lokaler Cache */
typedef struct {
    void* cache[AMHA_SIZE_COUNT][32];  /* Pro Größenklasse 32 Einträge */
    int cache_count[AMHA_SIZE_COUNT];
} amha_thread_cache_t;

static __thread amha_thread_cache_t* tl_cache = NULL;

/* Globale Statistiken */
static amha_stats_t global_stats = {0};
static pthread_mutex_t stats_lock = PTHREAD_MUTEX_INITIALIZER;

/* Slab-Struktur für Small Heap */
typedef struct amha_slab {
    struct amha_slab* next;
    amha_size_class_t size_class;
    uint32_t used_count;
    uint8_t bitmap[64];
    char data[];
} amha_slab_t;

/* Heap-Strukturen */
static amha_slab_t* small_heaps[AMHA_SIZE_COUNT] = {NULL};
static pthread_mutex_t heap_locks[AMHA_SIZE_COUNT];

/* Größenklasse ermitteln */
static inline amha_size_class_t get_size_class(size_t size) {
    if (size <= 8) return AMHA_SIZE_8;
    if (size <= 16) return AMHA_SIZE_16;
    if (size <= 32) return AMHA_SIZE_32;
    if (size <= 64) return AMHA_SIZE_64;
    if (size <= 128) return AMHA_SIZE_128;
    return AMHA_SIZE_256;
}

/* Größe für Klasse */
static inline size_t class_to_size(amha_size_class_t cls) {
    static const size_t sizes[] = {8, 16, 32, 64, 128, 256};
    return sizes[cls];
}

int amha_init(void) {
    for (int i = 0; i < AMHA_SIZE_COUNT; i++) {
        pthread_mutex_init(&heap_locks[i], NULL);
    }
    return 0;
}

void amha_destroy(void) {
    for (int i = 0; i < AMHA_SIZE_COUNT; i++) {
        pthread_mutex_destroy(&heap_locks[i]);
        /* Free all slabs */
        amha_slab_t* slab = small_heaps[i];
        while (slab) {
            amha_slab_t* next = slab->next;
            munmap(slab, AMHA_SLAB_SIZE);
            slab = next;
        }
    }
}

void amha_thread_init(void) {
    if (!tl_cache) {
        tl_cache = calloc(1, sizeof(amha_thread_cache_t));
    }
}

void amha_thread_cleanup(void) {
    if (tl_cache) {
        /* Flush cache back to global heaps */
        for (int i = 0; i < AMHA_SIZE_COUNT; i++) {
            for (int j = 0; j < tl_cache->cache_count[i]; j++) {
                free(tl_cache->cache[i][j]);
            }
        }
        free(tl_cache);
        tl_cache = NULL;
    }
}

/* Small allocation via slab */
static void* alloc_small(size_t size) {
    amha_size_class_t cls = get_size_class(size);
    size_t real_size = class_to_size(cls);
    
    /* Check thread-local cache first */
    if (tl_cache && tl_cache->cache_count[cls] > 0) {
        pthread_mutex_lock(&stats_lock);
        global_stats.cache_hits++;
        pthread_mutex_unlock(&stats_lock);
        return tl_cache->cache[cls][--tl_cache->cache_count[cls]];
    }
    
    pthread_mutex_lock(&stats_lock);
    global_stats.cache_misses++;
    pthread_mutex_unlock(&stats_lock);
    
    /* Fallback to malloc for simplicity in reference implementation */
    void* ptr = malloc(real_size + sizeof(size_t));
    if (ptr) {
        *(size_t*)ptr = real_size;
        return (char*)ptr + sizeof(size_t);
    }
    return NULL;
}

/* Medium allocation via buddy allocator */
static void* alloc_medium(size_t size) {
    void* ptr = malloc(size + sizeof(size_t));
    if (ptr) {
        *(size_t*)ptr = size;
        return (char*)ptr + sizeof(size_t);
    }
    return NULL;
}

/* Large allocation via mmap */
static void* alloc_large(size_t size) {
    size_t total = size + sizeof(size_t);
    void* ptr = mmap(NULL, total, PROT_READ | PROT_WRITE,
                     MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (ptr == MAP_FAILED) return NULL;
    *(size_t*)ptr = size;
    return (char*)ptr + sizeof(size_t);
}

void* amha_malloc(size_t size) {
    if (size == 0) return NULL;
    
    void* ptr;
    if (size <= AMHA_SMALL_THRESHOLD) {
        ptr = alloc_small(size);
    } else if (size <= AMHA_MEDIUM_THRESHOLD) {
        ptr = alloc_medium(size);
    } else {
        ptr = alloc_large(size);
    }
    
    if (ptr) {
        pthread_mutex_lock(&stats_lock);
        global_stats.alloc_count++;
        global_stats.bytes_allocated += size;
        pthread_mutex_unlock(&stats_lock);
    }
    
    return ptr;
}

void* amha_calloc(size_t nmemb, size_t size) {
    size_t total = nmemb * size;
    void* ptr = amha_malloc(total);
    if (ptr) memset(ptr, 0, total);
    return ptr;
}

void* amha_realloc(void* ptr, size_t size) {
    if (!ptr) return amha_malloc(size);
    if (size == 0) {
        amha_free(ptr);
        return NULL;
    }
    
    size_t old_size = amha_usable_size(ptr);
    if (size <= old_size) return ptr;
    
    void* new_ptr = amha_malloc(size);
    if (new_ptr) {
        memcpy(new_ptr, ptr, old_size);
        amha_free(ptr);
    }
    return new_ptr;
}

void amha_free(void* ptr) {
    if (!ptr) return;
    
    size_t size = amha_usable_size(ptr);
    
    pthread_mutex_lock(&stats_lock);
    global_stats.free_count++;
    global_stats.bytes_freed += size;
    pthread_mutex_unlock(&stats_lock);
    
    if (size <= AMHA_SMALL_THRESHOLD) {
        /* Try to cache in thread-local cache */
        amha_size_class_t cls = get_size_class(size);
        if (tl_cache && tl_cache->cache_count[cls] < 32) {
            tl_cache->cache[cls][tl_cache->cache_count[cls]++] = ptr;
            return;
        }
        free((char*)ptr - sizeof(size_t));
    } else if (size <= AMHA_MEDIUM_THRESHOLD) {
        free((char*)ptr - sizeof(size_t));
    } else {
        munmap((char*)ptr - sizeof(size_t), size + sizeof(size_t));
    }
}

void* amha_aligned_alloc(size_t alignment, size_t size) {
    void* ptr;
    if (posix_memalign(&ptr, alignment, size) == 0) {
        return ptr;
    }
    return NULL;
}

size_t amha_usable_size(void* ptr) {
    if (!ptr) return 0;
    return *((size_t*)ptr - 1);
}

amha_heap_type_t amha_get_heap_type(void* ptr) {
    size_t size = amha_usable_size(ptr);
    if (size <= AMHA_SMALL_THRESHOLD) return AMHA_HEAP_SMALL;
    if (size <= AMHA_MEDIUM_THRESHOLD) return AMHA_HEAP_MEDIUM;
    return AMHA_HEAP_LARGE;
}

void amha_get_stats(amha_stats_t* stats) {
    pthread_mutex_lock(&stats_lock);
    *stats = global_stats;
    pthread_mutex_unlock(&stats_lock);
}

void amha_print_stats(void) {
    amha_stats_t s;
    amha_get_stats(&s);
    
    printf("=== AMHA Statistics ===\n");
    printf("Allocations:   %lu\n", s.alloc_count);
    printf("Frees:         %lu\n", s.free_count);
    printf("Bytes alloc'd: %lu\n", s.bytes_allocated);
    printf("Bytes freed:   %lu\n", s.bytes_freed);
    printf("Cache hits:    %lu\n", s.cache_hits);
    printf("Cache misses:  %lu\n", s.cache_misses);
    printf("Hit rate:      %.1f%%\n", 
           s.cache_hits + s.cache_misses > 0 
           ? 100.0 * s.cache_hits / (s.cache_hits + s.cache_misses) 
           : 0.0);
}
