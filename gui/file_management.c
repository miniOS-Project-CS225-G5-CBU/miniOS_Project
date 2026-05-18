#include "file_management.h"
#include "file_log.h"
#include <string.h>

DiskStorage disk_storage[MAX_FILES];
int current_disk_usage = 0;
char message[256];

static void (*output_callback)(const char*) = NULL;

void set_file_output_callback(void (*callback)(const char*)) {
    output_callback = callback;
}

static void output(const char* msg) {
    if (output_callback) {
        output_callback(msg);
    } else {
        printf("%s", msg);
    }
}

void init_file_management() {
    for (int i = 0; i < MAX_FILES; i++) {
        disk_storage[i].is_active = 0;
        disk_storage[i].used_blocks = 0;
        memset(disk_storage[i].name, 0, sizeof(disk_storage[i].name));
    }
    current_disk_usage = 0;
    snprintf(message, sizeof(message), "File system initialized");
    log_event(message);
    output("File system initialized\n");
}

int create_file(const char* name, int size) {
    if (size <= 0) return -4;
    if (current_disk_usage + size > MAX_DISK_SPACE) {
        output("Error: Disk space full\n");
        snprintf(message, sizeof(message), "Error: Disk space full");
        log_event(message);
        return -1;
    }
    
    for (int i = 0; i < MAX_FILES; i++) {
        if (disk_storage[i].is_active && strcmp(disk_storage[i].name, name) == 0) {
            char msg[200];
            sprintf(msg, "File already exists: %s\n", name);
            output(msg);
            snprintf(message, sizeof(message), "Error: File %s already exists", name);
            log_event(message);
            return -2;
        }
    }
    
    for (int i = 0; i < MAX_FILES; i++) {
        if (!disk_storage[i].is_active) {
            strncpy(disk_storage[i].name, name, 63);
            disk_storage[i].name[63] = '\0';
            disk_storage[i].size = size;
            disk_storage[i].is_active = 1;
            disk_storage[i].used_blocks = 0;
            current_disk_usage += size;
            char msg[200];
            sprintf(msg, "File created: %s (%d KB)\n", name, size);
            output(msg);
            snprintf(message, sizeof(message), "File created: %s (%d KB)", name, size);
            log_event(message);
            return 0;
        }
    }
    return -3;
}

void view_files() {
    output("\n=== FILE SYSTEM ===\n\n");
    output("File Name            Size (KB)\n");
    output("--------------------------------\n");
    int counter = 0;
    for (int i = 0; i < MAX_FILES; i++) {
        if (disk_storage[i].is_active) {
            char line[100];
            sprintf(line, "%-20s %d KB\n", disk_storage[i].name, disk_storage[i].size);
            output(line);
            counter++;
        }
    }
    if (counter == 0) output("No files found\n");
    output("--------------------------------\n");
    char line[100];
    sprintf(line, "Disk Usage: %d / 64 KB\n", current_disk_usage / 1024);
    output(line);
}

int delete_file(const char *name) {
    for (int i = 0; i < MAX_FILES; i++) {
        if (disk_storage[i].is_active && strcmp(disk_storage[i].name, name) == 0) {
            disk_storage[i].is_active = 0;
            current_disk_usage -= disk_storage[i].size;
            char msg[200];
            sprintf(msg, "File deleted: %s\n", name);
            output(msg);
            snprintf(message, sizeof(message), "File deleted: %s", name);
            log_event(message);
            return 0;
        }
    }
    char msg[200];
    sprintf(msg, "File not found: %s\n", name);
    output(msg);
    log_event(msg);
    return -1;
}

int get_disk_usage() { return current_disk_usage; }
int get_file_size(const char *name) {
    for (int i = 0; i < MAX_FILES; i++) {
        if (disk_storage[i].is_active && strcmp(disk_storage[i].name, name) == 0)
            return disk_storage[i].size;
    }
    return -1;
}
int get_file_count() {
    int count = 0;
    for (int i = 0; i < MAX_FILES; i++) if (disk_storage[i].is_active) count++;
    return count;
}
const char* get_file_name(int index) {
    if (index >= 0 && index < MAX_FILES && disk_storage[index].is_active)
        return disk_storage[index].name;
    return NULL;
}
int get_file_size_by_index(int index) {
    if (index >= 0 && index < MAX_FILES && disk_storage[index].is_active)
        return disk_storage[index].size;
    return -1;
}