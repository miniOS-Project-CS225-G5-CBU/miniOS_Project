#include "process.h"
#include "file_log.h"
#include "menus.h"
#include "file_management.h"

int main(){
    int choice;
    
    init_file_management();
    
    printf(C"======== Mini OS ERC======== \n"RST);

    while(1){
        choice = main_menu();

        if(choice == 6) {
            printf(RED"--- Emergency Response Centre Shutdown ---\n"RST); 
            break;
        }
        else if(choice == 1){
            int process_menu_choice = process_management();
            switch(process_menu_choice){
                case 1: {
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
                        priority = getPositiveInt(1, 3, "");
                        printf("Enter burst time: ");
                        burst = getPositiveInt(1, 1000, "");
                        printf("Enter memory required (MB): ");
                        mem = getPositiveInt(1, 1000, "");

                        printf("Select resource type (1=Ambulance, 2=Fire Truck, 3=Police Car): ");
                        resource_type = getPositiveInt(1, 3, "");
                        printf("Enter number of vehicles required: ");
                        qty = getPositiveInt(1, 10, "");

                        if (resource_type == 1) amb = qty;
                        else if (resource_type == 2) fire = qty;
                        else if (resource_type == 3) pol = qty;

                        int next_choice;
                        while (1) {
                            printf("\n--- Task Created ---\n");
                            printf("1. Execute Tasks\n");
                            printf("2. Create another Task\n");
                            printf("3. Return to Main Menu\n");
                            next_choice = validateInput(1, 3);
                            break;
                        }

                        if (next_choice == 1) {
                            keep_creating = 0;
                        } else if (next_choice == 2) {
                            keep_creating = 1;
                        } else {
                            keep_creating = 0;
                        }
                    }
                    break;
                }
                case 2: {
                    int pid;
                    printf("Enter PID to suspend: ");
                    pid = getPositiveInt(0, 999, "");
                    suspend_process(pid);
                    go_back_menu();
                    break;
                }
                case 3: {
                    int pid;
                    printf("Enter PID to resume: ");
                    pid = getPositiveInt(0, 999, "");
                    resume_process(pid);
                    go_back_menu();
                    break;
                }
                case 4: {
                    int pid;
                    printf("Enter PID to terminate: ");
                    pid = getPositiveInt(0, 999, "");
                    terminate_process(pid);
                    go_back_menu();
                    break;
                }
                case 5: {
                    display_process_table();
                    go_back_menu();
                    break;
                }
                case 6: {
                    break;
                }
            }
        }else if(choice == 2){
            printf(C"CPU Scheduler (TODO)\n"RST);
            go_back_menu();
        }else if(choice == 3){
            printf(C"Memory Management (TODO)\n"RST);
            go_back_menu();
        }else if(choice == 4){
            printf(C"Deadlock Handling (TODO)\n"RST);
            go_back_menu();
        }else if(choice == 5){
            int fm_choice;
            while (1) {
                fm_choice = file_management_menu();

                if (fm_choice == 1) {
                    char name[64];
                    int size;
                    printf("Enter file name: ");
                    scanf("%63s", name);
                    clear_input_buffer();
                    printf("Enter file size (KB): ");
                    size = getPositiveInt(1, MAX_DISK_SPACE / 1024, "");
                    int res = create_file(name, size * 1024);
                    if (res == 0) {
                        printf(GRN "File created successfully.\n" RST);
                    } else {
                        printf(RED "Failed to create file (Error %d).\n" RST, res);
                    }
                    go_back_menu();
                } else if (fm_choice == 2) {
                    char name[64];
                    printf("Enter file name to delete: ");
                    scanf("%63s", name);
                    clear_input_buffer();
                    int res = delete_file(name);
                    if (res == 0) {
                        printf(GRN "File deleted successfully.\n" RST);
                    } else {
                        printf(RED "Failed to delete file (Error %d).\n" RST, res);
                    }
                    go_back_menu();
                } else if (fm_choice == 3) {
                    view_files();
                    go_back_menu();
                } else if (fm_choice == 4) {
                    break;
                }
            }
        }
    }
    return 0;
}
