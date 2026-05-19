#ifndef MENUS_H
#define MENUS_H

#include <stdio.h>
#include "file_log.h"
#include <stdlib.h>
#include <unistd.h>

#ifdef _WIN32
    #define CLEAR_SCREEN() system("cls")
    #define PAUSE_SCREEN() system("pause")
#else
    // Native Unix/ANSI standard
    #define CLEAR_SCREEN() printf("\033[H\033[2J")
    #define PAUSE_SCREEN() do { printf("\nPress Enter to continue..."); clear_input_buffer(); /*getchar()*/; } while(0)
#endif

static inline void clear_input_buffer() {
  int c;
  while ((c = getchar()) != '\n' && c != EOF) {
  }
}

static inline int validateInput(int min, int max){
    int choice;
    char buffer[100];
    while(1){
        printf("\nEnter choice: ");
        if(fgets(buffer, sizeof(buffer), stdin) != NULL){
            if(sscanf(buffer, "%d", &choice) == 1){
                if(choice >= min && choice <= max){
                    return choice;
                }
            }
        }
        printf("Invalid input. Please enter option %d to %d: ", min, max);
    }
}

static inline int getPositiveInt(int min, int max, const char* prompt) {
    int value;
    char buffer[100];
    
    while(1) {
        printf("%s", prompt);
        if(fgets(buffer, sizeof(buffer), stdin) != NULL) {
            if(sscanf(buffer, "%d", &value) == 1) {
                if(value >= min && value <= max) {
                    return value;
                }
            }
        }
        printf("Invalid input. Please enter a number between %d and %d.\n", min, max);
    }
}

static inline int main_menu(){
    int choice;
    CLEAR_SCREEN();
  
    printf("--- Emergency Response Centre Main Menu ---\n");
    printf("1. Process Management \n");
    printf("2. RUN CPU Scheduler \n");
    printf("3. Memory Management \n");
    printf("4. Deadlock Handling \n");
    printf("5. File Management \n");
    printf("6. Exit ");
    
    choice = validateInput(1, 6); //Validate Function
    

    return choice;
}

static inline int process_management(){
    int mp_choice;
    CLEAR_SCREEN(); 
    printf("--- Manage Processes ---\n");
    printf("1. Create Process\n");
    printf("2. Suspend Process\n");
    printf("3. Resume Process\n");
    printf("4. Terminate Process\n");
    printf("5. View Process Table\n");
    printf("6. Back to Main Menu");
    mp_choice = validateInput(1, 6); //Validate Function

    return mp_choice;
}

static inline int cpu_scheduler_menu(){
    int choice;
    CLEAR_SCREEN();
    printf("--- CPU Scheduling Algorithms ---\n");
    printf("1. First-Come, First-Served (FCFS)\n");
    printf("2. Priority Scheduling\n");
    // printf("3. View Last Scheduling Results\n");
    printf("3. Back to Main Menu\n");    
    choice = validateInput(1, 3); //Validate Function

    return choice;
}

static inline int file_management_menu(){
    int fm_choice;
    CLEAR_SCREEN(); 
    printf("--- File Management ---\n");
    printf("1. View logs\n");
    printf("2. Clear logs\n");
    printf("3. Back to Main Menu");
    fm_choice = validateInput(1, 3);
    
    return fm_choice;
}

static inline int memory_management_menu(){
    int mm_choice;
    CLEAR_SCREEN(); 
    printf("--- Memory Management ---\n");
    printf("1. Allocate Memory to Process\n");
    printf("2. Display Memory Map\n");
    printf("3. Display Usage Statistics\n");
    printf("4. Free Memory\n");
    printf("5. Back to Main Menu");
    mm_choice = validateInput(1, 5);
    
    return mm_choice;
}


static inline int deadlock_handling_menu(){
    int dh_choice;
    CLEAR_SCREEN();
    printf("--- Deadlock Handling ---\n");
    printf("1. Request Resources\n");
    printf("2. View Resource Table\n");
    printf("3. Back to Main Menu\n");
    dh_choice = validateInput(1, 3);

    return dh_choice;
}

#endif