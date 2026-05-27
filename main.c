// #include "process.h"
#include <stdio.h>
#include "menus.h"             // Menu display and input validation
#include "deadlock.h"          // Deadlock detection (Banker's Algorithm)
#include "file_management.h"   // Simulated File System
#include "scheduler.h"         // CPU Scheduling Algorithms
#include "process.h"           // PCB and Process control
#include "file_log.h"          // Event logging system
#include "memory.h"            // Memory allocation and paging

int main(){
    int pid;    // Temporary storage for Process ID input
    int choice; // Main menu selection

    // --- System Initialization Phase ---
    init_logger();           // Set up the log file (emergency.log)
    init_memory();           // Partition memory and set up linked list
    init_paging();           // Clear all page tables
    init_resources();      // Optional: Pre-allocate resources for deadlock module
    init_file_management();  // Reset simulated disk space

    // Main Control Loop - keeps the system running until the user selects "Exit"
    while(1){
        choice = main_menu(); // Display main menu and get validated input

        switch(choice){
            case 1: { // Process Management
                while(1){
                    int process_menu_choice = process_management();
                    if(process_menu_choice == 1){
                        CLEAR_SCREEN();
                        printf("Choose an Emergency task:\n");
                        printf("1. AMBULANCE \n2. POLICE UNIT \n3. FIRE BRIGED");
                        int name_choice = validateInput(1, 3);
                        char name[30];
                        if(name_choice == 1) strcpy(name, "AMBULANCE");
                        else if(name_choice == 2) strcpy(name, "POLICE UNIT");
                        else if(name_choice == 3) strcpy(name, "FIRE BRIGED");
                        
                        int priority = getPositiveInt(1, 3, "Enter Priority level [1 = Highest, 3 = Lowest]: ");
                        int burst_time = getPositiveInt(1, 100, "Enter response time (ms): ");
                        int memory_required = getPositiveInt(1, 1000, "Enter required memory(KB): ");
                        
                        int pid = create_process(name, priority, burst_time, memory_required);
                        
                        if (pid != -1) {
                            int need[NUM_RESOURCES];
                            printf("\nSet maximum resource needs for this process:\n");
                            for (int j = 0; j < NUM_RESOURCES; j++) {
                                char prompt[64];
                                snprintf(prompt, sizeof(prompt), "Max %s: ", resource_names[j]);
                                need[j] = getPositiveInt(0, MAX_INSTANCES, prompt);
                            }
                            set_max_need(pid, need);
                            char log_msg[150];
                            snprintf(log_msg, sizeof(log_msg), "Max need set for PID %d: Veh=%d Rad=%d Med=%d", 
                                    pid, need[0], need[1], need[2]);
                            log_event(log_msg);
                        }
                        
                        PAUSE_SCREEN();
                        CLEAR_SCREEN();
                    }
                    else if(process_menu_choice == 2){
                        printf("Enter PID to suspend: ");
                        if(scanf("%d", &pid) == 1){
                            clear_input_buffer(); // Clear any trailing newline chars
                            suspend_process(pid);  
                        }
                    }else if(process_menu_choice == 3){
                        printf("Enter PID to resume: ");
                        if(scanf("%d", &pid) == 1){
                            clear_input_buffer();
                            resume_process(pid);           
                        }
                    }else if(process_menu_choice == 4){
                        printf("Enter PID to terminate: ");
                        if(scanf("%d", &pid) == 1){
                            clear_input_buffer();
                            terminate_process(pid);
                        }
                    }else if(process_menu_choice == 5){
                        CLEAR_SCREEN();
                        display_process_table();           
                        PAUSE_SCREEN(); // Keep the table on screen until Enter is pressed
                    }else if(process_menu_choice == 6){
                        break; // Return to Main Menu
                    }
                }
                break;
            }
            case 2: { // CPU Scheduler
                while(1){
                    int cpu_scheduling_choice = cpu_scheduler_menu();
                    if(cpu_scheduling_choice == 1){ // FCFS
                        run_fcfs();
                        PAUSE_SCREEN();
                    }else if(cpu_scheduling_choice == 2){ // Priority
                        run_priority();
                        PAUSE_SCREEN();
                    }else if(cpu_scheduling_choice == 3){
                        break; // Return to Main Menu
                    }
                }
                break;
            }
            case 3: { // Memory Management
                while(1){
                    int memory_menu_choice = memory_management_menu();
                    if(memory_menu_choice == 1){ // Deallocate
                        int pid_free;
                        printf("Enter PID to free memory: ");
                        if(scanf("%d", &pid_free) == 1){
                            clear_input_buffer();
                            free_memory(pid_free);
                            
                            // Return process to NEW state if it exists
                            for(int i = 0; i < process_count; i++){
                                if(process_table[i].pid == pid_free){
                                    process_table[i].state = NEW;
                                    printf(GRN"Process %d state returned to NEW.\n"RST, pid_free);
                                    break;
                                }
                            }
                            PAUSE_SCREEN();
                        }
                    } else if(memory_menu_choice == 2){
                        CLEAR_SCREEN();
                        display_memory_map();
                        PAUSE_SCREEN();
                    } else if(memory_menu_choice == 3){
                        CLEAR_SCREEN();
                        display_usage_stats();
                        PAUSE_SCREEN();
                    } else if(memory_menu_choice == 4){
                        int pid_alloc;
                        printf("Enter PID to allocate memory for: ");
                        if(scanf("%d", &pid_alloc) == 1){
                            clear_input_buffer();
                            
                            // Find the process
                            int proc_idx = -1;
                            for(int i = 0; i < process_count; i++){
                                if(process_table[i].pid == pid_alloc){
                                    proc_idx = i;
                                    break;
                                }
                            }
                            
                            if(proc_idx == -1){
                                printf(RED"Process with PID %d not found.\n"RST, pid_alloc);
                            } else if(process_table[proc_idx].state != NEW){
                                printf(RED"Process %d is not in NEW state. Current state: %s\n"RST, pid_alloc, state_to_string(process_table[proc_idx].state));
                            } else {
                                // Choose strategy then allocate
                                printf("\nChoose Strategy for this allocation:\n1. First Fit\n2. Best Fit\n");
                                int strat = validateInput(1, 2);
                                set_algorithm((allocStrategies)(strat - 1));
                                
                                if(alloc_memory(pid_alloc, process_table[proc_idx].memory_required) != -1){
                                    process_table[proc_idx].state = READY;
                                    printf(GRN"Process %d is now READY.\n"RST, pid_alloc);
                                } else {
                                    printf(RED"Allocation failed. Process %d remains in NEW state.\n"RST, pid_alloc);
                                }
                            }
                        }
                    } else if(memory_menu_choice == 5){
                        int pid_t, va;
                        CLEAR_SCREEN();
                        printf("--- Translate Virtual Address ---\n");
                        printf("Enter PID: ");
                        scanf("%d", &pid_t);
                        clear_input_buffer();
                        printf("Enter virtual address (bytes): ");
                        scanf("%d", &va);
                        clear_input_buffer();
                        int pa = translate_addr(pid_t, va);
                        if (pa != -1) {
                            printf(GRN"PID %d, VA %d -> Physical Addr %d (0x%x)\n"RST, pid_t, va, pa, pa);
                            printf("system_ram[%d] is accessible by this process.\n", pa);
                        } else {
                            printf(RED"Translation failed (page fault or no page table).\n"RST);
                        }
                        PAUSE_SCREEN();
                    } else if(memory_menu_choice == 6){
                        break; // Return to Main Menu
                    }
                }
                break;
            }
            case 4: { // Deadlock Handling
                while(1){
                    int deadlock_choice = deadlock_handling_menu();
                    if(deadlock_choice == 1){ // Request
                        printf("Enter PID requesting resources: ");
                        int d_pid; 
                        if (scanf("%d", &d_pid) == 1) {
                            
                            // 1. Find process in table
                            int proc_index = -1;
                            for(int i = 0; i < process_count; i++){
                                if (process_table[i].pid == d_pid){ proc_index = i; break;}
                            }
                            if (proc_index == -1){ 
                                printf("PID %d not found.\n", d_pid); 
                                PAUSE_SCREEN();
                                CLEAR_SCREEN();
                                break; 
                            }

                            // 2. Initialize max need if needed
                            int max_set = 0;
                            for(int j = 0; j < NUM_RESOURCES; j++){
                                if (max_need[proc_index][j] > 0){ max_set = 1; break;}
                            }
                            if(!max_set){
                                printf("Set maximum need for this process:\n");
                                for(int j = 0; j < NUM_RESOURCES; j++){
                                    printf( "Max %s: ", resource_names[j]);
                                    scanf("%d", &max_need[proc_index][j]);
                                }
                            }

                            // 3. Process the actual resource request
                            int request[NUM_RESOURCES];
                            printf("Enter units to request:\n");
                            for(int j = 0; j < NUM_RESOURCES; j++){
                                printf("%s: ", resource_names[j]);
                                scanf("%d", &request[j]);
                            }
                            request_resources(d_pid, request);
                            break;
                        }
                    }else if(deadlock_choice == 2){
                        CLEAR_SCREEN();
                        display_resource_table();
                        PAUSE_SCREEN();
                    }else if(deadlock_choice == 3){
                        break; // Return to Main Menu
                    }
                }
                break;
            }
            case 5: { // File Management / Logs
                while(1){
                    int file_log_choice = file_management_menu();
                    if(file_log_choice == 1){ // Create File
                        char file_name[64];
                        int size = 0;
                        printf("Enter file name: ");
                        scanf("%s", file_name);
                        printf("Enter file size KB: ");
                        scanf("%d", &size);
                        create_file(file_name, size);
                    }else if(file_log_choice == 2){ // Delete File
                        char file_name[64];
                        printf("Enter file name to delete: ");
                        scanf("%s", file_name);
                        delete_file(file_name);
                    }else if(file_log_choice == 3){ // List
                        view_files();
                        get_disk_usage();
                        PAUSE_SCREEN();
                    }else if(file_log_choice == 4){ // View Logs
                        view_log();
                        PAUSE_SCREEN();
                    }else if(file_log_choice == 5){ // Clear Logs
                        clear_log();
                    }else if(file_log_choice == 0){
                        break; // Return to Main Menu
                    }
                }
                break;
            }
            case 6: { // --- Exit Sequence ---
                dbzSpinnerLoading(); // Display "Shutting down" animation and exit
                return 0;
            }
            default: 
                printf("Unknown Value.\n");
                PAUSE_SCREEN();
                break;          
        }
    }
    return 0;
}