#ifndef MEMORY_H
#define MEMORY_H

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <limits.h>

#define MAX_BLOCKS 20
#define MAX_RAM_SIZE (2*1024*1024) //2MB total ram
#define MAX_PROCESSES 10

extern uint8_t system_ram[MAX_RAM_SIZE];

typedef enum {FIRST_FIT, BEST_FIT} allocStrategies;

// Linked list for tracking memory partitions
typedef struct MemoryBlock {
    int start_addr;        // byte address in system_ram
    int size;              // size in bytes
    int pid;               // -1 if free
    int is_free;
    int allocated_size;    // actual bytes used (for fragmentation)
    int block_id;
    struct MemoryBlock *next;
} MemoryBlock;

typedef struct {
    int total_actual_used;
    int total_free;
    int num_processes;
    float internal_frag;
    float frag_percent;
} MemoryUsageStats;

void init_memory();
void init_paging();

float calc_fragmentation(); //DONE
MemoryUsageStats get_usage_stats(); //DONE
void display_usage_stats(); // print usage stats to stdout
void set_algorithm(allocStrategies choice); // DONE Best Fit, Worst Fit and First Fit
int translate_addr(int pid, int virtual_addr); // DONE To simulate how the CPU would find the physical data in the 2 MB RAM pool.
void display_memory_map(); //DONE

void free_memory(int pid); //DONE
void free_memory_silent(int pid);
int alloc_memory(int pid, int size); // DONE Memory allocation

#endif /*MEMORY_H*/