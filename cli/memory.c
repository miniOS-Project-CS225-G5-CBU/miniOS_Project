#include "memory.h"
#include "file_log.h"
#include "menus.h"

/* ============================================================
 * GLOBAL VARIABLES
 * ============================================================ */

MemoryBlock *memory_list = NULL;           /* Head of memory block linked list */
allocStrategies current_strategy = FIRST_FIT;  /* Current allocation strategy */
uint8_t system_ram[MAX_RAM_SIZE];          /* Simulated RAM (2 MB) */
PageTable page_tables[MAX_PROCESSES];      /* Page tables for all processes */

/* ============================================================
 * ALLOCATION STRATEGIES
 * ============================================================ */

/* Find the smallest block that fits the request */
int best_fit(int size) {
    MemoryBlock *current = memory_list;
    MemoryBlock *best = NULL;
    int min_size = INT_MAX;

    /* Search for smallest block that fits */
    while (current != NULL) {
        if (current->is_free && current->size >= size) {
            if (current->size < min_size) {
                min_size = current->size;
                best = current;
            }
        }
        current = current->next;
    }

    if (best != NULL) {
        return best->start_addr;
    }
    return -1;
}

/* Find the first block that fits the request */
int first_fit(int size) {
    MemoryBlock *current = memory_list;
    
    /* Search for first block that fits */
    while (current != NULL) {
        if (current->is_free && current->size >= size) {
            return current->start_addr;
        }
        current = current->next;
    }
    return -1;
}

/* ============================================================
 * MEMORY ALLOCATION
 * ============================================================ */

/* Allocate memory for a process using current strategy */
int alloc_memory(int pid, int size) {
    int address = -1;

    /* Use selected strategy to find block */
    if (current_strategy == FIRST_FIT) {
        address = first_fit(size);
    } else if (current_strategy == BEST_FIT) {
        address = best_fit(size);
    }

    if (address != -1) {
        /* Find the block and mark it as allocated */
        MemoryBlock *current = memory_list;
        while (current != NULL) {
            if (current->start_addr == address) {
                current->is_free = 0;
                current->pid = pid;
                current->allocated_size = size;  /* Store for fragmentation calc */
                
                printf(GRN"Memory allocated: %d KB to PID %d at address %d\n"RST, size, pid, address);
                char log_msg[128];
                sprintf(log_msg, "Allocated %d KB to PID %d at address %d", size, pid, address);
                log_event(log_msg);
                return address;
            }
            current = current->next;
        }
    }

    printf(RED"Allocation failed: No suitable block found\n"RST);
    char log_msg[100];
    sprintf(log_msg, "Allocation Failed | PID: %d | Reason: No suitable block found", pid);
    log_event(log_msg);
    return -1;
}

/* Set the memory allocation strategy */
void set_algorithm(allocStrategies choice) {
    char log_msg[128];
    current_strategy = choice;
    
    if (choice == FIRST_FIT) {
        printf(GRN"Memory allocation strategy set to First Fit\n"RST);
        sprintf(log_msg, "Memory allocation strategy set to First Fit");
    } else if (choice == BEST_FIT) {
        printf(GRN"Memory allocation strategy set to Best Fit\n"RST);
        sprintf(log_msg, "Memory allocation strategy set to Best Fit");
    }
    
    log_event(log_msg);
    PAUSE_SCREEN();
    CLEAR_SCREEN();
}

/* ============================================================
 * MEMORY INITIALIZATION
 * ============================================================ */

/* Initialize memory with fixed partition sizes */
void init_memory() {
    char msg[64];
    sprintf(msg, "Initializing memory manager with %d fixed partitions", MAX_BLOCKS);
    log_event(msg);

    /* Clean up existing list if re-initializing */
    if (memory_list != NULL) {
        MemoryBlock *current = memory_list;
        while (current != NULL) {
            MemoryBlock *temp = current;
            current = current->next;
            free(temp);
        }
        memory_list = NULL;
    }

    /* Partition sizes (KB) - symmetric distribution */
    int sizes[MAX_BLOCKS] = {
        1, 2, 4, 8, 16, 32, 64, 128, 256, 512,  /* Growing */
        512, 256, 128, 64, 32, 16, 8, 4, 2, 1    /* Shrinking */
    };
    
    int current_addr = 0;
    MemoryBlock *last = NULL;

    /* Create linked list of memory blocks */
    for (int i = 0; i < MAX_BLOCKS; i++) {
        MemoryBlock *new_node = (MemoryBlock *)malloc(sizeof(MemoryBlock));
        if (!new_node) return;

        new_node->block_id = i + 1;
        new_node->size = sizes[i];
        new_node->start_addr = current_addr;
        new_node->is_free = 1;           /* Initially all blocks are free */
        new_node->pid = -1;
        new_node->allocated_size = 0;
        new_node->next = NULL;

        if (memory_list == NULL) {
            memory_list = new_node;
        } else {
            last->next = new_node;
        }

        last = new_node;
        current_addr += sizes[i];        /* Move to next address */
    }
}

