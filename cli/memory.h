#ifndef MEMORY_H
#define MEMORY_H

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <limits.h>
#include "process.h"

/* ============================================================
 * CONSTANTS
 * ============================================================ */

#define MAX_BLOCKS 20                /* Number of memory partitions */
#define MAX_RAM_SIZE (2*1024*1024)   /* 2 MB total RAM */
#define KERNEL_RESERVED 0x80000      /* 512 KB reserved for kernel */
#define DISK_START 0x180000          /* 1.5 MB - disk cache area */
#define PAGE_SIZE 4096               /* 4 KB page size */
#define MAX_PAGES (MAX_RAM_SIZE / PAGE_SIZE)  /* Maximum pages */

/* ============================================================
 * TYPE DEFINITIONS
 * ============================================================ */

/* Memory allocation strategies */
typedef enum { 
    FIRST_FIT,    /* Use first block large enough */
    BEST_FIT      /* Use smallest block large enough */
} allocStrategies;

/* Page table entry for virtual memory */
typedef struct {
    int valid;           /* 1 if page is in memory, 0 if not */
    int frame_number;    /* Physical frame number (block_id) */
} PageTableEntry;

/* Page table for a process */
typedef struct {
    PageTableEntry pages[MAX_PAGES];  /* Array of page entries */
    int pid;                          /* Process ID this table belongs to */
} PageTable;

/* Memory block (partition) structure */
typedef struct MemoryBlock {
    int start_addr;           /* Starting address in KB */
    int size;                 /* Size in KB */
    int pid;                  /* Process ID (-1 if free) */
    int is_free;              /* 1 if free, 0 if allocated */
    int allocated_size;       /* Actual allocated size (<= size) */
    int block_id;             /* Block identifier (1-20) */
    struct MemoryBlock *next; /* Next block in linked list */
} MemoryBlock;

/* ============================================================
 * GLOBAL VARIABLES
 * ============================================================ */

extern uint8_t system_ram[MAX_RAM_SIZE];  /* Simulated physical RAM */
extern PageTable page_tables[MAX_PROCESSES];  /* Page tables for all processes */
extern MemoryBlock *memory_list;           /* Linked list of memory blocks */

/* ============================================================
 * FUNCTION DECLARATIONS
 * ============================================================ */

/* Set callback for text output (GUI integration) */
void set_memory_output_callback(void (*callback)(const char*));

/* Initialize memory manager with fixed partitions */
void init_memory(void);

/* Initialize page table for a process */
void init_page_table(int pid);

/* Initialize paging system */
void init_paging(void);

/* Calculate and return total internal fragmentation */
float calc_fragmentation(void);

/* Display memory usage statistics */
void get_usage_stats(void);

/* Set current allocation strategy (FIRST_FIT or BEST_FIT) */
void set_algorithm(allocStrategies choice);

/* Translate virtual address to physical address */
int translate_addr(int pid, int virtual_addr);

/* Display memory map (blocks and their status) */
void display_memory_map(void);

/* Free memory allocated to a process (with output) */
void free_memory(int pid);

/* Free memory allocated to a process (silent, no output) */
void free_memory_silent(int pid);

/* Allocate memory for a process using current strategy */
int alloc_memory(int pid, int size);

#endif /* MEMORY_H */