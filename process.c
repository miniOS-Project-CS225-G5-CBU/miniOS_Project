
#include "process.h"
/*
#include "memory.h"   // TODO
#include "file_log.h" // TODO
#include <cstring>
*/

PCB process_table[MAX_PROCESSES]; // Array to store process control blocks
int process_count = 0; // Tracks the number of processes in the system

void create_process(){
    PCB new_process;
    int choice;
    printf("Emergency Dispatch OS\n");

 while (1) {
        printf("\n1. Add Emergency\n");
        printf("2. Exit\n");
        printf("Choice: ");
        scanf("%d", &choice);

        if (choice == 2) {
            break;
        }

        if (choice == 1) {
            if (process_count >= MAX_PROCESSES) {
                printf("Emergency table full. Cannot add more.\n");
                return;
            }

            char desc[40];
          

            printf("Enter emergency description: ");
            scanf(" %39[^\n]", desc); // reads string with spaces

            printf("Enter emergency type [0=AMBULANCE, 1=FIRE, 2=POLICE]: ");
            scanf("%d", &new_process.name);

    
            printf("Enter Priority level [1=Highest, 3=Lowest]: ");
            scanf("%d", &new_process.priority);

            while(new_process.priority < 1 || new_process.priority > 3){
                printf("invalid! Enter priority (1 or 2 or 3):");
                scanf("%d", &new_process.priority);
            }
            printf("Enter required burst time: ");
            scanf("%d", &new_process.burst_time);

            while(new_process.burst_time <= 0){
                printf("invalid! Enter valid burst time: ");
                scanf("%d", &new_process.priority);
            }
            printf("Enter required memory(KB): ");
            scanf("%d", &new_process.memory_required);
            
            while(new_process.memory_required <= 0){
                printf("invalid! Memory must be greater than 0: ");
                scanf("%d", &new_process.priority);
            }

            new_process.arrival_time = (int)time(NULL);
            new_process.waiting_time = 0;
            new_process.turnaround_time = 0;

            strcpy(new_process.state, "New");
            process_table[process_count] = new_process;           
            process_count++;
            // TODO allocate first fit best fit

            printf("Task '%s' created successfully with PID '%d'. \n");
        } else {
            printf("Invalid choice.\n");
        }
    }

    printf("\nTotal emergencies created: %d\n", process_count);
    return;
}

   



void change_state(int pid, char* new_state){
    for(int i = 0; i < process_count; i++){
        if(process_table[i].pid == pid){
 
            printf("Process %s changed: %s -> %s.", process_table[i].name, process_table[i].state, new_state);
            
            //TODO: Missing log_event() implementation

            strcpy(process_table[i].state, new_state);

            printf("Process %d change to state %s", pid, new_state);
            return;
        }
    }

    printf("Process with PID %d not found. \n", pid);
}





// Function to terminate a process
void terminate_process(int pid) {
    int target_index = -1;
    int memory_to_free = 0;

    //Check if the PID is within the valid range (101-109)
    if (pid < 101 || pid >= 110) { 
        printf("Error: PID %d is out of bounds.\n", pid);
        //TODO: Missing log_event() implementation
        return;
    }

    if(strcmp(process_table[pid].state, "Terminated") == 0){
        printf("Process %d is already terminated.\n", pid);
        //TODO: Missing log_event() implementation
        return;
    }

    // Step 1: Search the table for the process index matching the PID
    for (int i = 0; i < process_count; i++) {
        if (process_table[i].pid == pid) {
            target_index = i;
            memory_to_free = process_table[i].memory_required; // Capture memory before deletion
            //TODO: Missing log_event() implementation
            break;
        }
    }

    if (target_index == -1) {
        printf("Error: No process found with PID %d.\n", pid);
        //TODO: Missing log_event() implementation
        return;
    }

    // --- INTEGRATION POINT: SYSTEM RESOURCE CLEANUP ---
    // This part ensures that memory is released back to the OS before the PCB is removed.
    // TODO: Call free_memory_block(pid, memory_to_free) once memory.h is implemented.
    printf("Integration: Releasing %d KB of memory from PID %d...\n", memory_to_free, pid);

    // --- INTEGRATION POINT: SYSTEM LOGGING ---
    // TODO: Call log_system_event("Process Terminated", pid) once file_log.h is implemented.
    printf("Integration: Logging termination event for PID %d...\n", pid);

    // Step 2: Remove the process by shifting subsequent entries left to fill the gap
    for (int i = target_index; i < process_count - 1; i++) {
        process_table[i] = process_table[i + 1]; //Work by shifting index and overriting (index 0 remians, 1 is overriten by 2 which is overriten by 3).
    }

    // Step 3: Decrement the global process counter
    process_count--;
    printf("Success: Process %d has been terminated.\n", pid);
    //TODO: Missing log_event() implementation

    process_table[process_count].pid = -1; //explicitly clear the slot to prevent memory leaks
    strcpy(process_table[process_count].state, "");
}

// Suspend a process (State: Suspended)
void suspend_process(int pid) {
    // Search for the process to check its current state
    for (int i = 0; i < process_count; i++) {
        if (process_table[i].pid == pid) {
            // Can't suspend if already suspended
            if (strcmp(process_table[i].state, "Suspended") == 0) {
                printf("Process %d is already suspended.\n", pid);
                //TODO: Missing log_event() implementation
                return;
            }
            
            // Only allow suspension from "Ready"
            if (strcmp(process_table[i].state, "Ready") != 0) {
                printf("Error: Process %d is in state '%s' and cannot be suspended.\n", pid, process_table[i].state);
                //TODO: Missing log_event() implementation
                return;
            }

            // If valid, delegate the update to change_state
            change_state(pid, "Suspended");
            //TODO: Missing log_event() implementation
            return;
        }
    }
    printf("Error: Cannot suspend. Process %d not found.\n", pid);
    //TODO: Missing log_event() implementation
}

// Resume a process (State: Ready)
void resume_process(int pid) {
    for (int i = 0; i < process_count; i++) {
        if (process_table[i].pid == pid) {
            // Logic Check: Must be suspended to be resumed
            if (strcmp(process_table[i].state, "Suspended") != 0) {
                printf("Error: Process %d is in state '%s' and cannot be resumed.\n", pid, process_table[i].state);
                //TODO: Missing log_event() implementation
                return;
            }

            // Delegate update
            change_state(pid, "Ready");
            //TODO: Missing log_event() implementation
            return;
        }
    }
    printf("Error: Cannot resume. Process %d not found.\n", pid);
    //TODO: Missing log_event() implementation
}

int main(){
    create_process();

    return 0;
}