/* ============================================================
 * MEMORY FREEING
 * ============================================================ */

/* Internal function to free memory (silent mode option) */
void free_memory_internal(int pid, int silent) {
    MemoryBlock *current = memory_list;
    char log_msg[128];

    /* Find and free all blocks belonging to this PID */
    while (current != NULL) {
        if (!current->is_free && current->pid == pid) {
            current->is_free = 1;
            current->pid = -1;
            
            if (!silent) {
                printf(GRN"Memory freed for PID %d (%d KB)\n"RST, pid, current->size);
                sprintf(log_msg, "Memory freed for PID %d (%d KB)", pid, current->size);
                log_event(log_msg);
            }

            /* Clear page table for this PID */
            for (int i = 0; i < MAX_PROCESSES; i++) {
                if (page_tables[i].pid == pid) {
                    page_tables[i].pid = -1;
                    for (int j = 0; j < MAX_PAGES; j++) {
                        page_tables[i].pages[j].valid = 0;
                        page_tables[i].pages[j].frame_number = -1;
                    }
                    break;
                }
            }

            if (!silent) {
                PAUSE_SCREEN();
                CLEAR_SCREEN();
            }
            return;
        }
        current = current->next;
    }
    
    /* PID not found */
    printf(RED"Failed to free memory: PID %d not found\n"RST, pid);
    sprintf(log_msg, "Failed to free memory | PID: %d | Reason: PID not found", pid);
    log_event(log_msg);
    
    if (!silent) {
        PAUSE_SCREEN();
        CLEAR_SCREEN();
    }
}

/* Free memory with console output */
void free_memory(int pid) {
    free_memory_internal(pid, 0);
}

/* Free memory silently (no output, used by scheduler) */
void free_memory_silent(int pid) {
    free_memory_internal(pid, 1);
}

/* ============================================================
 * MEMORY MAP DISPLAY
 * ============================================================ */

/* Display all memory blocks and their status */
void display_memory_map() {
    printf("\n--- Memory Status (Total: %d MB) ---\n", ((MAX_RAM_SIZE/1024)/1024));
    printf("Status\tSize (KB)\tAddr\tPID\n");
    
    MemoryBlock *current = memory_list;
    int free_mem = 0;

    while (current != NULL) {
        printf("%s\t%d\t\t%d\t%d\n", 
               current->is_free ? "FREE" : "USED", 
               current->size, 
               current->start_addr, 
               current->is_free ? -1 : current->pid);
        
        if (current->is_free) {
            free_mem += current->size;
        }
        current = current->next;
    }
    
    printf("Total Free Memory: %d KB\n", free_mem);
    printf("------------------------------------\n");
}

/* ============================================================
 * PAGING SYSTEM
 * ============================================================ */

/* Initialize all page tables (clear them) */
void init_paging() {
    log_event("Initializing paging system: clearing all page tables");
    
    for (int i = 0; i < MAX_PROCESSES; i++) {
        page_tables[i].pid = -1;  /* -1 indicates empty slot */
        for (int j = 0; j < MAX_PAGES; j++) {
            page_tables[i].pages[j].valid = 0;
            page_tables[i].pages[j].frame_number = -1;
        }
    }
}

