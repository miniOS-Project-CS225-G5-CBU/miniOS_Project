#ifndef MENUS_H
#define MENUS_H

#include <stdio.h>
#include "file_log.h"
#include <stdlib.h>

static inline void clear_input_buffer() {
  int c;
  while ((c = getchar()) != '\n' && c != EOF) {
  }
}
//Validate input function
static inline int validateInput(int min, int max){
    int choice;
    char buffer[100];
    while(1){
        printf("Enter choice: ");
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

static inline int main_menu(){
    int choice;
    system("pause");
    system("cls");
  
    printf("--- Emergency Response Centre Main Menu ---\n");
    printf("1. Process Management \n");
    printf("2. CPU Scheduler \n");
    printf("3. Memory Management \n");
    printf("4. Deadlock Handling \n");
    printf("5. File Management \n");
    printf("6. Exit \n");
    
    choice = validateInput(1, 6); //Validate Function
    

    return choice;
}

static inline int process_management(){
    int mp_choice;
    system("cls"); 
    printf("--- Manage Processes ---\n");
    printf("1. Create Process\n");
    printf("2. Suspend Process\n");
    printf("3. Resume Process\n");
    printf("4. Terminate Process\n");
    printf("5. View Process Table\n");
    printf("6. Back to Main Menu\n");
    // printf("Enter choice: ");
    // if (scanf("%d", &mp_choice) != 1) {
    //     clear_input_buffer();
    //     continue;
    // }
    mp_choice = validateInput(1, 6); //Validate Function

    return mp_choice;
}




#endif