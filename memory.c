#include "memory.h"
#include "file_log.h"
#include "menus.h"
#include "process.h"

MemoryBlock *memory_list = NULL;
allocStrategies current_strategy = FIRST_FIT;
uint8_t system_ram[MAX_RAM_SIZE];

int best_fit(int size_bytes){
    MemoryBlock *current = memory_list;
    MemoryBlock *best = NULL;
    int min_size = INT_MAX;

    while(current != NULL){
        if (current->is_free && current->size >= size_bytes){
            if (current->size < min_size){
                min_size = current->size;
                best = current;
            }
        }
        current = current->next;
    }

    if (best != NULL){
        return best->start_addr;
    }
    return -1;
}

int first_fit(int size_bytes){
    MemoryBlock *current = memory_list;
    while(current != NULL){
        if (current->is_free && current->size >= size_bytes){
            return current->start_addr;
        }
        current = current->next;
    }
    return -1;
}

int alloc_memory(int pid, int size_kb) {
    int size_bytes = size_kb * 1024;
    int address = -1;

    if (current_strategy == FIRST_FIT) {
        address = first_fit(size_bytes);
    } else if (current_strategy == BEST_FIT) {
        address = best_fit(size_bytes);
    }

    if (address != -1) {
        MemoryBlock *current = memory_list;
        while (current != NULL) {
            if (current->start_addr == address) {
                current->pid = pid;
                current->allocated_size = size_bytes;
                current->is_free = 0;

                memset(system_ram + address, 'A' + (pid % 26), size_bytes);
                system_ram[address] = (pid >> 8) & 0xFF;
                system_ram[address + 1] = pid & 0xFF;

                printf(GRN"Memory allocated: %d KB to PID %d at byte address %d\n"RST, size_kb, pid, address);
                char log_msg[128];
                snprintf(log_msg, sizeof(log_msg), "Allocated %d KB to PID %d at addr %d", size_kb, pid, address);
                log_event(log_msg);
                return address;
            }
            current = current->next;
        }
    }

    error_output("Allocation failed: No suitable block found\n");
    log_event("Allocation failed: No suitable block found");
    return -1;
}

void set_algorithm(allocStrategies choice){
    char log_msg[128];
    current_strategy = choice;
    if (choice == FIRST_FIT) {
        printf(GRN"Memory allocation strategy set to First Fit\n"RST);
        snprintf(log_msg, sizeof(log_msg), "Memory allocation strategy set to First Fit");
    } else if (choice == BEST_FIT) {
        printf(GRN"Memory allocation strategy set to Best Fit\n"RST);
        snprintf(log_msg, sizeof(log_msg), "Memory allocation strategy set to Best Fit");
    }
    log_event(log_msg);
    PAUSE_SCREEN();
    CLEAR_SCREEN();
}

void init_memory() {
    char msg[64];
    snprintf(msg, sizeof(msg), "Initializing memory manager with %d fixed partitions", MAX_BLOCKS);
    log_event(msg);

    memset(system_ram, 0, MAX_RAM_SIZE);

    if (memory_list != NULL) {
        MemoryBlock *current = memory_list;
        while (current != NULL) {
            MemoryBlock *temp = current;
            current = current->next;
            free(temp);
        }
        memory_list = NULL;
    }

    int sizes_kb[MAX_BLOCKS] = {1, 2, 4, 8, 16, 32, 64, 128, 256, 512, 512, 256, 128, 64, 32, 16, 8, 4, 2, 1};
    int current_addr = 0;
    MemoryBlock *last = NULL;

    for (int i = 0; i < MAX_BLOCKS; i++) {
        MemoryBlock *new_node = (MemoryBlock *)malloc(sizeof(MemoryBlock));
        if (!new_node) return;

        new_node->block_id = i + 1;
        new_node->size = sizes_kb[i] * 1024;
        new_node->start_addr = current_addr;
        new_node->is_free = 1;
        new_node->pid = -1;
        new_node->allocated_size = 0;
        new_node->next = NULL;

        if (memory_list == NULL) memory_list = new_node;
        else last->next = new_node;

        last = new_node;
        current_addr += sizes_kb[i] * 1024;
    }
}

