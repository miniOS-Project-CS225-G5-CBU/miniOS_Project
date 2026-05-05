#ifndef MEMORY_H
#define MEMORY_H

#define MAX_BLOCKS 8

typedef struct {
    int block_id;
    int size;           // size of block in KB
    int is_allocated;   // 0 = free, 1 = allocated
    int assigned_pid;   // PID of process using this block, -1 if free
} MemoryBlock;

// Global memory pool — defined in memory.c, shared via extern
extern MemoryBlock memory_pool[MAX_BLOCKS];

// Function prototypes
void init_memory();
void allocate_first_fit(int pid, int memory_required);
void allocate_best_fit(int pid, int memory_required);
void deallocate_memory(int pid);
void display_memory_map();

#endif