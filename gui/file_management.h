#ifndef FILE_MANAGEMENT_H
#define FILE_MANAGEMENT_H

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

#define MAX_FILES 50
#define BLOCK_SIZE 512
#define MAX_DISK_BLOCKS 128
#define MAX_DISK_SPACE (MAX_DISK_BLOCKS * BLOCK_SIZE)

typedef struct {
    char name[64];
    uint8_t storage[MAX_DISK_SPACE];
    uint32_t free_blocks[MAX_DISK_BLOCKS];
    uint32_t used_blocks;
    int is_active;
    int size;
    int data;
} DiskStorage;

extern DiskStorage disk_storage[MAX_FILES];
extern int current_disk_usage;

void set_file_output_callback(void (*callback)(const char*));
void init_file_management();
int create_file(const char* name, int size);
int delete_file(const char* name);
void view_files();
int get_file_size(const char *name);
int get_disk_usage();
int get_file_count();
const char* get_file_name(int index);
int get_file_size_by_index(int index);

extern char message[256];

#endif