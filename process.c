#include "process.h"
#include "file_log.h"
#include "menus.h"
#include "memory.h"

PCB process_table[MAX_PROCESSES]; // Array to store process control blocks
int process_count = 0; // Tracks the number of processes in the system
int total_created_processes = 0; // Tracks total processes created for unique PID assignment
int arrival_counter = 0;

const char* state_to_string(ProcessState state) {
    switch (state) {
        case NEW: return "New";
        case READY: return "Ready";
        case RUNNING: return "Running";
        case WAITING: return "Waiting";
        case TERMINATED: return "Terminated";
        default: return "Unknown";
    }
}

void create_process(){
    PCB new_process;
    int choice, trial_choice, go_back_choice;
    system("cls");
    
    if (process_count >= MAX_PROCESSES) {
        printf("Emergency table full. Cannot add more.\n");
        go_back_choice = go_back_menu();
        if (go_back_choice == 1){
            system("cls");
            process_management();
        } 
        else{
            main_menu();
        } 
        return;
    }
    

    // char desc[40];
    system("cls");
    // printf("--- Create Emergency Task --- \n");
    // printf("Enter Emergency description: ");
    // scanf(" %39[^\n]", desc); // reads string with spaces

    int name_choice;
    new_process.pid = total_created_processes + 101;
    total_created_processes++;

    printf("Choose an Emergency task:\n");
    printf("1. AMBULANCE \n2. POLICE UNIT \n3. FIRE BRIGED");
    name_choice = validateInput(1, 3); //Validate Function
    if(name_choice == 1) strcpy(new_process.name, "AMBULANCE");
    else if(name_choice == 2) strcpy(new_process.name, "POLICE UNIT");
    else if(name_choice == 3) strcpy (new_process.name, "FIRE BRIGED");
    else printf("Invalid Option. \n");
    
    new_process.priority = getPositiveInt(1, 3, "Enter Priority level [1 = Highest, 3 = Lowest]: ");
    new_process.burst_time = getPositiveInt(1, 10000, "Enter response time (ms): ");
    new_process.memory_required = getPositiveInt(1, 1000, "Enter required memory(KB): ");
    
    new_process.arrival_time = arrival_counter;
    new_process.waiting_time = 0;
    new_process.turnaround_time = 0;
    new_process.state = READY;

    process_table[process_count] = new_process;           
    process_count++;
    arrival_counter++;

    // Allocate memory for the new process
    if (alloc_memory(new_process.pid, new_process.memory_required * 1024) == 0) {
        init_page_table(new_process.pid);
    } else {
        printf(RED "Memory allocation failed for PID %d. Process created but lacks memory resources.\n" RST, new_process.pid);
    }

    //Log the creation
    char log_msg[150];
    sprintf(log_msg, "Process %s created | PID: %d | Priority: %d | Burst Time: %d ms | Memory: %d KB", new_process.name, new_process.pid, new_process.priority, new_process.burst_time, new_process.memory_required);
    log_event(log_msg);

    printf("\nTask %s created successfully with PID %d. \n", new_process.name, new_process.pid);
    printf("\nTotal emergencies created: %d\n", process_count);
    
    go_back_choice = go_back_menu();
    if(go_back_choice == 1){
        system("cls");
        // create_proces(); // STILL NEEDS WORK
        process_management();
    }
}

   
void display_process_table(){
    int go_back_choice;
    if (process_count == 0){
        printf("\nNo processes in the system.\n");
        go_back_choice = go_back_menu();
        if(go_back_choice == 1){
            system("cls");
            process_management();
        }
        return;
    }

    printf("\n====================== PROCESS TABLE =========================\n");
    printf("%-5s %-15s %-10s %-8s %-12s %-10s\n",
           "PID",
           "Name",
           "Priority",
           "Burst",
           "Memory(KB)",
           "State");
    printf("--------------------------------------------------------------\n");

    for (int i = 0; i < process_count; i++){
        printf("%-5d %-15s %-10d %-8d %-12d %-10s\n",
            process_table[i].pid,
            process_table[i].name,
            process_table[i].priority,
            process_table[i].burst_time,
            process_table[i].memory_required,
           state_to_string(process_table[i].state)); // enum to string
        printf("==============================================================\n");
    }
    printf("Total processes: %d / %d\n", process_count, MAX_PROCESSES);

    go_back_choice = go_back_menu();
    if(go_back_choice == 1){
        system("cls");
        process_management();
    }
}

void change_state(int pid, ProcessState new_state) {
    for (int i = 0; i < process_count; i++) {
        if (process_table[i].pid == pid) {

            char log_msg[150];
            sprintf(log_msg, "Process %s state changed: %s -> %s",
                    process_table[i].name,
                    state_to_string(process_table[i].state),  // old state
                    state_to_string(new_state));               // new state
            log_event(log_msg);

            process_table[i].state = new_state;  // direct assignment — no strcpy needed

            printf("Process %d changed to state %s\n",
                   pid, state_to_string(new_state));
            return;
        }
    }
    printf("Process with PID %d not found.\n", pid);
}

