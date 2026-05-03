#include "memory.h"
#include "file_log.h"

MemoryBlock *memory_list = NULL;
allocStrategies current_strategy = FIRST_FIT;
uint8_t system_ram[MAX_RAM_SIZE];
PageTable page_tables[MAX_PROCESSES];

int alloc_memory(int pid, int size){
    MemoryBlock *current = memory_list;
    MemoryBlock *selected = NULL;
    char log_msg[128];

    if (current_strategy == FIRST_FIT) {
        while(current != NULL){
            if (current->is_free && current->size >= size){
                selected = current;
                break;
            }
            current = current->next;
        }
    } else if (current_strategy == BEST_FIT) {
        int min_size = INT_MAX;
        while(current != NULL){
            if (current->is_free && current->size >= size){
                if (current->size < min_size){
                    min_size = current->size;
                    selected = current;
                }
            }
            current = current->next;
        }
    } else if (current_strategy == WORST_FIT) {
        int max_size = 0;
        while(current != NULL){
            if (current->is_free && current->size >= size){
                if (current->size > max_size){
                    max_size = current->size;
                    selected = current;
                }
            }
            current = current->next;
        }
    }

    if (selected != NULL) {
        if (selected->size > size){
            MemoryBlock *new_block = (MemoryBlock *)malloc(sizeof(MemoryBlock));
            if(!new_block){
                printf(RED"Error: Memory splitting failed.\n"RST);
                return -1;
            }
            new_block->start_addr = selected->start_addr + size;
            new_block->size = selected->size - size;
            new_block->is_free = 1;
            new_block->pid = -1;
            new_block->next = selected->next;

            selected->size = size;
            selected->next = new_block;
        }
        selected->is_free = 0;
        selected->pid = pid;
        sprintf(log_msg, "Memory allocated: %d KB to PID %d at address %d", size, pid, selected->start_addr);
        log_event(log_msg);
        return 0;
    }

    sprintf(log_msg, "Memory allocation failed for PID %d (Requested %d KB)", pid, size);
    log_event(log_msg);
    return -1;
}

int first_fit(int size){
    MemoryBlock *current = memory_list;
    while(current != NULL){
        if (current->is_free && current->size >= size){
            return current->start_addr;
        }
        current = current->next;
    }
    return -1;
}

