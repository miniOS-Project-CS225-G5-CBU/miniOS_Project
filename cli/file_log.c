#include <stdio.h>
#include <time.h>
#include "file_log.h"
#include "menus.h"

void init_logger() {
    FILE* file = fopen(LOG_FILE, "w");

    if (file == NULL) {
        printf("Error: Could not initialize log file.\n");
        return;
    }

    fclose(file);
    log_event("File Management module initialized");
    printf("Log file initialized.\n");
}

void log_event(char* message){
    FILE* file = fopen(LOG_FILE, "a");
    if (file == NULL){
        printf(RED"Error: Could not open log file.\n"RST);
        return;
    }

    time_t rawtime;
    struct tm* timeinfo;

    rawtime = time(NULL);
    timeinfo = localtime(&rawtime);

    fprintf(file, "[%02d/%02d/%04d - %02d:%02d:%02d] %s\n", timeinfo->tm_mday, timeinfo->tm_mon + 1, timeinfo->tm_year + 1900, timeinfo->tm_hour, timeinfo->tm_min, timeinfo->tm_sec, message);
    fclose(file);
}

void view_log(){
    FILE* file = fopen(LOG_FILE, "r");

    if(file == NULL){
        printf(RED"No Log file found. No events have been logged yet.\n"RST);
        return;
    }

    printf("\n=========================================== SYSTEM LOG ===========================================\n");
    char line[256];
    int line_count = 0;

    while (fgets(line, sizeof(line), file) != NULL){
        printf("%s", line);
        line_count++;   
    }

    if (line_count == 0){
        printf(RED"Log file is empty. \n"RST);
    }

    printf("==================================================================================================\n");
    printf("Total log entries: %d\n", line_count);
    fclose(file);
}

void clear_log(){
    init_logger();
    printf(GRN"Log file cleared successfully.\n"RST);
    PAUSE_SCREEN();
    CLEAR_SCREEN();
}