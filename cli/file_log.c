#include <stdio.h>
#include <time.h>
#include "file_log.h"

/* Initialize log file - creates new file or clears existing one */
void init_logger() {
    FILE* file = fopen(LOG_FILE, "w");  /* Open for writing (creates/truncates) */
    
    if (file == NULL) {
        printf("Error: Could not initialize log file.\n");
        return;
    }
    
    fclose(file);
    log_event("File Management module initialized");
    printf("Log file initialized.\n");
}

/* Add a timestamped message to the log file */
void log_event(char* message) {
    FILE* file = fopen(LOG_FILE, "a");  /* Open for appending */
    if (file == NULL) {
        printf(RED "Error: Could not open log file.\n" RST);
        return;
    }
    
    /* Get current timestamp */
    time_t rawtime;
    struct tm* timeinfo;
    
    time(&rawtime);
    timeinfo = localtime(&rawtime);
    
    /* Write formatted log entry: [DD/MM/YYYY - HH:MM:SS] message */
    fprintf(file, "[%02d/%02d/%04d - %02d:%02d:%02d] %s\n", 
            timeinfo->tm_mday,           /* Day */
            timeinfo->tm_mon + 1,        /* Month (0-indexed, so +1) */
            timeinfo->tm_year + 1900,    /* Year (since 1900) */
            timeinfo->tm_hour,           /* Hour (24-hour format) */
            timeinfo->tm_min,            /* Minute */
            timeinfo->tm_sec,            /* Second */
            message);
    
    fclose(file);
}

/* Display all log entries to console */
void view_log() {
    FILE* file = fopen(LOG_FILE, "r");  /* Open for reading */
    
    if (file == NULL) {
        printf(RED "No Log file found. No events have been logged yet.\n" RST);
        return;
    }
    
    printf("\n=========================================== SYSTEM LOG ===========================================\n");
    char line[256];
    int line_count = 0;
    
    /* Read and print each line */
    while (fgets(line, sizeof(line), file) != NULL) {
        printf("%s", line);
        line_count++;
    }
    
    if (line_count == 0) {
        printf(RED "Log file is empty.\n" RST);
    }
    
    printf("==================================================================================================\n");
    printf("Total log entries: %d\n", line_count);
    fclose(file);
}

/* Clear all log entries */
void clear_log() {
    init_logger();  /* Re-initialize creates empty file */
    printf(GRN "Log file cleared successfully.\n" RST);
}