int best_fit(int size){
    MemoryBlock *current = memory_list;
    MemoryBlock *best = NULL;
    int min_size = INT_MAX;

    while(current != NULL){
        if (current->is_free && current->size >= size){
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

int worst_fit(int size){
    MemoryBlock *current = memory_list;
    MemoryBlock *worst = NULL;
    int max_size = 0;

    while(current != NULL){
        if (current->is_free && current->size >= size){
            if (current->size > max_size){
                max_size = current->size;
                worst = current;
            }
        }
        current = current->next;
    }

    if (worst != NULL){
        return worst->start_addr;
    }
    return -1;
}

void set_algorithm(allocStrategies choice){
    char log_msg[128];
    current_strategy = choice;
    if (choice == FIRST_FIT) {
        sprintf(log_msg, "Memory allocation strategy set to First Fit");
    } else if (choice == BEST_FIT) {
        sprintf(log_msg, "Memory allocation strategy set to Best Fit");
    } else if (choice == WORST_FIT) {
        sprintf(log_msg, "Memory allocation strategy set to Worst Fit");
    }
    log_event(log_msg);
}

void init_memory(){
    char log_msg[128];
    sprintf(log_msg, "Initializing memory manager");
    log_event(log_msg);
    if (memory_list != NULL){
        MemoryBlock *current = memory_list;

        while (current != NULL){
            MemoryBlock *temp = current;
            current = current->next;
            free(temp);
        }
    }

    memory_list = (MemoryBlock *)malloc(sizeof(MemoryBlock));
    if(!memory_list){
        printf(RED"Error: Memory allocation failed. \n"RST);
        return;
    }

    memory_list->start_addr = 0;
    memory_list->size = MAX_RAM_SIZE;
    memory_list->is_free = 1;
    memory_list->pid = -1;
    memory_list->next = NULL;
}

void merge_blocks(){
    MemoryBlock *current = memory_list;
    while (current != NULL && current->next != NULL){
        if(current->is_free && current->next->is_free){
            char log_msg[128];
            sprintf(log_msg, "Merging adjacent free blocks");
            log_event(log_msg);
            MemoryBlock *temp = current->next;
            current->size += temp->size;
            current->next = temp->next;
            free(temp);
        }else {
            current = current->next;
        }
    }
}

void free_memory(int pid){
    MemoryBlock *current = memory_list;
    char log_msg[128];

    while(current != NULL){
        if(!current->is_free && current->pid == pid){
            current->is_free = 1;
            current->pid = -1;
            sprintf(log_msg, "Memory freed for PID %d (%d KB)", pid, current->size);
            log_event(log_msg);
            merge_blocks();
            return;
        }
        current = current->next;
    }
    sprintf(log_msg, "Failed to free memory: PID %d not found", pid);
    log_event(log_msg);
}

void display_memory_map(){
    printf("\n--- Memory Status (Total: %d MB) ---\n", (MAX_RAM_SIZE/1024));
    printf("Status\tSize\tAddr\tPID\n");
    MemoryBlock *current = memory_list;
    int free_mem = 0;

    while(current != NULL){
        printf("%s\t%d\t%d\t%d\n", current->is_free? "FREE" : "USED", current->size, current->start_addr, current->is_free? -1: current->pid);
        if(current->is_free){
            free_mem += current->size;
        }
        current = current->next;
    }
    printf("Total Free Memory: %d MB\n", free_mem);
    printf("------------------------------------\n");
}

void init_paging(){
    char log_msg[128];
    sprintf(log_msg, "Initializing paging system");
    log_event(log_msg);
    for (int i = 0; i < MAX_PROCESSES; i++){
        page_tables[i].pid = -1;
        for (int j = 0; j < MAX_PAGES; j++){
            page_tables[i].pages[j].valid = 0;
            page_tables[i].pages[j].frame_number = -1;
        }
    }
}

void init_page_table(int pid){
    char log_msg[128];
    sprintf(log_msg, "Initializing page table for PID %d", pid);
    log_event(log_msg);
    for (int i = 0; i < MAX_PROCESSES; i++){
        if (page_tables[i].pid == -1){
            page_tables[i].pid = pid;
            for (int j = 0; j < MAX_PAGES; j++){
                page_tables[i].pages[j].valid = 0;
                page_tables[i].pages[j].frame_number = -1;
            }
            
            MemoryBlock *current = memory_list;
            while (current != NULL){
                if (!current->is_free && current->pid == pid){
                    int start_page = current->start_addr / PAGE_SIZE;
                    int num_pages = (current->size + PAGE_SIZE - 1) / PAGE_SIZE;
                    for (int j = 0; j < num_pages; j++){
                        page_tables[i].pages[start_page + j].valid = 1;
                        page_tables[i].pages[start_page + j].frame_number = start_page + j;
                    }
                }
                current = current->next;
            }
            break;
        }
    }
}

int translate_addr(int pid, int virtual_addr){
    char log_msg[128];
    if (virtual_addr < 0 || virtual_addr >= MAX_RAM_SIZE){
        sprintf(log_msg, "Address translation failed: Virtual address %d out of bounds", virtual_addr);
        log_event(log_msg);
        printf(RED"Error: Virtual address out of bounds\n"RST);
        return -1;
    }

    int page_table_index = -1;
    for (int i = 0; i < MAX_PROCESSES; i++){
        if (page_tables[i].pid == pid){
            page_table_index = i;
            break;
        }
    }

    if (page_table_index == -1){
        sprintf(log_msg, "Address translation failed: Page table not found for PID %d", pid);
        log_event(log_msg);
        printf(RED"Error: Page table not found for PID %d\n"RST, pid);
        return -1;
    }

    int virtual_page = virtual_addr / PAGE_SIZE;
    int offset = virtual_addr % PAGE_SIZE;

    if (!page_tables[page_table_index].pages[virtual_page].valid){
        sprintf(log_msg, "Page fault: Virtual page %d not valid for PID %d", virtual_page, pid);
        log_event(log_msg);
        printf(RED"Error: Page fault - virtual page %d not valid\n"RST, virtual_page);
        return -1;
    }

    int physical_frame = page_tables[page_table_index].pages[virtual_page].frame_number;
    int physical_addr = (physical_frame * PAGE_SIZE) + offset;

    sprintf(log_msg, "Address translation: PID %d, VA %d -> PA %d", pid, virtual_addr, physical_addr);
    log_event(log_msg);

    return physical_addr;
}

float calc_fragmentation(){
    int total_free = 0;
    int largest_free_block = 0;
    MemoryBlock *current = memory_list;

    while (current != NULL){
        if (current->is_free){
            total_free += current->size;
            if (current->size > largest_free_block){
                largest_free_block = current->size;
            }
        }
        current = current->next;
    }

    if (total_free == 0){
        return 0.0f;
    }

    return (float)(total_free - largest_free_block) / (float)total_free;
}

void get_usage_stats(){
    int total_used = 0;
    int total_free = 0;
    int num_processes = 0;
    MemoryBlock *current = memory_list;

    while (current != NULL){
        if (current->is_free){
            total_free += current->size;
        } else {
            total_used += current->size;
            num_processes++;
        }
        current = current->next;
    }

    printf("\n--- Memory Usage Statistics ---\n");
    printf("Total RAM: %d MB\n", MAX_RAM_SIZE / 1024);
    printf("Used: %d MB\n", total_used / 1024);
    printf("Free: %d MB\n", total_free / 1024);
    printf("Active Processes: %d\n", num_processes);
    printf("Fragmentation: %.2f%%\n", calc_fragmentation() * 100);
    printf("------------------------------------\n");
}
