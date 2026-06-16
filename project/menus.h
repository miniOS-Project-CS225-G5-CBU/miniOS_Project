#ifndef MENUS_H
#define MENUS_H

#include <stdio.h>
#include "file_log.h"
#include <stdlib.h>
#include <unistd.h>

/* ============================================================
 * PLATFORM-SPECIFIC CLEAR/PAUSE MACROS
 * ============================================================ */

#ifdef GUI_MODE
    /* GUI mode: do nothing (GUI handles clearing/pausing) */
    #define CLEAR_SCREEN() 
    #define PAUSE_SCREEN() 
#else
    /* CLI mode: use platform-specific functions */
    #ifdef _WIN32
        #define CLEAR_SCREEN() system("cls")
        #define PAUSE_SCREEN() system("pause")
    #else
        #define CLEAR_SCREEN() printf("\033[H\033[2J")
        #define PAUSE_SCREEN() do { printf("\nPress Enter to continue..."); clear_input_buffer(); } while(0)
    #endif
#endif

/* ============================================================
 * INPUT UTILITY FUNCTIONS
 * ============================================================ */

/* Clear leftover newline characters from input buffer */
static inline void clear_input_buffer() {
    int c;
    while ((c = getchar()) != '\n' && c != EOF) { }
}

/* Get validated integer input within range [min, max] */
static inline int validateInput(int min, int max) {
    int choice;
    char buffer[100];
    
    while (1) {
        printf("\nEnter choice: ");
        if (fgets(buffer, sizeof(buffer), stdin) != NULL) {
            if (sscanf(buffer, "%d", &choice) == 1) {
                if (choice >= min && choice <= max) {
                    return choice;
                }
            }
        }
        printf("Invalid input. Please enter option %d to %d: ", min, max);
    }
}

/* Get positive integer with custom prompt */
static inline int getPositiveInt(int min, int max, const char* prompt) {
    int value;
    char buffer[100];
    
    while (1) {
        printf("%s", prompt);
        if (fgets(buffer, sizeof(buffer), stdin) != NULL) {
            if (sscanf(buffer, "%d", &value) == 1) {
                if (value >= min && value <= max) {
                    return value;
                }
            }
        }
        printf("Invalid input. Please enter a number between %d and %d.\n", min, max);
    }
}

/* ============================================================
 * MAIN MENU
 * ============================================================ */

/* Display main menu - returns 1-6 for user choice */
static inline int main_menu() {
    int choice;
    CLEAR_SCREEN();
    
    printf("============================================\n");
    printf("   EMERGENCY RESPONSE CENTRE OS SIMULATOR   \n");
    printf("============================================\n");
    printf("1. Process Management\n");
    printf("2. Run CPU Scheduler\n");
    printf("3. Memory Management\n");
    printf("4. Deadlock Handling\n");
    printf("5. File Management\n");
    printf("6. Exit\n");
    printf("============================================\n");
    
    choice = validateInput(1, 6);
    return choice;
}

/* ============================================================
 * SUB-MENUS
 * ============================================================ */

/* Process Management sub-menu */
static inline int process_management() {
    int mp_choice;
    CLEAR_SCREEN();
    
    printf("--- PROCESS MANAGEMENT ---\n");
    printf("1. Create Process\n");
    printf("2. Suspend Process\n");
    printf("3. Resume Process\n");
    printf("4. Terminate Process\n");
    printf("5. View Process Table\n");
    printf("6. Back to Main Menu\n");
    
    mp_choice = validateInput(1, 6);
    return mp_choice;
}

/* CPU Scheduler sub-menu */
static inline int cpu_scheduler_menu() {
    int choice;
    CLEAR_SCREEN();
    
    printf("--- CPU SCHEDULING ALGORITHMS ---\n");
    printf("1. First-Come, First-Served (FCFS)\n");
    printf("2. Priority Scheduling (1=Highest, 3=Lowest)\n");
    printf("3. Back to Main Menu\n");
    
    choice = validateInput(1, 3);
    return choice;
}

/* File Management sub-menu */
static inline int file_management_menu() {
    int fm_choice;
    CLEAR_SCREEN();
    
    printf("--- FILE MANAGEMENT (SYSTEM LOGS) ---\n");
    printf("1. View System Logs\n");
    printf("2. Clear System Logs\n");
    printf("3. Back to Main Menu\n");
    
    fm_choice = validateInput(1, 3);
    return fm_choice;
}

/* Memory Management sub-menu */
static inline int memory_management_menu() {
    int mm_choice;
    CLEAR_SCREEN();
    
    printf("--- MEMORY MANAGEMENT ---\n");
    printf("1. Allocate Memory to Process\n");
    printf("2. Display Memory Map\n");
    printf("3. Display Usage Statistics\n");
    printf("4. Free Memory\n");
    printf("5. Back to Main Menu\n");
    
    mm_choice = validateInput(1, 5);
    return mm_choice;
}

/* Deadlock Handling sub-menu */
static inline int deadlock_handling_menu() {
    int dh_choice;
    CLEAR_SCREEN();
    
    printf("--- DEADLOCK HANDLING (Banker's Algorithm) ---\n");
    printf("1. Request Resources\n");
    printf("2. View Resource Table\n");
    printf("3. Back to Main Menu\n");
    
    dh_choice = validateInput(1, 3);
    return dh_choice;
}

#endif