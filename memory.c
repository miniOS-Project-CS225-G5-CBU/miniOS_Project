#include "memory.h"
#include "file_log.h"

MemoryBlock *memory_list = NULL;

int alloc_memory(int pid, int size){
    MemoryBlock *current = memory_list;
    char log_msg[128];

    while(current != NULL){
        if (current->is_free && current->size >= size){
            if (current->size > size){
                //Split the block
                MemoryBlock *new_block = (MemoryBlock *)malloc(sizeof(MemoryBlock));
                if(!new_block){
                    printf("Error: Memory splitting failed.\n");
                    return -1; //Failure
                }
                new_block->start_addr = current->start_addr+size;
                new_block->size = current->size - size;
                new_block->is_free = 1;
                new_block->pid = -1;
                new_block->next = current->next;

                current->size = size;
                current->next = new_block;
            }
            current->is_free = 0;
            current->pid = pid;
            sprintf(log_msg, "Memory allocated: %d KB to PID %d at address %d", size, pid, current->start_addr);
            log_event(log_msg);
            return 0; //Success
        }
        current = current->next;
    }
    sprintf(log_msg, "Memory allocation faild for PID %d (Requested %d KB)", pid, size);
    log_event(log_msg);
    return -1; // Failure
}

//Implement the first fit algorith according to the rest of the OS modules that are build already .
//DONOT MAKE CHANGES TO ANYTHING ELSE OR ADD ANY OTHER HEADER.
//ONLY EDIT THIS FUNCTION 'int first_fit(){}'
//DELETE THESE COMMENST ALFTER CREATING THE MODULE AND ONLY PUT COMMENTS THAT EXPLAIN NECESSARY LINESvfdv
int first_fit(int size){

}

//Implement the best fit algorith according to the rest of the OS modules that are build already .
//DONOT MAKE CHANGES TO ANYTHING ELSE OR ADD ANY OTHER HEADER.
//ONLY EDIT THIS FUNCTION 'int first_fit(){}'
//DELETE THESE COMMENST ALFTER CREATING THE MODULE AND ONLY PUT COMMENTS THAT EXPLAIN NECESSARY LINESvfdv
int best_fit(int size){

}

//Implement the worst fit algorith according to the rest of the OS modules that are build already .
//DONOT MAKE CHANGES TO ANYTHING ELSE OR ADD ANY OTHER HEADER.
//ONLY EDIT THIS FUNCTION 'int first_fit(){}'
//DELETE THESE COMMENST ALFTER CREATING THE MODULE AND ONLY PUT COMMENTS THAT EXPLAIN NECESSARY LINESvfdv
int worst_fit(int size){

}

//Clears current memory current structure and create a large hole
void init_memory(){
    if (memory_list != NULL){
        // Free existing list if re-initialized
        MemoryBlock *current = memory_list;

        while (current != NULL){
            MemoryBlock *temp = current;
            current = current->next;
            free(temp);
        }
    }

    memory_list = (MemoryBlock *)malloc(sizeof(MemoryBlock));
    if(!memory_list){
        printf(RED"Error: Memory allocation failed. \n");
        return;
    }

    memory_list->start_addr = 0;
    memory_list->size = MAX_RAM_SIZE;
    memory_list->is_free = 1;
    memory_list->pid = -1;
    memory_list->next = NULL;
}


//Combines adjacent free blocks to prevent fragmentation.
void merge_blocks(){
    MemoryBlock *current = memory_list;
    while (current != NULL && current->next != NULL){
        if(current->is_free && current->next->is_free){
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
            sprintf(log_msg, "Memory freed for PID %d (%d KB)", pid ,current->size);
            log_event(log_msg);
            merge_blocks();
            return;
        }
        current = current->next;
    }
}

void display_memory_map(){
    printf("\n--- Memory Status (Toatl: %d MB) ---\n", (MAX_RAM_SIZE/1024));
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