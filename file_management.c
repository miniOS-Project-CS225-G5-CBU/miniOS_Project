#include "file_management.h"
#include "file_log.h"
#include <string.h>

DiskStorage disk_storage[MAX_FILES];
int current_disk_usage = 0;

// Marks all file slots as inactive and resets disk usage to zero
void init_file_management() {
    for (int i = 0; i < MAX_FILES; i++) { //Loop through all file slots
        disk_storage[i].is_active = 0; //Mark each slot as inactive/unused
        disk_storage[i].used_blocks = 0; //Reset used blocks count
        memset(disk_storage[i].name, 0, sizeof(disk_storage[i].name)); //Clear file name
    }
    current_disk_usage = 0; //Reset disk usage to zero
    //TODO: Missing log_event() implementation
}

// Creates a file entry if there is available space
int create_file(const char* name, int size) {
    if (size <= 0) return -4; //Check if size is valid
    if (current_disk_usage + size > MAX_DISK_SPACE) { //Check if disk space is available
        printf(RED"Error: Disk space is full.\n"RST);
        //TODO: Missing log_event() implementation
        return -1;
    };

    for(int i = 0; i < MAX_FILES; i++){
        if(disk_storage[i].is_active && strcmp(disk_storage[i].name, name) == 0){ //Check if file already exists
            printf(RED"File creation failed: File already exists!"RST);
            //TODO: Missing log_event() implementation
            return -2;
        }
    }

    for (int i = 0; i < MAX_FILES; i++){
        if(!disk_storage[i].is_active){ //Check if slot is unused
            strncpy(disk_storage[i].name, name, 63); //Copy file name to slot
            disk_storage[i].name[63] = '\0'; //Ensure null termination
            disk_storage[i].size = size; //Set file size
            disk_storage[i].is_active = 1; //Mark slot as active/used
            disk_storage[i].used_blocks = 0; //Reset used blocks count
            current_disk_usage += size; //Update disk usage

            //TODO: Missing log_event() implementation
            snprintf(message, sizeof(message), GRN "File created: %s (%d KB)"RST, name, size / 1024);
            //TODO: Missing log_event() implementation
            return 0;
        }
    }
    return -3;
}

void view_files(){
    printf("\n--- File System Directory ---\n");
    printf("%-20s | %-10s\n", "File Name", "Size (KB)");
    printf("-------------------------------------------\n");
    int counter = 0;
    for(int i = 0; i < MAX_FILES; i++){
        if(disk_storage[i].is_active){
            printf("%-20s | %d\n", disk_storage[i].name, disk_storage[i].size / 1024);
            counter++;
        }
    }
    if(counter == 0){
        printf(RED"No files found on disk.\n"RST);
    }
    printf("------------------------------------\n");
    printf(C"Disk Usage: %d / %d KB\n"RST, current_disk_usage / 1024, MAX_DISK_SPACE / 1024);
}

int get_disk_usage(){ return current_disk_usage; }

int get_file_size(const char *name){
    for(int i = 0; i < MAX_FILES; i++){
        if(disk_storage[i].is_active && strcmp(disk_storage[i].name, name) == 0){
            return disk_storage[i].size;
        }
    }
    return -1;
}

int delete_file(const char *name){
    for(int i = 0; i < MAX_FILES; i++){
        if(disk_storage[i].is_active && strcmp(disk_storage[i].name, name) == 0){
            disk_storage[i].is_active = 0;
            current_disk_usage -= disk_storage[i].size;

            snprintf(message, sizeof(message), GRN "File succesfully deleted: %s"RST, name);
            //TODO log event
            return 0;
        }
    }
    printf(RED "File deletion failed: File not fount"RST);
    //TODO log event
    return -1;
}

//Test function to demonstrate file management operations
int main(){
    init_file_management();
    create_file("file1.txt", 2048);
    create_file("file2.txt", 4096);
    view_files();
    delete_file("file1.txt");
    view_files();
    return 0;
}