// Function to terminate a process
void terminate_process(int pid) {
    system("cls");
    int go_back_choice;
    int target_index = -1;
    int memory_to_free = 0;

    for(int i = 0; i < process_count; i++){
        if(process_table[i].pid == pid){
            if(process_table[i].state == TERMINATED){
                printf("Process %d is already terminated.\n", pid);
                char log_msg[100];
                sprintf(log_msg, "Terminate failed | PID: %d | Reason: Already terminated", pid);
                log_event(log_msg);

                go_back_choice = go_back_menu();
                if(go_back_choice == 1){
                    system("cls");
                    process_management();
                }
                return;
            }
        }
    }
    // Step 1: Search the table for the process index matching the PID
    for (int i = 0; i < process_count; i++) {
        if (process_table[i].pid == pid) {
            target_index = i;
            memory_to_free = process_table[i].memory_required; // Capture memory before deletion
            break;
        }
    }

    if (target_index == -1) {
        printf("Error: No process found with PID %d.\n", pid);
        char log_msg[100];
        sprintf(log_msg, "Terminate failed | PID: %d | Reason: Process not found", pid);
        log_event(log_msg);

        go_back_choice = go_back_menu();
        if(go_back_choice == 1){
            system("cls");
            process_management();
        }
        return;
    }
    change_state(pid, TERMINATED);
    // --- INTEGRATION POINT: SYSTEM RESOURCE CLEANUP ---
    // Releasing memory back to the system
    free_memory(pid);

    char log_msg[100];
    sprintf(log_msg, "Process PID %d terminated | Memory freed: %d KB", pid, memory_to_free);
    log_event(log_msg);
    printf("Integration: Logging termination event for PID %d...\n", pid);

    // Step 2: Remove the process by shifting subsequent entries left to fill the gap
    for (int i = target_index; i < process_count - 1; i++) {
        process_table[i] = process_table[i + 1]; //Work by shifting index and overriting (index 0 remians, 1 is overriten by 2 which is overriten by 3).
    }

    // Step 3: Decrement the global process counter
    process_count--;

    process_table[process_count].pid = -1; //explicitly clear the slot to prevent memory leaks
    process_table[process_count].state = NEW;

    printf("Success: Process %d has been terminated.\n", pid);

    go_back_choice = go_back_menu();
    if(go_back_choice == 1){
        system("cls");
        process_management();
    }
}

// Suspend a process (State: Suspended)
void suspend_process(int pid) {
    system("cls");
    int go_back_choice;

    for (int i = 0; i < process_count; i++) {
        if (process_table[i].pid == pid) {

            if (process_table[i].state == TERMINATED) {
                printf("Process %d is already terminated and cannot be suspended.\n", pid);
                char log_msg[100];
                sprintf(log_msg, "Suspend failed | PID: %d | Reason: Already terminated", pid);
                log_event(log_msg);

                go_back_choice = go_back_menu();
                if (go_back_choice == 1) { system("cls"); process_management(); }
                return;
            }

            if (process_table[i].state == WAITING) {
                printf("Process %d is already suspended.\n", pid);
                char log_msg[100];
                sprintf(log_msg, "Suspend failed | PID: %d | Reason: Already suspended", pid);
                log_event(log_msg);

                go_back_choice = go_back_menu();
                if (go_back_choice == 1) { system("cls"); process_management(); }
                return;
            }

            if (process_table[i].state != READY &&
                process_table[i].state != RUNNING) {
                printf("Error: Process %d is in state '%s' and cannot be suspended.\n",
                       pid, state_to_string(process_table[i].state));
                char log_msg[100];
                sprintf(log_msg, "Suspend failed | PID: %d | Reason: Invalid state '%s'",
                        pid, state_to_string(process_table[i].state));
                log_event(log_msg);

                go_back_choice = go_back_menu();
                if (go_back_choice == 1) { system("cls"); process_management(); }
                return;
            }

            char log_msg[100];
            sprintf(log_msg, "Process %s suspended | PID: %d",
                    process_table[i].name, pid);
            log_event(log_msg);

            change_state(pid, WAITING);
            printf("Process %d suspended successfully.\n", pid);

            go_back_choice = go_back_menu();
            if (go_back_choice == 1) { system("cls"); process_management(); }
            return;
        }
    }

    printf("Error: Cannot suspend. Process %d not found.\n", pid);
    char log_msg[100];
    sprintf(log_msg, "Suspend failed | PID: %d | Reason: Process not found", pid);
    log_event(log_msg);

    go_back_choice = go_back_menu();
    if (go_back_choice == 1) { system("cls"); process_management(); }
}

// Resume a process (State: Ready)
void resume_process(int pid) {
    system("cls");
    int go_back_choice;

    for (int i = 0; i < process_count; i++) {
        if (process_table[i].pid == pid) {

            if (process_table[i].state != WAITING) {
                printf("Error: Process %d is in state '%s' and cannot be resumed.\n",
                       pid, state_to_string(process_table[i].state));
                char log_msg[100];
                sprintf(log_msg, "Resume failed | PID: %d | Reason: Invalid state '%s'",
                        pid, state_to_string(process_table[i].state));
                log_event(log_msg);

                go_back_choice = go_back_menu();
                if (go_back_choice == 1) { system("cls"); process_management(); }
                return;
            }

            char log_msg[100];
            sprintf(log_msg, "Process %s resumed | PID: %d",
                    process_table[i].name, pid);
            log_event(log_msg);

            change_state(pid, READY);
            printf("Process %d resumed successfully.\n", pid);

            go_back_choice = go_back_menu();
            if (go_back_choice == 1) { system("cls"); process_management(); }
            return;
        }
    }

    printf("Error: Cannot resume. Process %d not found.\n", pid);
    char log_msg[100];
    sprintf(log_msg, "Resume failed | PID: %d | Reason: Process not found", pid);
    log_event(log_msg);

    go_back_choice = go_back_menu();
    if (go_back_choice == 1) { system("cls"); process_management(); }
}