void free_memory_internal(int pid, int silent) {
    MemoryBlock *current = memory_list;
    char log_msg[128];
    int freed_any = 0;

    while(current != NULL){
        if(!current->is_free && current->pid == pid){
            memset(system_ram + current->start_addr, 0, current->size);
            current->is_free = 1;
            current->pid = -1;
            current->allocated_size = 0;

            int size_kb = current->size / 1024;
            printf(GRN"Memory freed for PID %d (%d KB)\n"RST, pid, size_kb);
            snprintf(log_msg, sizeof(log_msg), "Memory freed for PID %d (%d KB)", pid, size_kb);
            log_event(log_msg);
            freed_any = 1;
        }
        current = current->next;
    }

    if (freed_any) {
        int idx = find_process_by_pid(pid);
        if (idx != -1 && process_table[idx].state != TERMINATED) {
            change_state(pid, NEW);
        }
        if (!silent) {
            PAUSE_SCREEN();
            CLEAR_SCREEN();
        }
    } else {
        error_output("Failed to free memory: PID %d not found\n", pid);
        snprintf(log_msg, sizeof(log_msg), "Failed to free memory: PID %d not found", pid);
        log_event(log_msg);
        if (!silent) {
            PAUSE_SCREEN();
            CLEAR_SCREEN();
        }
    }
}

void free_memory(int pid) {
    free_memory_internal(pid, 0);
}

void free_memory_silent(int pid) {
    free_memory_internal(pid, 1);
}

void display_memory_map(){
    printf("\n--- Memory Status (Total: %d MB) ---\n", ((MAX_RAM_SIZE/1024)/1024));
    printf("Status\tSize (KB)\tAddr (bytes)\tPID\n");
    MemoryBlock *current = memory_list;
    int free_mem = 0;

    while(current != NULL){
        int size_kb = current->size / 1024;
        printf("%s\t%d\t\t%d\t%d\n", current->is_free? "FREE" : "USED", size_kb, current->start_addr, current->is_free? -1: current->pid);
        if(current->is_free){
            free_mem += current->size;
        }
        current = current->next;
    }
    printf("Total Free Memory: %d KB\n", free_mem / 1024);
    printf("------------------------------------\n");
}

void init_paging() {
    log_event("Paging system initialized (direct-mapped partition model)");
}

int translate_addr(int pid, int virtual_addr) {
    char log_msg[128];

    MemoryBlock *current = memory_list;
    while (current != NULL) {
        if (!current->is_free && current->pid == pid) {
            if (virtual_addr >= 0 && virtual_addr < current->size) {
                int phys_addr = current->start_addr + virtual_addr;
                snprintf(log_msg, sizeof(log_msg), "Translate: PID %d, VA %d -> PA %d (block %d, size %d bytes)",
                        pid, virtual_addr, phys_addr, current->block_id, current->size);
                log_event(log_msg);
                return phys_addr;
            }
            error_output("Error: Virtual address %d out of bounds for PID %d (block size %d bytes)\n",
                         virtual_addr, pid, current->size);
            snprintf(log_msg, sizeof(log_msg), "Address fault: PID %d, VA %d exceeds block size %d",
                    pid, virtual_addr, current->size);
            log_event(log_msg);
            return -1;
        }
        current = current->next;
    }

    error_output("Error: No memory block found for PID %d\n", pid);
    snprintf(log_msg, sizeof(log_msg), "Translate failed: No memory for PID %d", pid);
    log_event(log_msg);
    return -1;
}

float calc_fragmentation() {
    int total_wasted = 0;
    MemoryBlock *current = memory_list;

    while (current != NULL) {
        if (!current->is_free) {
            int wasted = current->size - current->allocated_size;
            total_wasted += wasted;
        }
        current = current->next;
    }

    printf("Total Internal Fragmentation: %d KB\n", total_wasted / 1024);
    return (float)total_wasted;
}

MemoryUsageStats get_usage_stats() {
    MemoryUsageStats stats = {0, 0, 0, 0, 0};
    int total_capacity_used = 0;

    MemoryBlock *current = memory_list;

    while (current != NULL) {
        if (current->is_free) {
            stats.total_free += current->size;
        } else {
            total_capacity_used += current->size;
            stats.total_actual_used += current->allocated_size;
            stats.num_processes++;
        }
        current = current->next;
    }

    stats.internal_frag = (float)(total_capacity_used - stats.total_actual_used);
    float total_used = stats.total_actual_used + stats.internal_frag;
    stats.frag_percent = (total_used > 0) ? (stats.internal_frag / total_used) * 100 : 0;

    return stats;
}

void display_usage_stats() {
    MemoryUsageStats stats = get_usage_stats();

    printf("\n--- Memory Usage Statistics ---\n");
    printf("Total RAM:   %d MB\n", ((MAX_RAM_SIZE/1024)/1024));
    printf("Actual Used: %.2f MB (Process payloads)\n", (float)stats.total_actual_used / (1024 * 1024));
    printf("Wasted:      %.2f MB (Internal Fragmentation)\n", stats.internal_frag / (1024 * 1024));
    printf("Free Space:  %.2f MB (Unallocated blocks)\n", (float)stats.total_free / (1024 * 1024));
    printf("Active Processes: %d\n", stats.num_processes);
    printf("Fragmentation Rate: %.2f%%\n", stats.frag_percent);
    printf("-------------------------------\n");
}
