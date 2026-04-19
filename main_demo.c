#include "process.h"
#include "file_log.h"
#include "menus.h"
#include "scheduler.h"
#include <stdio.h>

int main(){
    int pid;
    int choice;

    while(1){
        choice = main_menu();
        
        switch(choice){
            case 1: {
                int process_menu_choice = process_management();
                if(process_menu_choice == 1){
                    create_process();
                    break;
                }
                else if(process_menu_choice == 2){
                    printf("Enter PID to suspend: ");
                    if(scanf("%d", &pid) == 1){
                        system("cls");
                        suspend_process(pid);
                    }
                    break;
                }else if(process_menu_choice == 3){
                    printf("Enter PID to resume: ");
                    if(scanf("%d", &pid) == 1){
                        system("cls");
                        resume_process(pid);
                    }
                    break;
                }else if(process_menu_choice == 4){
                    printf("Enter PID to terminate: ");
                    if(scanf("%d", &pid) == 1){
                        system("cls");
                        terminate_process(pid);
                    }
                    break;
                }else if(process_menu_choice == 5){
                    display_process_table();
      
                    break;
                }
                break;
            }
            case 2:
                // Test the CPU Scheduler (Priority)
                run_priority();
                system("pause"); // Pause so you can see the Gantt chart before menu clears screen
                break;
            case 3:
                //display_logs(); TODO
                break;
            case 4:
                //handle_scheduler(); TODO
                break;
            case 5:
                // file_management(); TODO
                break;
            case 6:
                return 1;
                break;
            default: printf("Unknown Value.");
                break;          
        }
    }
}