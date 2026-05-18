#include "memory.h"
#include "file_log.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

MemoryBlock *memory_list = NULL;
allocStrategies current_strategy = FIRST_FIT;
uint8_t system_ram[MAX_RAM_SIZE];
PageTable page_tables[MAX_PROCESSES];

static void (*output_callback)(const char*) = NULL;

void set_memory_output_callback(void (*callback)(const char*)) {
    output_callback = callback;
}

static void output(const char* msg) {
    if (output_callback) {
        output_callback(msg);
    } else {
        printf("%s", msg);
    }
}

int best_fit(int size) {
    MemoryBlock *current = memory_list;
    MemoryBlock *best = NULL;
    int min_size = INT_MAX;
    while (current != NULL) {
        if (current->is_free && current->size >= size && current->size < min_size) {
            min_size = current->size;
            best = current;
        }
        current = current->next;
    }
    return best ? best->start_addr : -1;
}

int first_fit(int size) {
    MemoryBlock *current = memory_list;
    while (current != NULL) {
        if (current->is_free && current->size >= size) return current->start_addr;
        current = current->next;
    }
    return -1;
}

int alloc_memory(int pid, int size) {
    int address = (current_strategy == FIRST_FIT) ? first_fit(size) : best_fit(size);
    if (address != -1) {
        MemoryBlock *current = memory_list;
        while (current != NULL) {
            if (current->start_addr == address) {
                current->is_free = 0;
                current->pid = pid;
                current->allocated_size = size;
                char msg[100];
                sprintf(msg, "Allocated %d KB to PID %d at address %d\n", size, pid, address);
                output(msg);
                log_event(msg);
                return address;
            }
            current = current->next;
        }
    }
    char msg[100];
    sprintf(msg, "Allocation failed for PID %d: No suitable block\n", pid);
    output(msg);
    log_event(msg);
    return -1;
}

void set_algorithm(allocStrategies choice) {
    current_strategy = choice;
    char msg[100];
    sprintf(msg, "Memory strategy set to %s\n", choice == FIRST_FIT ? "First Fit" : "Best Fit");
    output(msg);
    log_event(msg);
}

void init_memory() {
    char msg[64];
    sprintf(msg, "Initializing memory manager with %d fixed partitions", MAX_BLOCKS);
    log_event(msg);

    if (memory_list != NULL) {
        MemoryBlock *current = memory_list;
        while (current != NULL) {
            MemoryBlock *temp = current;
            current = current->next;
            free(temp);
        }
        memory_list = NULL;
    }

    int sizes[MAX_BLOCKS] = {1, 2, 4, 8, 16, 32, 64, 128, 256, 512, 512, 256, 128, 64, 32, 16, 8, 4, 2, 1};
    int current_addr = 0;
    MemoryBlock *last = NULL;

    for (int i = 0; i < MAX_BLOCKS; i++) {
        MemoryBlock *new_node = (MemoryBlock *)malloc(sizeof(MemoryBlock));
        if (!new_node) return;

        new_node->block_id = i + 1;
        new_node->size = sizes[i];
        new_node->start_addr = current_addr;
        new_node->is_free = 1;
        new_node->pid = -1;
        new_node->allocated_size = 0;
        new_node->next = NULL;

        if (memory_list == NULL) memory_list = new_node;
        else last->next = new_node;

        last = new_node;
        current_addr += sizes[i];
    }
}

void free_memory_internal(int pid, int silent) {
    MemoryBlock *current = memory_list;
    while (current != NULL) {
        if (!current->is_free && current->pid == pid) {
            current->is_free = 1;
            current->pid = -1;
            if (!silent) {
                char msg[100];
                sprintf(msg, "Memory freed for PID %d (%d KB)\n", pid, current->size);
                output(msg);
                log_event(msg);
            }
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
            return;
        }
        current = current->next;
    }
    if (!silent) {
        char msg[100];
        sprintf(msg, "Failed to free memory: PID %d not found\n", pid);
        output(msg);
        log_event(msg);
    }
}

void free_memory(int pid) { free_memory_internal(pid, 0); }
void free_memory_silent(int pid) { free_memory_internal(pid, 1); }