/* Initialize page table for a specific process */
void init_page_table(int pid) {
    /* Find empty page table slot */
    int pt_idx = -1;
    for (int i = 0; i < MAX_PROCESSES; i++) {
        if (page_tables[i].pid == -1) {
            pt_idx = i;
            page_tables[i].pid = pid;
            break;
        }
    }

    if (pt_idx == -1) return;  /* No free page table slots */

    /* Map memory blocks to pages */
    MemoryBlock *current = memory_list;
    int page_count = 0;

    while (current != NULL) {
        if (!current->is_free && current->pid == pid) {
            /* Map this partition to next available virtual page */
            page_tables[pt_idx].pages[page_count].valid = 1;
            page_tables[pt_idx].pages[page_count].frame_number = current->block_id;
            page_count++;
        }
        current = current->next;
    }
    
    char msg[128];
    sprintf(msg, "Page table initialized for PID %d with %d pages", pid, page_count);
    log_event(msg);
}

/* Translate virtual address to physical address using page table */
int translate_addr(int pid, int virtual_addr) {
    /* Find page table for this PID */
    int pt_idx = -1;
    for (int i = 0; i < MAX_PROCESSES; i++) {
        if (page_tables[i].pid == pid) {
            pt_idx = i;
            break;
        }
    }

    if (pt_idx == -1) {
        printf(RED "Error: No Page Table for PID %d\n" RST, pid);
        return -1;
    }

    /* Calculate page number and offset within page */
    int virtual_page = virtual_addr / PAGE_SIZE;
    int offset = virtual_addr % PAGE_SIZE;

    /* Check if page is valid (page fault if not) */
    if (!page_tables[pt_idx].pages[virtual_page].valid) {
        printf(RED"Error: Page fault - virtual page %d not valid\n"RST, virtual_page);
        char log_msg[100];
        sprintf(log_msg, "Page Fault: PID %d, Virtual Page %d", pid, virtual_page);
        log_event(log_msg);
        return -1;
    }

    /* Get physical frame number from page table */
    int target_block_id = page_tables[pt_idx].pages[virtual_page].frame_number;

    /* Find physical address from block ID */
    MemoryBlock *current = memory_list;
    while (current != NULL) {
        if (current->block_id == target_block_id) {
            int phys_addr = current->start_addr + offset;
            char log_msg[100];
            sprintf(log_msg, "Translate: PID %d, VA %d -> PA %d", pid, virtual_addr, phys_addr);
            log_event(log_msg);
            return phys_addr;
        }
        current = current->next;
    }

    return -1;  /* Block not found */
}

/* ============================================================
 * MEMORY STATISTICS
 * ============================================================ */

/* Calculate total internal fragmentation */
float calc_fragmentation() {
    int total_wasted = 0;
    MemoryBlock *current = memory_list;

    while (current != NULL) {
        if (!current->is_free) {
            /* Wasted = block capacity - actual space used */
            int wasted = current->size - current->allocated_size;
            total_wasted += wasted;
        }
        current = current->next;
    }

    printf("Total Internal Fragmentation: %d KB\n", total_wasted);
    return (float)total_wasted;
}

/* Display detailed memory usage statistics */
void get_usage_stats() {
    int total_capacity_used = 0;  /* Total size of allocated blocks */
    int total_actual_used = 0;    /* Sum of actual process sizes */
    int total_free = 0;           /* Total free space */
    int num_processes = 0;        /* Number of active processes */

    MemoryBlock *current = memory_list;

    while (current != NULL) {
        if (current->is_free) {
            total_free += current->size;
        } else {
            total_capacity_used += current->size;
            total_actual_used += current->allocated_size;  /* Real usage */
            num_processes++;
        }
        current = current->next;
    }

    /* Fragmentation = capacity - actual usage */
    int internal_frag = total_capacity_used - total_actual_used;
    float frag_percent = (total_capacity_used > 0) ? 
                         ((float)internal_frag / total_capacity_used) * 100 : 0;

    printf("\n--- Memory Usage Statistics ---\n");
    printf("Total RAM:   %d MB\n", ((MAX_RAM_SIZE/1024)/1024));
    printf("Actual Used: %.2f MB (Process payloads)\n", (float)total_actual_used/1024);
    printf("Wasted:      %.2f MB (Internal Fragmentation)\n", (float)internal_frag/1024);
    printf("Free Space:  %.2f MB (Unallocated blocks)\n", (float)total_free/1024);
    printf("Active Processes: %d\n", num_processes);
    printf("Fragmentation Rate: %.2f%%\n", frag_percent);
    printf("-------------------------------\n");
}