#include <stdio.h>
#include <string.h>
#include "memory_demo.h"
#include "file_log.h"
#include "process.h"

// Global memory pool
MemoryBlock memory_pool[MAX_BLOCKS];

// ============================================================
// INIT MEMORY
// Sets up memory pool with fixed block sizes at program start
// ============================================================
void init_memory() {
    int sizes[MAX_BLOCKS] = {64, 128, 64, 256, 128, 192, 128, 64};

    for (int i = 0; i < MAX_BLOCKS; i++) {
        memory_pool[i].block_id     = i + 1;
        memory_pool[i].size         = sizes[i];
        memory_pool[i].is_allocated = 0;
        memory_pool[i].assigned_pid = -1;
    }

    log_event("Memory Management module initialized | 8 blocks | Total: 1024 KB");
    printf("Memory pool initialized with %d blocks.\n", MAX_BLOCKS);
}

// ============================================================
// ALLOCATE FIRST FIT
// Scans from block 0, assigns the FIRST block big enough
// ============================================================
void allocate_first_fit(int pid, int memory_required) {
    for (int i = 0; i < MAX_BLOCKS; i++) {
        if (memory_pool[i].is_allocated == 0 &&
            memory_pool[i].size >= memory_required) {

            memory_pool[i].is_allocated = 1;
            memory_pool[i].assigned_pid = pid;

            char log_msg[150];
            sprintf(log_msg,
                    "First Fit | PID: %d | Block: %d | Block Size: %d KB | Required: %d KB",
                    pid,
                    memory_pool[i].block_id,
                    memory_pool[i].size,
                    memory_required);
            log_event(log_msg);

            printf("First Fit: PID %d assigned Block %d (%d KB).\n",
                   pid, memory_pool[i].block_id, memory_pool[i].size);
            system("pause");
            
            return;
        }
    }

    // no block found
    char log_msg[100];
    sprintf(log_msg, "First Fit failed | PID: %d | Required: %d KB | No block available",
            pid, memory_required);
    log_event(log_msg);

    printf("First Fit: No available block for PID %d (required %d KB).\n",
           pid, memory_required);
    
    system("pause");
}

// ============================================================
// ALLOCATE BEST FIT
// Scans ALL blocks, assigns the SMALLEST block that still fits
// ============================================================
void allocate_best_fit(int pid, int memory_required) {
    system("cls");
    int best_index = -1;
    int best_size  = 999999;  // start with a very large number

    // scan all blocks to find the best fit
    for (int i = 0; i < MAX_BLOCKS; i++) {
        if (memory_pool[i].is_allocated == 0 &&
            memory_pool[i].size >= memory_required) {

            // is this block smaller than our current best?
            if (memory_pool[i].size < best_size) {
                best_size  = memory_pool[i].size;
                best_index = i;
            }
        }
    }

    if (best_index != -1) {
        memory_pool[best_index].is_allocated = 1;
        memory_pool[best_index].assigned_pid = pid;

        char log_msg[150];
        sprintf(log_msg,
                "Best Fit | PID: %d | Block: %d | Block Size: %d KB | Required: %d KB",
                pid,
                memory_pool[best_index].block_id,
                memory_pool[best_index].size,
                memory_required);
        log_event(log_msg);

        printf("Best Fit: PID %d assigned Block %d (%d KB).\n",
               pid, memory_pool[best_index].block_id, memory_pool[best_index].size);
        system("pause");
        return;
    }

    // no block found
    char log_msg[100];
    sprintf(log_msg, "Best Fit failed | PID: %d | Required: %d KB | No block available",
            pid, memory_required);
    log_event(log_msg);

    printf("Best Fit: No available block for PID %d (required %d KB).\n",
           pid, memory_required);

    system("pause");
}

// ============================================================
// DEALLOCATE MEMORY
// Frees the memory block assigned to the given PID
// ============================================================
void deallocate_memory(int pid) {
    system("cls");
    for (int i = 0; i < MAX_BLOCKS; i++) {
        if (memory_pool[i].assigned_pid == pid) {

            char log_msg[150];
            sprintf(log_msg,
                    "Memory freed | PID: %d | Block: %d | Block Size: %d KB",
                    pid,
                    memory_pool[i].block_id,
                    memory_pool[i].size);
            log_event(log_msg);

            memory_pool[i].is_allocated = 0;
            memory_pool[i].assigned_pid = -1;

            printf("Memory freed: Block %d (%d KB) released from PID %d.\n",
                   memory_pool[i].block_id, memory_pool[i].size, pid);
            system("pause");
            return;
        }
    }

    // no block found for this PID
    char log_msg[100];
    sprintf(log_msg, "Memory free failed | PID: %d | Reason: No block assigned to this process", pid);
    log_event(log_msg);

    printf("Memory: No block assigned to PID %d.\n", pid);
    system("pause");
}

// ============================================================
// DISPLAY MEMORY MAP
// Prints a visual map of all memory blocks and their status
// ============================================================
void display_memory_map() {
    system("cls");
    int total_used       = 0;
    int total_free       = 0;
    int fragmented_blocks = 0;  // free blocks too small to be useful (< 75 KB)

    printf("\n====================== MEMORY MAP ======================\n");
    printf("%-10s %-12s %-15s %-12s\n",
           "Block ID", "Size (KB)", "Status", "Assigned PID");
    printf("--------------------------------------------------------\n");

    for (int i = 0; i < MAX_BLOCKS; i++) {
        char status[15];
        char pid_display[10];

        if (memory_pool[i].is_allocated == 1) {
            strcpy(status, "Allocated");
            sprintf(pid_display, "%d", memory_pool[i].assigned_pid);
            total_used += memory_pool[i].size;
        } else {
            strcpy(status, "Free");
            strcpy(pid_display, "---");
            total_free += memory_pool[i].size;

            // count small free blocks as fragmentation
            if (memory_pool[i].size < 75) {
                fragmented_blocks++;
            }
        }

        printf("%-10d %-12d %-15s %-12s\n",
               memory_pool[i].block_id,
               memory_pool[i].size,
               status,
               pid_display);
    }

    printf("--------------------------------------------------------\n");
    printf("Total Memory Used : %d KB\n", total_used);
    printf("Total Memory Free : %d KB\n", total_free);
    printf("Total Memory      : %d KB\n", total_used + total_free);

    // fragmentation warning
    if (fragmented_blocks > 2) {
        printf("\n Warning: %d small free blocks detected — memory fragmentation is high.\n",
               fragmented_blocks);
    } else {
        printf("\nFragmentation: Low (%d small free blocks).\n", fragmented_blocks);
    }

    printf("=========================================================\n");
    system("pause");
}