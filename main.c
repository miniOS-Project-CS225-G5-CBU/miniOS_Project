#include "process.h"
//#include <cstdio>
#include "file_log.h"

void clear_input_buffer() {
  int c;
  while ((c = getchar()) != '\n' && c != EOF) {
  }
}


int main(){
    int choice;
    printf(C"======== Mini OS ERC======== \n"RST);

    while(1){

        printf(C"\n--- Emergency Response Centre Main Menu ---\n"RST);
        printf("1. Process Management \n");
        printf("2. CPU Scheduler \n");
        printf("3. Memory Management \n");
        printf("4. Deadlock Handling \n");
        printf("5. File Management \n");
        printf("0. Exit \n");
        printf("Enter Choice: ");
        if (scanf("%d", &choice) != 1) {
            clear_input_buffer();
            printf(RED "Invalid input. Please enter a number.\n" RST);
            continue;
        }

        if(choice == 0) {
            printf(RED"--- Emergency Response Centre Shutdown ---\n"RST); 
            break;
        }
        else if(choice == 1){
            int option = 0, pid;
            printf("1. Create Process \n2. View Process Table \n3. Suspend Process \n4. Resume Process \n5. Terminate Process \n6. Return \nEnter an choice: ");
            if (scanf("%d", &option) != 1) {
                clear_input_buffer();
                printf(RED "Invalid input. Please enter a number.\n" RST);
                continue;
            }

            switch (option) {
                case 1: {
                    int mp_choice;
                    while (1) {
                        printf("\n--- Manage Processes ---\n");
                        printf("1. Create Process\n");
                        printf("2. Suspend Process\n");
                        printf("3. Resume Process\n");
                        printf("4. Terminate Process\n");
                        printf("5. Back to Main Menu\n");
                        printf("Enter choice: ");
                        if (scanf("%d", &mp_choice) != 1) {
                            clear_input_buffer();
                            continue;
                        }

                        if(mp_choice == 1){
                            int keep_creating = 1;
                            while (keep_creating) {
                                if (process_count >= MAX_PROCESSES) {
                                    printf(RED "Maximum processes reached.\n" RST);
                                    break;
                                }

                                int priority, burst, mem, amb = 0, fire = 0, pol = 0;
                                int resource_type, qty;

                                printf("\n--- Create Emergency Task ---\n");
                                printf("Enter priority (1=Highest, 3=Lowest): ");
                                scanf("%d", &priority);
                                printf("Enter burst time: ");
                                scanf("%d", &burst);
                                printf("Enter memory required (MB): ");
                                scanf("%d", &mem);

                                printf("Select resource type (1=Ambulance, 2=Fire Truck, 3=Police Car): ");
                                scanf("%d", &resource_type);
                                printf("Enter number of vehicles required: ");
                                scanf("%d", &qty);

                                if (resource_type == 1) amb = qty;
                                else if (resource_type == 2) fire = qty;
                                else if (resource_type == 3) pol = qty;

                                //int pid = create_process(priority, burst, mem, amb, fire, pol);

                                // Allocate memory immediately for this task
                                int p_idx = process_count - 1;

                                printf("Allocating Memory...\n");
                                /*if (!allocate_memory(pid, mem)) {
                                    printf(RED "Failed to allocate memory for PID %d\n" RST, pid);
                                }

                                printf("Requesting Resources...\n");
                                if (!request_resources(p_idx, amb, fire, pol)) {
                                    printf(RED "Failed to grant resources for PID %d (Unsafe or Not "
                                        "enough)\n" RST,
                                    pid);
                                }*/

                                //log_event("Simulation process created from user input.");

                                int next_choice;
                                while (1) {
                                    printf("\n--- Task Created ---\n");
                                    printf("1. Execute Tasks\n");
                                    printf("2. Create another Task\n");
                                    printf("3. Return to Main Menu\n");
                                    printf("Enter choice: ");
                                    if (scanf("%d", &next_choice) != 1) {
                                        clear_input_buffer();
                                        continue;
                                    }
                                    break;
                                }

                                if (next_choice == 1) {
                                    //handle_scheduler(); TODO
                                    keep_creating = 0;
                                } else if (next_choice == 2) {
                                    keep_creating = 1;
                                } else {
                                    keep_creating = 0;
                                }
                            }
                        }
                        else if (mp_choice == 2) {
                            int pid;
                            printf("Enter PID to suspend: ");
                            if (scanf("%d", &pid) == 1) {
                                suspend_process(pid);
                                //log_event("Process suspended via CLI");
                            } else {
                                clear_input_buffer();
                            }
                        } else if (mp_choice == 3) {
                            int pid;
                            printf("Enter PID to resume: ");
                            if (scanf("%d", &pid) == 1) {
                                resume_process(pid);
                                //log_event("Process terminated via CLI"); //TODO
                            } else {
                                clear_input_buffer();
                            }
                        
                        } else if (mp_choice == 4) {
                            int pid;
                            printf("Enter PID to terminate: ");
                            if (scanf("%d", &pid) == 1) {
                                terminate_process(pid);
                                //log_event("Process terminated via CLI");
                            } else {
                                clear_input_buffer();
                            }
                        } else if (mp_choice == 5) {
                            break;
                        }else {
                            printf(RED "Invalid choice.\n" RST);
                        }
                    }
                    break;
                }
                case 2:
                    display_process_table();
                    //display_memory_status(); TODO
                    //display_resources(); TODO
                    break;
                case 3:
                    printf("Enter PID to suspend: ");
                    if (scanf("%d", &pid) == 1) {
                        suspend_process(pid);
                        //log_event("Process suspended via CLI");
                    } else {
                        clear_input_buffer();
                    }
                    break;
                case 4:
                    printf("Enter PID to resume: ");
                    if (scanf("%d", &pid) == 1) {
                        resume_process(pid);
                        //log_event("Process suspended via CLI");
                    } else {
                        clear_input_buffer();
                    }
                    break;
                case 5: {
                    printf("Enter PID to terminate: ");
                    if (scanf("%d", &pid) == 1) {
                        terminate_process(pid);
                        //log_event("Process suspended via CLI");
                    } else {
                        clear_input_buffer();
                    }
                }
                case 6: {
                    break;
                }
                case 0:
                    return 0;
                default:
                    printf(RED "Invalid choice. Try again.\n" RST);
                    break;
            }
        }else if(choice == 2){ //TODO
            //CPU SCHEDULER 
        }else if(choice == 3){ //TODO
            //MEMORY MANAGEMENT
        }else if(choice == 4){ //TODO
            //DEADLOCK HANDLING
        }else if(choice == 5){
            //FILE MANAGEMENT
            
            int fm_choice;
            while (1) {
                printf("\n--- File Management ---\n");
                printf("1. Create File\n");
                printf("2. Delete File\n");
                printf("3. List Files / Disk Status\n");
                printf("4. Back to Main Menu\n");
                printf("Enter choice: ");
                if (scanf("%d", &fm_choice) != 1) {
                    clear_input_buffer();
                    continue;
                }

                if (fm_choice == 1) {
                    char name[64];
                    int size;
                    printf("Enter file name: ");
                    scanf("%63s", name);
                    printf("Enter file size (MB): ");
                    scanf("%d", &size);
                    int res = 0;//create_file(name, size);
                    if (res == 0) printf(GRN "File created successfully.\n" RST);
                    else printf(RED "Failed to create file (Error %d).\n" RST, res);
                } else if (fm_choice == 2) {
                    char name[64];
                    printf("Enter file name to delete: ");
                    scanf("%63s", name);
                    int res = 0;//delete_file(name);
                    if (res == 0) printf(GRN "File deleted successfully.\n" RST);
                    else printf(RED "Failed to delete file.\n" RST);
                } else if (fm_choice == 3) {
                    //list_files();
                } else if (fm_choice == 4) {
                    break;
                } else {
                    printf(RED "Invalid choice.\n" RST);
                }
            }
            break;
        }
    }
    return 0;
}