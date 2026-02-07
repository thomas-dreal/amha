/**
 * AMHA Example - Basic Usage
 */

#include <stdio.h>
#include <string.h>
#include "amha.h"

int main() {
    printf("AMHA - Adaptive Multi-Heap Architecture Demo\n");
    printf("=============================================\n\n");
    
    /* Initialize AMHA */
    amha_init();
    amha_thread_init();
    
    /* Small allocations */
    printf("Testing small allocations (≤256 bytes)...\n");
    void* small[100];
    for (int i = 0; i < 100; i++) {
        small[i] = amha_malloc(64);
        memset(small[i], 'A', 64);
    }
    printf("  Allocated 100 x 64 bytes\n");
    
    /* Medium allocations */
    printf("\nTesting medium allocations (256B - 64KB)...\n");
    void* medium[10];
    for (int i = 0; i < 10; i++) {
        medium[i] = amha_malloc(4096);
        memset(medium[i], 'B', 4096);
    }
    printf("  Allocated 10 x 4KB\n");
    
    /* Large allocations */
    printf("\nTesting large allocations (>64KB)...\n");
    void* large = amha_malloc(1024 * 1024);  /* 1 MB */
    memset(large, 'C', 1024 * 1024);
    printf("  Allocated 1 x 1MB\n");
    
    /* Free everything */
    printf("\nFreeing allocations...\n");
    for (int i = 0; i < 100; i++) amha_free(small[i]);
    for (int i = 0; i < 10; i++) amha_free(medium[i]);
    amha_free(large);
    
    /* Print statistics */
    printf("\n");
    amha_print_stats();
    
    /* Cleanup */
    amha_thread_cleanup();
    amha_destroy();
    
    printf("\nDone!\n");
    return 0;
}
