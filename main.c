#include "process.h"
//#include <cstdio>
#include <stdio.h>
#include <sys/_types/_pid_t.h>


int main(){
    int choice;
    printf("======== Mini OS ERC======== \n");
    printf("1. Process Management \n");
    printf("2. CPU Scheduler \n");
    printf("3. Memory Management \n");
    printf("4. Deadlock Handling \n");
    printf("5. File Management \n");
    printf("0. Exit \n");
    printf("Enter Choice: ");
    scanf("%d", &choice);

    while(1){
        if(choice == 0) break;
        else if(choice == 1){
            int option = 0, pid;
            printf("1. Create Process \n2. View Process Table \n3. Suspend Process \n4. Resume Process \n5. Terminate Process \n6. Return \nEnter an choice: ");
            scanf("%d", &option);

            if(option == 0) break;
            else if(option == 1){
                printf("Create Emergency TAsk \n");
                //create_process(); TODO
                while(1){
                    if(option == 6) break;
                    else if(option == 1){
                        printf("1. Create Emergency Task \n2. Select Scheduler \n3. Return \nEnter choice: ");
                        //scanf("%d", &option);
                        //TODO
                    }else if(option == 2){
                        //view_process_table(); TODO
                    }else if(option == 3){
                        printf("Suspend Process \nEnter PID: ");
                        scanf("%d", &pid);
                        suspend_process(pid);
                    }else if(option == 4){
                        printf("Resume Process \nEnter PID: ");
                        scanf("%d", &pid);
                        resume_process(pid);
                    }else if(option == 5){
                        printf("Terminate Process \nEnter PID: ");
                        scanf("%d", &pid);
                        terminate_process(pid);
                    }
                }
            }
        }else if(choice == 2){
            int schedulingOption;
            printf("---CPU Schedulers---\n1. First come first serve. \n2. Priority scheduling. \n3. Return \nEnter option: ");
            scanf("%d", &schedulingOption);

            //TODO
        }else if(choice == 3){
            int memoryOption;
            printf("---Memory Management---\n1. View Memory Map. \nEnter option: ");
            scanf("%d", &memoryOption);
            if(memoryOption == 1) {}; //view_memory_map(); TODO
        }else if(choice == 4){
            int resource_choice;
            printf("---Deadlock Handling---\n1. Request Resource. \n2. View Resource Allocation Table. \n3. Return");
            scanf("%d", &resource_choice);
            if(resource_choice == 1){} //request_resource(); TODO
        }else if(choice == 5){
            int fm_choice;
            printf("---File Management---\n1. Create File. \n2. View Files. \n3. Delete File. \n4. Return. \nEnter choice: ");
            scanf("%d", &fm_choice);

            switch(fm_choice){
                case 1: //create_file(); TODO
                    break;
                case 2: //view_files(); TODO
                    break;
                case 3: //delete_file(); TODO
                    break;
                default: perror("Invalid option\n");
                    break;
            }
        }else{
            perror("Invalid option\n");
        }
    }
    


    return 0;
}