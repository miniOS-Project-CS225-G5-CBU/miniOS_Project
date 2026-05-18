#ifndef MEMORY_H
#define MEMORY_H

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <limits.h>
#include "process.h"

#define MAX_BLOCKS 20
#define MAX_RAM_SIZE (2*1024*1024)
#define KERNEL_RESERVED 0x80000
#define DISK_START 0x180000
#define PAGE_SIZE 4096
#define MAX_PAGES (MAX_RAM_SIZE / PAGE_SIZE)

extern uint8_t system_ram[MAX_RAM_SIZE];

typedef enum {FIRST_FIT, BEST_FIT} allocStrategies;

typedef struct {
    int valid;
    int frame_number;
} PageTableEntry;

typedef struct {
    PageTableEntry pages[MAX_PAGES];
    int pid;
} PageTable;

extern PageTable page_tables[MAX_PROCESSES];

typedef struct MemoryBlock {
    int start_addr;
    int size;
    int pid;
    int is_free;
    int allocated_size;
    int block_id;
    struct MemoryBlock *next;
} MemoryBlock;

extern MemoryBlock *memory_list;

void set_memory_output_callback(void (*callback)(const char*));
void init_memory();
void init_page_table(int pid);
void init_paging();
float calc_fragmentation();
void get_usage_stats();
void set_algorithm(allocStrategies choice);
int translate_addr(int pid, int virtual_addr);
void display_memory_map();
void free_memory(int pid);
void free_memory_silent(int pid);
int alloc_memory(int pid, int size);

#endif