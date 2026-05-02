#include <stdio.h>
#include <time.h>
#include "file_log.h"
#include "menus.h"

void init_logger(){
    FILE* file = fopen(LOG_FILE, "w");
    if(file){
        fprintf(file, "---- Emergency Response Centre System Log ----\n");
    }else if (file == NULL){
        printf("Error: Could not open log file for clearing.\n");
        return;
    }
    fclose(file);

}

void log_event(char* message){
    //Open in append mode, creates file if it doesnt exist
    FILE* file = fopen(LOG_FILE, "a");
    if (file == NULL){
        printf("Error: Could not open log file.\n");
        return;
    }

    //Get current time and format it as [HH:MM:SS]
    time_t rawtime;
    struct tm* timeinfo;
    // char time_str[10]; // HH:MM:SS + null terminator

    rawtime = time(NULL);
    timeinfo = localtime(&rawtime);
    // strftime(time_str, sizeof(time_str), "[%H:%M:%S]", timeinfo);

    //Write the timestamp an dmessage to the log file
    fprintf(file, "[%02d:%02d:%02d] %s\n", timeinfo->tm_hour, timeinfo->tm_min, timeinfo->tm_sec, message);
    fclose(file);
}


void view_log(){
    int go_back_choice;
    // open in read mode, if file doesnt exist it returns NULL
    FILE* file = fopen(LOG_FILE, "r");

    //Check if file exists
    if(file == NULL){
        printf("No Log file found. No events have been logged yet.\n");
        return;
    }

    printf("\n================= SYSTEM LOG ================\n");
    char line[256];
    int line_count = 0;

    while (fgets(line, sizeof(line), file) != NULL){
        printf("%s", line);
        line_count++;   
    }

    if (line_count == 0){
        printf("Log file is empty. \n");
    }

    printf("================================================\n");
    printf("Total log entries: %d\n", line_count);
    fclose(file);
    go_back_choice = go_back_menu();
    if (go_back_choice == 1){
        system("cls");
        file_log_menu();
    } else {
        system("cls");
        main_menu();
    }
    system("pause");
}

void clear_log(){
    int go_back_choice;
    // opening in write mode "w" automatically wipes the file content, effectively clearing it. If the file doesn't exist, it creates a new one.
    init_logger();
    printf("Log file cleared successfully.\n");
    go_back_choice = go_back_menu();
    if (go_back_choice == 1){
        system("cls");
        file_log_menu();
    } else {
        system("cls");
        main_menu();
    }
    system("pause");
}