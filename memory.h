#ifndef MEMORY_H
#define MEMORY_H

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

#define MAX_RAM_SIZE (2*1024*1024) //2MB total ram
#define KERNEL_RESERVED 0x80000 //First 512KB reserved for kernel
#define DISK_START 0x180000 //Where the 64KB disk sits in ram

uint8_t system_ram[MAX_RAM_SIZE];

typedef enum {FIRST_FIT ,BEST_FIT, WORST_FIT} allocStrategies;

// Linked list for tracking memory partitions
typedef struct MemoryBlock {
    int start_addr;
    int size;
    int pid; // -1 if free
    int is_free;
    struct MemoryBlock *next;
} MemoryBlock;

void init_memory(); //DONE
void init_page_table(int pid); //  To create the mapping for a specific process.
void init_paging(); //Additional (optional)

float calc_fragmentation();
void get_usage_stats();
void set_algorith(allocStrategies choice); //Best Fit, Worst Fit and First Fit
int translate_addr(int pid, int virtual_addr); //To simulate how the CPU would find the physical data in the 2 MB RAM pool.
void display_memory_map(); //DONE

void merge_blocks(); // DONE When free_memory() is called
void free_memory(int pid); //DONE
int alloc_memory(int pid, int size); //Memory allocation

#endif /*MEMORY_H*/