void display_memory_map() {
    output("\n=== MEMORY MAP ===\n\n");
    output("Status  Size(KB)  Address  PID\n");
    output("--------------------------------\n");
    MemoryBlock *current = memory_list;
    int free_mem = 0;
    while (current != NULL) {
        char line[100];
        sprintf(line, "%-7s %-9d %-8d %d\n", 
            current->is_free ? "FREE" : "USED", 
            current->size, current->start_addr, 
            current->is_free ? -1 : current->pid);
        output(line);
        if (current->is_free) free_mem += current->size;
        current = current->next;
    }
    output("--------------------------------\n");
    char line[100];
    sprintf(line, "Total Free: %d KB | Total Used: %d KB\n", free_mem, (2*1024) - free_mem);
    output(line);
}

void init_paging() {
    log_event("Paging system initialized");
    for (int i = 0; i < MAX_PROCESSES; i++) {
        page_tables[i].pid = -1;
        for (int j = 0; j < MAX_PAGES; j++) {
            page_tables[i].pages[j].valid = 0;
            page_tables[i].pages[j].frame_number = -1;
        }
    }
}

void init_page_table(int pid) {
    int pt_idx = -1;
    for (int i = 0; i < MAX_PROCESSES; i++) {
        if (page_tables[i].pid == -1) {
            pt_idx = i;
            page_tables[i].pid = pid;
            break;
        }
    }
    if (pt_idx == -1) return;
    MemoryBlock *current = memory_list;
    int page_count = 0;
    while (current != NULL) {
        if (!current->is_free && current->pid == pid) {
            page_tables[pt_idx].pages[page_count].valid = 1;
            page_tables[pt_idx].pages[page_count].frame_number = current->block_id;
            page_count++;
        }
        current = current->next;
    }
    char msg[100];
    sprintf(msg, "Page table initialized for PID %d\n", pid);
    output(msg);
    log_event(msg);
}

int translate_addr(int pid, int virtual_addr) {
    int pt_idx = -1;
    for (int i = 0; i < MAX_PROCESSES; i++) {
        if (page_tables[i].pid == pid) { pt_idx = i; break; }
    }
    if (pt_idx == -1) return -1;
    int virtual_page = virtual_addr / PAGE_SIZE;
    int offset = virtual_addr % PAGE_SIZE;
    if (!page_tables[pt_idx].pages[virtual_page].valid) return -1;
    int target_block_id = page_tables[pt_idx].pages[virtual_page].frame_number;
    MemoryBlock *current = memory_list;
    while (current != NULL) {
        if (current->block_id == target_block_id) return current->start_addr + offset;
        current = current->next;
    }
    return -1;
}

float calc_fragmentation() {
    int total_wasted = 0;
    MemoryBlock *current = memory_list;
    while (current != NULL) {
        if (!current->is_free) total_wasted += current->size - current->allocated_size;
        current = current->next;
    }
    char msg[100];
    sprintf(msg, "Total fragmentation: %d KB\n", total_wasted);
    output(msg);
    return (float)total_wasted;
}

void get_usage_stats() {
    int total_capacity_used = 0, total_actual_used = 0, total_free = 0, num_processes = 0;
    MemoryBlock *current = memory_list;
    while (current != NULL) {
        if (current->is_free) total_free += current->size;
        else {
            total_capacity_used += current->size;
            total_actual_used += current->allocated_size;
            num_processes++;
        }
        current = current->next;
    }
    int internal_frag = total_capacity_used - total_actual_used;
    float frag_percent = (total_capacity_used > 0) ? ((float)internal_frag / total_capacity_used) * 100 : 0;
    
    char msg[200];
    output("\n=== MEMORY STATISTICS ===\n");
    sprintf(msg, "Total RAM: 2 MB\n");
    output(msg);
    sprintf(msg, "Actual Used: %.2f MB\n", (float)total_actual_used/1024);
    output(msg);
    sprintf(msg, "Fragmentation: %.2f MB\n", (float)internal_frag/1024);
    output(msg);
    sprintf(msg, "Free Space: %.2f MB\n", (float)total_free/1024);
    output(msg);
    sprintf(msg, "Active Processes: %d\n", num_processes);
    output(msg);
    sprintf(msg, "Fragmentation Rate: %.2f%%\n", frag_percent);
    output(msg);
}