// gui/main_gtk.c - Complete working version with all fixes
// Compile: gcc -o os_gui gui/main_gtk.c core/*.c -I./core `pkg-config --cflags --libs gtk+-3.0` -lm

#include <gtk/gtk.h>
#include <pango/pango.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "process.h"
#include "deadlock.h"
#include "scheduler.h"
#include "memory.h"
#include "file_log.h"

#define TOSTRING(x) #x
#define STR(x) #x
#define STRINGIFY(x) STR(x)

// #define STRINGIFY(x) #x
#define TOSTRING(x) STRINGIFY(x)

// Forward declarations for callbacks
void append_output(const char *text);
void append_sched_output(const char *text);
// Forward declarations for error dialogs
void show_error_dialog(GtkWindow *parent, const char *title, const char *message);
void show_info_dialog(GtkWindow *parent, const char *title, const char *message);

// Global UI handles
typedef struct {
    GtkWidget *output_text;
    GtkWidget *process_tree;
    GtkWidget *resource_text;
    GtkWidget *memory_text;
    GtkWidget *memory_canvas;
    GtkWidget *log_text;
    GtkWidget *sched_output;
} AppWidgets;

AppWidgets widgets;

// Helper: Append text to output area
void append_output(const char *text) {
    GtkTextBuffer *buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(widgets.output_text));
    GtkTextIter end;
    gtk_text_buffer_get_end_iter(buffer, &end);
    gtk_text_buffer_insert(buffer, &end, text, -1);
    gtk_text_buffer_insert(buffer, &end, "\n", -1);
}

// Helper: Clear output area
void clear_output() {
    GtkTextBuffer *buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(widgets.output_text));
    gtk_text_buffer_set_text(buffer, "", -1);
}

// Helper: Append to scheduler output
void append_sched_output(const char *text) {
    GtkTextBuffer *buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(widgets.sched_output));
    GtkTextIter end;
    gtk_text_buffer_get_end_iter(buffer, &end);
    gtk_text_buffer_insert(buffer, &end, text, -1);
    gtk_text_buffer_insert(buffer, &end, "\n", -1);
}

// Helper: Clear scheduler output
void clear_sched_output() {
    GtkTextBuffer *buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(widgets.sched_output));
    gtk_text_buffer_set_text(buffer, "", -1);
}

// Helper: Refresh process table display
void refresh_process_table() {
    GtkListStore *store = (GtkListStore*)gtk_tree_view_get_model(GTK_TREE_VIEW(widgets.process_tree));
    gtk_list_store_clear(store);
    
    for (int i = 0; i < process_count; i++) {
        GtkTreeIter iter;
        gtk_list_store_append(store, &iter);
        gtk_list_store_set(store, &iter,
            0, process_table[i].pid,
            1, process_table[i].name,
            2, process_table[i].priority,
            3, process_table[i].burst_time,
            4, process_table[i].memory_required,
            5, state_to_string(process_table[i].state),
            -1);
    }
}

// Helper: Refresh resource display (Banker's Algorithm view)

// Helper: Refresh resource display (clean version with uniform spacing)
void refresh_resource_display() {
    GtkTextBuffer *buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(widgets.resource_text));
    gtk_text_buffer_set_text(buffer, "", -1);
    
    char display_text[8192] = {0};
    char line[256];
    
    strcat(display_text, "=== RESOURCE ALLOCATION (Banker's Algorithm) ===\n\n");
    
    // Allocation
    strcat(display_text, "ALLOCATION (Currently Holding):\n");
    sprintf(line, "  %-15s %-10s %-8s %-12s\n", "Process", "Vehicles", "Radios", "Kits");
    strcat(display_text, line);
    strcat(display_text, "  ---------------------------------------------\n");
    
    for (int i = 0; i < process_count; i++) {
        int idx = process_table[i].pid - 101;
        if (idx >= 0 && idx < MAX_PROCESSES) {
            sprintf(line, "  %-15s %-10d %-8d %-12d\n", 
                process_table[i].name,
                allocation[idx][0], allocation[idx][1], allocation[idx][2]);
            strcat(display_text, line);
        }
    }
    
    // Max Need
    strcat(display_text, "\nMAXIMUM NEED:\n");
    sprintf(line, "  %-15s %-10s %-8s %-12s\n", "Process", "Vehicles", "Radios", "Kits");
    strcat(display_text, line);
    strcat(display_text, "  ---------------------------------------------\n");
    
    for (int i = 0; i < process_count; i++) {
        int idx = process_table[i].pid - 101;
        if (idx >= 0 && idx < MAX_PROCESSES) {
            sprintf(line, "  %-15s %-10d %-8d %-12d\n",
                process_table[i].name,
                max_need[idx][0], max_need[idx][1], max_need[idx][2]);
            strcat(display_text, line);
        }
    }
    
    // Remaining Need
    strcat(display_text, "\nREMAINING NEED (Max - Allocation):\n");
    sprintf(line, "  %-15s %-10s %-8s %-12s\n", "Process", "Vehicles", "Radios", "Kits");
    strcat(display_text, line);
    strcat(display_text, "  ---------------------------------------------\n");
    
    for (int i = 0; i < process_count; i++) {
        int idx = process_table[i].pid - 101;
        if (idx >= 0 && idx < MAX_PROCESSES) {
            sprintf(line, "  %-15s %-10d %-8d %-12d\n",
                process_table[i].name,
                max_need[idx][0] - allocation[idx][0],
                max_need[idx][1] - allocation[idx][1],
                max_need[idx][2] - allocation[idx][2]);
            strcat(display_text, line);
        }
    }
    
    // Available
    strcat(display_text, "\nAVAILABLE RESOURCES:\n");
    sprintf(line, "  Vehicles: %d | Radios: %d | Medical Kits: %d\n", available[0], available[1], available[2]);
    strcat(display_text, line);
    
    // System State
    strcat(display_text, "\nSYSTEM STATE: ");
    if (is_safe_state()) {
        strcat(display_text, "SAFE - No deadlock risk\n");
    } else {
        strcat(display_text, "UNSAFE - Deadlock risk detected!\n");
    }
    
    GtkTextIter end;
    gtk_text_buffer_get_end_iter(buffer, &end);
    gtk_text_buffer_insert(buffer, &end, display_text, -1);
}

// Helper: Refresh memory display (with proper spacing)
void refresh_memory_display() {
    GtkTextBuffer *buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(widgets.memory_text));
    gtk_text_buffer_set_text(buffer, "", -1);
    
    char display_text[16384] = {0};
    char line[256];
    
    strcat(display_text, "=== MEMORY MAP ===\n\n");
    strcat(display_text, "  Status     Size(KB)    Address      PID\n");
    strcat(display_text, "  --------------------------------------\n");
    
    MemoryBlock *current = memory_list;
    int free_mem = 0;
    
    while (current != NULL) {
        sprintf(line, "  %-8s %-10d %-10d    %-8d\n", 
            current->is_free ? "FREE" : "USED", 
            current->size, 
            current->start_addr, 
            current->is_free ? -1 : current->pid);
        strcat(display_text, line);
        
        if (current->is_free) {
            free_mem += current->size;
        }
        current = current->next;
    }
    
    strcat(display_text, "  --------------------------------------\n");
    sprintf(line, "  Total Free: %d KB    |    Total Used: %d KB\n", free_mem, (2*1024) - free_mem);
    strcat(display_text, line);
    
    GtkTextIter end;
    gtk_text_buffer_get_end_iter(buffer, &end);
    gtk_text_buffer_insert(buffer, &end, display_text, -1);
}

// Helper: Refresh log display
// Helper: Refresh log display (clean version with uniform spacing)
void refresh_log_display() {
    GtkTextBuffer *buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(widgets.log_text));
    gtk_text_buffer_set_text(buffer, "", -1);
    
    FILE* file = fopen(LOG_FILE, "r");
    if (file == NULL) {
        GtkTextIter end;
        gtk_text_buffer_get_end_iter(buffer, &end);
        gtk_text_buffer_insert(buffer, &end, "No log file found. No events have been logged yet.\n", -1);
        return;
    }
    
    char display_text[65536] = {0};
    char line[512];
    int line_count = 0;
    
    strcat(display_text, "=== SYSTEM LOG ===\n\n");
    
    while (fgets(line, sizeof(line), file) != NULL) {
        // Remove trailing newline if present
        size_t len = strlen(line);
        if (len > 0 && line[len-1] == '\n') {
            line[len-1] = '\0';
        }
        strcat(display_text, "  ");
        strcat(display_text, line);
        strcat(display_text, "\n");
        line_count++;
    }
    
    if (line_count == 0) {
        strcat(display_text, "  Log file is empty.\n");
    }
    
    strcat(display_text, "\n");
    strcat(display_text, "---\n");
    char count_msg[100];
    sprintf(count_msg, "  Total log entries: %d\n", line_count);
    strcat(display_text, count_msg);
    
    fclose(file);
    
    GtkTextIter end;
    gtk_text_buffer_get_end_iter(buffer, &end);
    gtk_text_buffer_insert(buffer, &end, display_text, -1);
}

// ========== Process Management Callbacks ==========
void on_create_process(GtkWidget *widget, gpointer data) {
    GtkWidget *dialog = gtk_dialog_new_with_buttons("Create Process",
        GTK_WINDOW(data), GTK_DIALOG_MODAL, "_Create", GTK_RESPONSE_ACCEPT, "_Cancel", GTK_RESPONSE_REJECT, NULL);
    
    GtkWidget *content = gtk_dialog_get_content_area(GTK_DIALOG(dialog));
    gtk_box_set_spacing(GTK_BOX(content), 10);
    
    GtkWidget *name_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    GtkWidget *ambulance_radio = gtk_radio_button_new_with_label(NULL, "AMBULANCE");
    GtkWidget *police_radio = gtk_radio_button_new_with_label_from_widget(GTK_RADIO_BUTTON(ambulance_radio), "POLICE UNIT");
    GtkWidget *fire_radio = gtk_radio_button_new_with_label_from_widget(GTK_RADIO_BUTTON(ambulance_radio), "FIRE BRIGADE");
    gtk_box_pack_start(GTK_BOX(name_box), ambulance_radio, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(name_box), police_radio, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(name_box), fire_radio, FALSE, FALSE, 0);
    
    GtkWidget *priority_spin = gtk_spin_button_new_with_range(1, 3, 1);
    GtkWidget *burst_spin = gtk_spin_button_new_with_range(1, 100, 1);
    GtkWidget *memory_spin = gtk_spin_button_new_with_range(1, 2046, 1);
    
    GtkWidget *grid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(grid), 10);
    gtk_grid_set_column_spacing(GTK_GRID(grid), 10);
    
    gtk_grid_attach(GTK_GRID(grid), gtk_label_new("Task Type:"), 0, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), name_box, 1, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), gtk_label_new("Priority (1=Highest):"), 0, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), priority_spin, 1, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), gtk_label_new("Response Time (ms):"), 0, 2, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), burst_spin, 1, 2, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), gtk_label_new("Memory Required (KB):"), 0, 3, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), memory_spin, 1, 3, 1, 1);
    
    gtk_container_add(GTK_CONTAINER(content), grid);
    gtk_widget_show_all(dialog);
    
    if (gtk_dialog_run(GTK_DIALOG(dialog)) == GTK_RESPONSE_ACCEPT) {
        const char* name;
        if (gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(ambulance_radio)))
            name = "AMBULANCE";
        else if (gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(police_radio)))
            name = "POLICE UNIT";
        else
            name = "FIRE BRIGADE";
        
        int priority = gtk_spin_button_get_value(GTK_SPIN_BUTTON(priority_spin));
        int burst = gtk_spin_button_get_value(GTK_SPIN_BUTTON(burst_spin));
        int memory = gtk_spin_button_get_value(GTK_SPIN_BUTTON(memory_spin));
        
        // Validate memory range (though spin button already does this, keep for safety)
        if (memory < 1 || memory > 2046) {
            show_error_dialog(GTK_WINDOW(dialog), "Invalid Memory", 
                "Memory must be between 1 KB and 2046 KB.\nPlease enter a valid value.");
            gtk_widget_destroy(dialog);
            return;
        }
        
        if (process_count >= MAX_PROCESSES) {
            char max_proc_msg[200];
            sprintf(max_proc_msg, "Cannot create more processes.\nMaximum processes: %d", MAX_PROCESSES);
            show_error_dialog(GTK_WINDOW(dialog), "Process Table Full", max_proc_msg);
            gtk_widget_destroy(dialog);
            return;
        }
        
        int pid = create_process_with_params(name, priority, burst, memory);
        if (pid != -1) {
            char msg[256];
            sprintf(msg, "✓ Process %s created with PID %d (State: NEW)", name, pid);
            append_output(msg);
            refresh_process_table();
            refresh_resource_display();
            show_info_dialog(GTK_WINDOW(dialog), "Success", msg);
        } else {
            show_error_dialog(GTK_WINDOW(dialog), "Creation Failed", 
                "Failed to create process. Process table may be full.");
            append_output("✗ Failed to create process: Table full");
        }
    }
    gtk_widget_destroy(dialog);
}

void on_terminate_process(GtkWidget *widget, gpointer data) {
    GtkWidget *dialog = gtk_dialog_new_with_buttons("Terminate Process",
        GTK_WINDOW(data), GTK_DIALOG_MODAL, "_Terminate", GTK_RESPONSE_ACCEPT, "_Cancel", GTK_RESPONSE_REJECT, NULL);
    
    GtkWidget *content = gtk_dialog_get_content_area(GTK_DIALOG(dialog));
    GtkWidget *pid_spin = gtk_spin_button_new_with_range(101, 100 + MAX_PROCESSES, 1);
    gtk_container_add(GTK_CONTAINER(content), gtk_label_new("Enter PID to terminate:"));
    gtk_container_add(GTK_CONTAINER(content), pid_spin);
    gtk_widget_show_all(dialog);
    
    if (gtk_dialog_run(GTK_DIALOG(dialog)) == GTK_RESPONSE_ACCEPT) {
        int pid = gtk_spin_button_get_value(GTK_SPIN_BUTTON(pid_spin));
        
        // Validate PID range
        if (pid < 101 || pid > 100 + MAX_PROCESSES) {
            char msg[200];
            sprintf(msg, "PID %d is invalid.\nValid PID range: 101-%d", pid, 100 + MAX_PROCESSES);
            show_error_dialog(GTK_WINDOW(dialog), "Invalid PID", msg);
            gtk_widget_destroy(dialog);
            return;
        }
        
        terminate_process(pid);
        char msg[100];
        sprintf(msg, "✓ Process %d terminated", pid);
        append_output(msg);
        refresh_process_table();
        refresh_resource_display();
        refresh_memory_display();
    }
    gtk_widget_destroy(dialog);
}

void on_suspend_process(GtkWidget *widget, gpointer data) {
    GtkWidget *dialog = gtk_dialog_new_with_buttons("Suspend Process",
        GTK_WINDOW(data), GTK_DIALOG_MODAL, "_Suspend", GTK_RESPONSE_ACCEPT, "_Cancel", GTK_RESPONSE_REJECT, NULL);
    
    GtkWidget *content = gtk_dialog_get_content_area(GTK_DIALOG(dialog));
    GtkWidget *pid_spin = gtk_spin_button_new_with_range(101, 100 + MAX_PROCESSES, 1);
    gtk_container_add(GTK_CONTAINER(content), gtk_label_new("Enter PID to suspend:"));
    gtk_container_add(GTK_CONTAINER(content), pid_spin);
    gtk_widget_show_all(dialog);
    
    if (gtk_dialog_run(GTK_DIALOG(dialog)) == GTK_RESPONSE_ACCEPT) {
        int pid = gtk_spin_button_get_value(GTK_SPIN_BUTTON(pid_spin));
        
        // Validate PID range
        if (pid < 101 || pid > 100 + MAX_PROCESSES) {
            char msg[200];
            sprintf(msg, "PID %d is invalid.\nValid PID range: 101-%d", pid, 100 + MAX_PROCESSES);
            show_error_dialog(GTK_WINDOW(dialog), "Invalid PID", msg);
            gtk_widget_destroy(dialog);
            return;
        }
        
        suspend_process(pid);
        char msg[100];
        sprintf(msg, "✓ Process %d suspended (State: WAITING)", pid);
        append_output(msg);
        refresh_process_table();
    }
    gtk_widget_destroy(dialog);
}

void on_resume_process(GtkWidget *widget, gpointer data) {
    GtkWidget *dialog = gtk_dialog_new_with_buttons("Resume Process",
        GTK_WINDOW(data), GTK_DIALOG_MODAL, "_Resume", GTK_RESPONSE_ACCEPT, "_Cancel", GTK_RESPONSE_REJECT, NULL);
    
    GtkWidget *content = gtk_dialog_get_content_area(GTK_DIALOG(dialog));
    GtkWidget *pid_spin = gtk_spin_button_new_with_range(101, 100 + MAX_PROCESSES, 1);
    gtk_container_add(GTK_CONTAINER(content), gtk_label_new("Enter PID to resume:"));
    gtk_container_add(GTK_CONTAINER(content), pid_spin);
    gtk_widget_show_all(dialog);
    
    if (gtk_dialog_run(GTK_DIALOG(dialog)) == GTK_RESPONSE_ACCEPT) {
        int pid = gtk_spin_button_get_value(GTK_SPIN_BUTTON(pid_spin));
        
        // Validate PID range
        if (pid < 101 || pid > 100 + MAX_PROCESSES) {
            char msg[200];
            sprintf(msg, "PID %d is invalid.\nValid PID range: 101-%d", pid, 100 + MAX_PROCESSES);
            show_error_dialog(GTK_WINDOW(dialog), "Invalid PID", msg);
            gtk_widget_destroy(dialog);
            return;
        }
        
        resume_process(pid);
        char msg[100];
        sprintf(msg, "✓ Process %d resumed (State: READY)", pid);
        append_output(msg);
        refresh_process_table();
    }
    gtk_widget_destroy(dialog);
}

// ========== Resource Management Callbacks (Banker's Algorithm) ==========
void on_view_resources(GtkWidget *widget, gpointer data) {
    refresh_resource_display();
    append_output("Resource table refreshed - Banker's Algorithm safety check performed");
}

void on_request_resources(GtkWidget *widget, gpointer data) {
    GtkWidget *dialog = gtk_dialog_new_with_buttons("Request Resources (Banker's Algorithm)",
        GTK_WINDOW(data), GTK_DIALOG_MODAL, "_Request", GTK_RESPONSE_ACCEPT, "_Cancel", GTK_RESPONSE_REJECT, NULL);
    
    GtkWidget *content = gtk_dialog_get_content_area(GTK_DIALOG(dialog));
    gtk_box_set_spacing(GTK_BOX(content), 10);
    
    GtkWidget *grid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(grid), 10);
    gtk_grid_set_column_spacing(GTK_GRID(grid), 10);
    
    GtkWidget *pid_spin = gtk_spin_button_new_with_range(101, 100 + MAX_PROCESSES, 1);
    
    // Create a frame for Max Needs
    GtkWidget *max_frame = gtk_frame_new("Maximum Needs (Set these first)");
    GtkWidget *max_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_container_add(GTK_CONTAINER(max_frame), max_box);
    
    GtkWidget *max_vehicles = gtk_spin_button_new_with_range(0, 10, 1);
    GtkWidget *max_radios = gtk_spin_button_new_with_range(0, 10, 1);
    GtkWidget *max_kits = gtk_spin_button_new_with_range(0, 10, 1);
    
    gtk_box_pack_start(GTK_BOX(max_box), gtk_label_new("Vehicles:"), FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(max_box), max_vehicles, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(max_box), gtk_label_new("Radios:"), FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(max_box), max_radios, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(max_box), gtk_label_new("Medical Kits:"), FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(max_box), max_kits, FALSE, FALSE, 0);
    
    // Create a frame for Request
    GtkWidget *req_frame = gtk_frame_new("Request Resources");
    GtkWidget *req_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_container_add(GTK_CONTAINER(req_frame), req_box);
    
    GtkWidget *req_vehicles = gtk_spin_button_new_with_range(0, 10, 1);
    GtkWidget *req_radios = gtk_spin_button_new_with_range(0, 10, 1);
    GtkWidget *req_kits = gtk_spin_button_new_with_range(0, 10, 1);
    
    gtk_box_pack_start(GTK_BOX(req_box), gtk_label_new("Vehicles:"), FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(req_box), req_vehicles, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(req_box), gtk_label_new("Radios:"), FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(req_box), req_radios, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(req_box), gtk_label_new("Medical Kits:"), FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(req_box), req_kits, FALSE, FALSE, 0);
    
    // Layout
    gtk_grid_attach(GTK_GRID(grid), gtk_label_new("PID:"), 0, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), pid_spin, 1, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), max_frame, 0, 1, 2, 1);
    gtk_grid_attach(GTK_GRID(grid), req_frame, 0, 2, 2, 1);
    
    gtk_container_add(GTK_CONTAINER(content), grid);
    gtk_widget_show_all(dialog);
    
    if (gtk_dialog_run(GTK_DIALOG(dialog)) == GTK_RESPONSE_ACCEPT) {
        int pid = gtk_spin_button_get_value(GTK_SPIN_BUTTON(pid_spin));
        
        // Validate PID range
        if (pid < 101 || pid > 100 + MAX_PROCESSES) {
            char msg[200];
            sprintf(msg, "PID %d is invalid.\nValid PID range: 101-%d", pid, 100 + MAX_PROCESSES);
            show_error_dialog(GTK_WINDOW(dialog), "Invalid PID", msg);
            gtk_widget_destroy(dialog);
            return;
        }
        
        // Get Max Needs values
        int max_veh = gtk_spin_button_get_value(GTK_SPIN_BUTTON(max_vehicles));
        int max_rad = gtk_spin_button_get_value(GTK_SPIN_BUTTON(max_radios));
        int max_kit = gtk_spin_button_get_value(GTK_SPIN_BUTTON(max_kits));
        
        // Get Request values
        int request[3] = {
            gtk_spin_button_get_value(GTK_SPIN_BUTTON(req_vehicles)),
            gtk_spin_button_get_value(GTK_SPIN_BUTTON(req_radios)),
            gtk_spin_button_get_value(GTK_SPIN_BUTTON(req_kits))
        };
        
        int proc_index = pid - 101;
        
        // Check if process exists
        int process_exists = 0;
        for (int i = 0; i < process_count; i++) {
            if (process_table[i].pid == pid) {
                process_exists = 1;
                break;
            }
        }
        
        if (!process_exists) {
            char msg[200];
            sprintf(msg, "Process PID %d not found in process table.\nPlease check the PID and try again.", pid);
            show_error_dialog(GTK_WINDOW(dialog), "Process Not Found", msg);
            gtk_widget_destroy(dialog);
            return;
        }
        
        // Set max needs
        if (proc_index >= 0 && proc_index < MAX_PROCESSES) {
            max_need[proc_index][0] = max_veh;
            max_need[proc_index][1] = max_rad;
            max_need[proc_index][2] = max_kit;
            
            char max_msg[200];
            sprintf(max_msg, "✓ Maximum needs set for PID %d: V=%d R=%d K=%d", pid, max_veh, max_rad, max_kit);
            append_output(max_msg);
        }
        
        // Request resources
        int result = request_resources(pid, request);
        char msg[512];
        if (result == 0) {
            sprintf(msg, "✓ RESOURCE REQUEST GRANTED: PID %d received [%d, %d, %d]\nSystem remains SAFE", 
                pid, request[0], request[1], request[2]);
            show_info_dialog(GTK_WINDOW(dialog), "Request Granted", msg);
        } else if (result == -1) {
            sprintf(msg, "PID %d is out of bounds.\nValid PID range: 101-%d", pid, 100 + MAX_PROCESSES);
            show_error_dialog(GTK_WINDOW(dialog), "Invalid PID", msg);
        } else if (result == -2) {
            sprintf(msg, "Process PID %d not found in process table.\nPlease check the PID and try again.", pid);
            show_error_dialog(GTK_WINDOW(dialog), "Process Not Found", msg);
        } else if (result == -3) {
            sprintf(msg, "Maximum needs not set for PID %d.\nPlease declare maximum resource needs first.", pid);
            show_error_dialog(GTK_WINDOW(dialog), "Max Needs Required", msg);
        } else if (result == -4) {
            sprintf(msg, "Request exceeds maximum need for PID %d.\nRequest: [%d, %d, %d]\nMaximum: [%d, %d, %d]",
                pid, request[0], request[1], request[2],
                max_need[proc_index][0], max_need[proc_index][1], max_need[proc_index][2]);
            show_error_dialog(GTK_WINDOW(dialog), "Request Denied", msg);
        } else if (result == -5) {
            sprintf(msg, "Insufficient resources available for PID %d.\nRequest: [%d, %d, %d]\nAvailable: [%d, %d, %d]\nProcess must wait.",
                pid, request[0], request[1], request[2], available[0], available[1], available[2]);
            show_error_dialog(GTK_WINDOW(dialog), "Insufficient Resources", msg);
        } else if (result == -6) {
            sprintf(msg, "Granting request for PID %d would cause a DEADLOCK!\nRequest denied to maintain system safety.", pid);
            show_error_dialog(GTK_WINDOW(dialog), "Deadlock Risk", msg);
        }
        append_output(msg);
        refresh_resource_display();
    }
    gtk_widget_destroy(dialog);
}

// ========== Log Management Callbacks ==========
void on_refresh_logs(GtkWidget *widget, gpointer data) {
    refresh_log_display();
    append_output("System log refreshed");
}

void on_clear_logs(GtkWidget *widget, gpointer data) {
    GtkWidget *dialog = gtk_message_dialog_new(GTK_WINDOW(data),
        GTK_DIALOG_MODAL, GTK_MESSAGE_QUESTION, GTK_BUTTONS_YES_NO,
        "Clear all system logs?");
    
    if (gtk_dialog_run(GTK_DIALOG(dialog)) == GTK_RESPONSE_YES) {
        clear_log();
        append_output("✓ System logs cleared");
        refresh_log_display();
    }
    gtk_widget_destroy(dialog);
}

// ========== Memory Management Callbacks ==========
void on_view_memory(GtkWidget *widget, gpointer data) {
    refresh_memory_display();
    append_output("Memory map refreshed - Current memory status displayed above");
}

void on_allocate_memory(GtkWidget *widget, gpointer data) {
    int has_new_process = 0;
    for (int i = 0; i < process_count; i++) {
        if (process_table[i].state == NEW) {
            has_new_process = 1;
            break;
        }
    }
    
    if (!has_new_process) {
        show_error_dialog(GTK_WINDOW(data), "No Process Available", 
            "No processes in NEW state to allocate memory to.\nPlease create a new process first.");
        return;
    }
    
    GtkWidget *dialog = gtk_dialog_new_with_buttons("Allocate Memory",
        GTK_WINDOW(data), GTK_DIALOG_MODAL, "_Allocate", GTK_RESPONSE_ACCEPT, "_Cancel", GTK_RESPONSE_REJECT, NULL);
    
    GtkWidget *content = gtk_dialog_get_content_area(GTK_DIALOG(dialog));
    gtk_box_set_spacing(GTK_BOX(content), 10);
    
    GtkWidget *grid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(grid), 10);
    gtk_grid_set_column_spacing(GTK_GRID(grid), 10);
    
    GtkWidget *pid_spin = gtk_spin_button_new_with_range(101, 100 + MAX_PROCESSES, 1);
    
    GtkWidget *strategy_combo = gtk_combo_box_text_new();
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(strategy_combo), "First Fit");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(strategy_combo), "Best Fit");
    gtk_combo_box_set_active(GTK_COMBO_BOX(strategy_combo), 0);
    
    gtk_grid_attach(GTK_GRID(grid), gtk_label_new("PID:"), 0, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), pid_spin, 1, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), gtk_label_new("Strategy:"), 0, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), strategy_combo, 1, 1, 1, 1);
    
    gtk_container_add(GTK_CONTAINER(content), grid);
    gtk_widget_show_all(dialog);
    
    if (gtk_dialog_run(GTK_DIALOG(dialog)) == GTK_RESPONSE_ACCEPT) {
        int pid = gtk_spin_button_get_value(GTK_SPIN_BUTTON(pid_spin));
        
        // Validate PID range
        if (pid < 101 || pid > 100 + MAX_PROCESSES) {
            char msg[200];
            sprintf(msg, "PID %d is invalid.\nValid PID range: 101-%d", pid, 100 + MAX_PROCESSES);
            show_error_dialog(GTK_WINDOW(dialog), "Invalid PID", msg);
            gtk_widget_destroy(dialog);
            return;
        }
        
        int strategy = gtk_combo_box_get_active(GTK_COMBO_BOX(strategy_combo));
        
        int mem_size = -1;
        int process_found = 0;
        for (int i = 0; i < process_count; i++) {
            if (process_table[i].pid == pid) {
                process_found = 1;
                if (process_table[i].state == NEW) {
                    mem_size = process_table[i].memory_required;
                } else {
                    char msg[256];
                    sprintf(msg, "Process %d is not in NEW state.\nCurrent state: %s\nOnly NEW processes can be allocated memory.", 
                            pid, state_to_string(process_table[i].state));
                    show_error_dialog(GTK_WINDOW(dialog), "Invalid State", msg);
                    gtk_widget_destroy(dialog);
                    return;
                }
                break;
            }
        }
        
        if (!process_found) {
            char msg[100];
            sprintf(msg, "Process with PID %d not found.\nPlease check the PID and try again.", pid);
            show_error_dialog(GTK_WINDOW(dialog), "Process Not Found", msg);
            gtk_widget_destroy(dialog);
            return;
        }
        
        set_algorithm(strategy == 0 ? FIRST_FIT : BEST_FIT);
        
        int addr = alloc_memory(pid, mem_size);
        char msg[256];
        if (addr != -1) {
            init_page_table(pid);
            for (int i = 0; i < process_count; i++) {
                if (process_table[i].pid == pid && process_table[i].state == NEW) {
                    process_table[i].state = READY;
                    change_state(pid, READY);
                    break;
                }
            }
            sprintf(msg, "✓ MEMORY ALLOCATED: %d KB to PID %d at address %d\nProcess is now READY", 
                mem_size, pid, addr);
            show_info_dialog(GTK_WINDOW(dialog), "Allocation Success", msg);
        } else {
            sprintf(msg, "Allocation failed for PID %d (%d KB)\nNo suitable memory block found.\nTry a different strategy or free some memory.", 
                    pid, mem_size);
            show_error_dialog(GTK_WINDOW(dialog), "Allocation Failed", msg);
        }
        append_output(msg);
        refresh_memory_display();
        refresh_process_table();
        refresh_resource_display();
    }
    gtk_widget_destroy(dialog);
}

void on_free_memory(GtkWidget *widget, gpointer data) {
    GtkWidget *dialog = gtk_dialog_new_with_buttons("Free Memory",
        GTK_WINDOW(data), GTK_DIALOG_MODAL, "_Free", GTK_RESPONSE_ACCEPT, "_Cancel", GTK_RESPONSE_REJECT, NULL);
    
    GtkWidget *content = gtk_dialog_get_content_area(GTK_DIALOG(dialog));
    GtkWidget *pid_spin = gtk_spin_button_new_with_range(101, 100 + MAX_PROCESSES, 1);
    gtk_container_add(GTK_CONTAINER(content), gtk_label_new("Enter PID to free memory:"));
    gtk_container_add(GTK_CONTAINER(content), pid_spin);
    gtk_widget_show_all(dialog);
    
    if (gtk_dialog_run(GTK_DIALOG(dialog)) == GTK_RESPONSE_ACCEPT) {
        int pid = gtk_spin_button_get_value(GTK_SPIN_BUTTON(pid_spin));
        
        // Validate PID range
        if (pid < 101 || pid > 100 + MAX_PROCESSES) {
            char msg[200];
            sprintf(msg, "PID %d is invalid.\nValid PID range: 101-%d", pid, 100 + MAX_PROCESSES);
            show_error_dialog(GTK_WINDOW(dialog), "Invalid PID", msg);
            gtk_widget_destroy(dialog);
            return;
        }
        
        free_memory(pid);
        
        for (int i = 0; i < process_count; i++) {
            if (process_table[i].pid == pid) {
                process_table[i].state = NEW;
                change_state(pid, NEW);
                break;
            }
        }
        
        char msg[100];
        sprintf(msg, "✓ MEMORY FREED: PID %d - Process returned to NEW state", pid);
        append_output(msg);
        refresh_memory_display();
        refresh_process_table();
    }
    gtk_widget_destroy(dialog);
}

void on_memory_stats(GtkWidget *widget, gpointer data) {
    clear_output();
    append_output("=== MEMORY USAGE STATISTICS ===");
    append_output("");
    
    // Calculate statistics manually for GUI display
    int total_capacity_used = 0;
    int total_actual_used = 0;
    int total_free = 0;
    int num_processes = 0;
    
    MemoryBlock *current = memory_list;
    while (current != NULL) {
        if (current->is_free) {
            total_free += current->size;
        } else {
            total_capacity_used += current->size;
            total_actual_used += current->allocated_size;
            num_processes++;
        }
        current = current->next;
    }
    
    int internal_frag = total_capacity_used - total_actual_used;
    float frag_percent = (total_capacity_used > 0) ? ((float)internal_frag / total_capacity_used) * 100 : 0;
    
    char msg[256];
    sprintf(msg, "Total RAM:           2 MB");
    append_output(msg);
    sprintf(msg, "Actual Used:         %.2f MB (Process payloads)", (float)total_actual_used/1024);
    append_output(msg);
    sprintf(msg, "Wasted (Fragmentation): %.2f MB", (float)internal_frag/1024);
    append_output(msg);
    sprintf(msg, "Free Space:          %.2f MB (Unallocated blocks)", (float)total_free/1024);
    append_output(msg);
    sprintf(msg, "Active Processes:    %d", num_processes);
    append_output(msg);
    sprintf(msg, "Fragmentation Rate:  %.2f%%", frag_percent);
    append_output(msg);
    append_output("");
    append_output("Memory statistics calculated - Check memory map for details");
}

// Draw memory visualization
gboolean draw_memory_map(GtkWidget *widget, cairo_t *cr, gpointer data) {
    int width = gtk_widget_get_allocated_width(widget);
    int height = gtk_widget_get_allocated_height(widget);
    int bar_height = height - 40;
    int y_start = 20;
    
    // Calculate total memory size
    int total_memory = 0;
    MemoryBlock *current = memory_list;
    while (current != NULL) {
        total_memory += current->size;
        current = current->next;
    }
    
    if (total_memory == 0) return FALSE;
    
    // Draw background
    cairo_set_source_rgb(cr, 0.95, 0.95, 0.95);
    cairo_rectangle(cr, 10, y_start, width - 20, bar_height);
    cairo_fill(cr);
    
    // Draw border
    cairo_set_source_rgb(cr, 0.5, 0.5, 0.5);
    cairo_set_line_width(cr, 1);
    cairo_rectangle(cr, 10, y_start, width - 20, bar_height);
    cairo_stroke(cr);
    
    // Draw memory blocks
    int x_offset = 10;
    current = memory_list;
    int block_count = 0;
    
    while (current != NULL && x_offset < width - 10) {
        int block_width = ((float)current->size / total_memory) * (width - 20);
        if (block_width < 2) block_width = 2;
        
        // Choose color based on status
        if (current->is_free) {
            // Free memory - light green
            cairo_set_source_rgb(cr, 0.6, 0.8, 0.6);
        } else {
            // Used memory - different colors based on process name
            int pid = current->pid;
            if (pid >= 101) {
                // Find process name
                char *process_name = "UNKNOWN";
                for (int i = 0; i < process_count; i++) {
                    if (process_table[i].pid == pid) {
                        process_name = process_table[i].name;
                        break;
                    }
                }
                // Color based on process type
                if (strcmp(process_name, "AMBULANCE") == 0) {
                    cairo_set_source_rgb(cr, 0.9, 0.3, 0.3);  // Red
                } else if (strcmp(process_name, "POLICE UNIT") == 0) {
                    cairo_set_source_rgb(cr, 0.2, 0.4, 0.8);  // Blue
                } else if (strcmp(process_name, "FIRE BRIGADE") == 0) {
                    cairo_set_source_rgb(cr, 0.9, 0.6, 0.1);  // Orange
                } else {
                    cairo_set_source_rgb(cr, 0.5, 0.5, 0.5);  // Gray
                }
            } else {
                cairo_set_source_rgb(cr, 0.5, 0.5, 0.5);
            }
        }
        
        // Draw block
        cairo_rectangle(cr, x_offset, y_start, block_width, bar_height);
        cairo_fill(cr);
        
        // Draw border
        cairo_set_source_rgb(cr, 0.3, 0.3, 0.3);
        cairo_rectangle(cr, x_offset, y_start, block_width, bar_height);
        cairo_stroke(cr);
        
        // Draw size label for larger blocks
        if (block_width > 40) {
            char size_label[32];
            sprintf(size_label, "%d KB", current->size);
            cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_NORMAL);
            cairo_set_font_size(cr, 10);
            cairo_set_source_rgb(cr, 0, 0, 0);
            
            cairo_text_extents_t extents;
            cairo_text_extents(cr, size_label, &extents);
            
            double text_x = x_offset + (block_width - extents.width) / 2;
            double text_y = y_start + (bar_height + extents.height) / 2;
            
            cairo_move_to(cr, text_x, text_y);
            cairo_show_text(cr, size_label);
        }
        
        // Draw PID for used blocks
        if (!current->is_free && block_width > 25) {
            char pid_label[16];
            sprintf(pid_label, "P%d", current->pid);
            cairo_set_font_size(cr, 9);
            cairo_set_source_rgb(cr, 1, 1, 1);
            
            cairo_text_extents_t extents;
            cairo_text_extents(cr, pid_label, &extents);
            
            double text_x = x_offset + (block_width - extents.width) / 2;
            double text_y = y_start + bar_height - 5;
            
            cairo_move_to(cr, text_x, text_y);
            cairo_show_text(cr, pid_label);
        }
        
        x_offset += block_width;
        current = current->next;
        block_count++;
    }
    
    // Draw legend
    int legend_y = y_start + bar_height + 10;
    cairo_set_font_size(cr, 10);
    
    // Free
    cairo_set_source_rgb(cr, 0.6, 0.8, 0.6);
    cairo_rectangle(cr, 20, legend_y, 15, 12);
    cairo_fill(cr);
    cairo_set_source_rgb(cr, 0, 0, 0);
    cairo_move_to(cr, 40, legend_y + 10);
    cairo_show_text(cr, "Free");
    
    // Ambulance
    cairo_set_source_rgb(cr, 0.9, 0.3, 0.3);
    cairo_rectangle(cr, 100, legend_y, 15, 12);
    cairo_fill(cr);
    cairo_set_source_rgb(cr, 0, 0, 0);
    cairo_move_to(cr, 120, legend_y + 10);
    cairo_show_text(cr, "Ambulance");
    
    // Police
    cairo_set_source_rgb(cr, 0.2, 0.4, 0.8);
    cairo_rectangle(cr, 200, legend_y, 15, 12);
    cairo_fill(cr);
    cairo_set_source_rgb(cr, 0, 0, 0);
    cairo_move_to(cr, 220, legend_y + 10);
    cairo_show_text(cr, "Police");
    
    // Fire
    cairo_set_source_rgb(cr, 0.9, 0.6, 0.1);
    cairo_rectangle(cr, 280, legend_y, 15, 12);
    cairo_fill(cr);
    cairo_set_source_rgb(cr, 0, 0, 0);
    cairo_move_to(cr, 300, legend_y + 10);
    cairo_show_text(cr, "Fire Brigade");
    
    return FALSE;
}

// Refresh visual memory map
void refresh_visual_memory() {
    if (widgets.memory_canvas != NULL) {
        gtk_widget_queue_draw(widgets.memory_canvas);
    }
}

// ========== Scheduler Callbacks ==========
void on_run_fcfs(GtkWidget *widget, gpointer data) {
    clear_sched_output();
    append_sched_output("╔══════════════════════════════════════════════════════════════════╗");
    append_sched_output("║              FIRST-COME, FIRST-SERVED (FCFS) SCHEDULING          ║");
    append_sched_output("╚══════════════════════════════════════════════════════════════════╝");
    append_sched_output("");
    
    int ready_count = 0;
    for (int i = 0; i < process_count; i++) {
        if (process_table[i].state == READY) {
            ready_count++;
        }
    }
    
    if (ready_count == 0) {
        append_sched_output("❌ No READY processes available for scheduling.");
        append_sched_output("   Please allocate memory to processes first (Memory Management tab).");
        return;
    }
    
    char msg[256]; sprintf(msg, "✓ Found %d READY process(es) to schedule", ready_count); append_sched_output(msg);
    append_sched_output("");
    
    // Save stdout to capture scheduler output
    fflush(stdout);
    run_fcfs();
    
    append_sched_output("");
    append_sched_output("✅ FCFS scheduling completed");
    append_sched_output("   Check terminal for detailed Gantt chart and metrics");
    
    refresh_process_table();
    refresh_memory_display();
    refresh_resource_display();
}

void on_run_priority(GtkWidget *widget, gpointer data) {
    clear_sched_output();
    append_sched_output("╔══════════════════════════════════════════════════════════════════╗");
    append_sched_output("║                    PRIORITY SCHEDULING                           ║");
    append_sched_output("╚══════════════════════════════════════════════════════════════════╝");
    append_sched_output("");
    
    int ready_count = 0;
    for (int i = 0; i < process_count; i++) {
        if (process_table[i].state == READY) {
            ready_count++;
        }
    }
    
    if (ready_count == 0) {
        append_sched_output("❌ No READY processes available for scheduling.");
        append_sched_output("   Please allocate memory to processes first (Memory Management tab).");
        return;
    }
    
    char msg[256]; sprintf(msg, "✓ Found %d READY process(es) to schedule", ready_count); append_sched_output(msg);
    append_sched_output("");
    
    run_priority();
    
    append_sched_output("");
    append_sched_output("✅ Priority scheduling completed");
    append_sched_output("   Check terminal for detailed Gantt chart and metrics");
    
    refresh_process_table();
    refresh_memory_display();
    refresh_resource_display();
}

// Helper: Set monospace font for a text view
void set_monospace_font(GtkTextView *text_view) {
    PangoFontDescription *font_desc = pango_font_description_from_string("Monospace 10");
    gtk_widget_override_font(GTK_WIDGET(text_view), font_desc);
    pango_font_description_free(font_desc);
}

// Helper: Show error dialog
void show_error_dialog(GtkWindow *parent, const char *title, const char *message) {
    GtkWidget *dialog = gtk_message_dialog_new(parent,
        GTK_DIALOG_MODAL, GTK_MESSAGE_ERROR, GTK_BUTTONS_OK,
        "%s", message);
    gtk_window_set_title(GTK_WINDOW(dialog), title);
    gtk_dialog_run(GTK_DIALOG(dialog));
    gtk_widget_destroy(dialog);
}

// Helper: Show info dialog
void show_info_dialog(GtkWindow *parent, const char *title, const char *message) {
    GtkWidget *dialog = gtk_message_dialog_new(parent,
        GTK_DIALOG_MODAL, GTK_MESSAGE_INFO, GTK_BUTTONS_OK,
        "%s", message);
    gtk_window_set_title(GTK_WINDOW(dialog), title);
    gtk_dialog_run(GTK_DIALOG(dialog));
    gtk_widget_destroy(dialog);
}

// Helper: Validate PID is within range
int is_valid_pid(int pid) {
    return (pid >= 101 && pid <= 100 + MAX_PROCESSES);
}

// Apply professional, clean styling to the application
// Apply clean, professional light styling
void apply_styling() {
    GtkCssProvider *provider = gtk_css_provider_new();
    GdkDisplay *display = gdk_display_get_default();
    GdkScreen *screen = gdk_display_get_default_screen(display);
    
    const char *css = 
        // Main window styling
        "window {"
        "   background-color: #fafafa;"
        "}"
        
        // Notebook (tabs) styling
        "notebook {"
        "   background-color: #ffffff;"
        "}"
        "notebook tab {"
        "   background-color: #f0f0f0;"
        "   padding: 10px 20px;"
        "   border: none;"
        "   font-weight: normal;"
        "   color: #555555;"
        "}"
        "notebook tab:checked {"
        "   background-color: #ffffff;"
        "   border-bottom: 2px solid #4a90d9;"
        "   font-weight: 600;"
        "   color: #333333;"
        "}"
        "notebook tab:hover {"
        "   background-color: #e8e8e8;"
        "}"
        
        // Button styling
        "button {"
        "   background-color: #4a90d9;"
        "   color: #ffffff;"
        "   border: none;"
        "   border-radius: 5px;"
        "   padding: 8px 16px;"
        "   font-size: 12px;"
        "   font-weight: 500;"
        "   margin: 2px;"
        "}"
        "button:hover {"
        "   background-color: #5ba0e9;"
        "}"
        "button:active {"
        "   background-color: #3a80c9;"
        "}"
        
        // Frame styling
        "frame {"
        "   border: none;"
        "   background-color: #ffffff;"
        "   margin: 0;"
        "}"
        "frame > border {"
        "   border: none;"
        "}"
        "frame label {"
        "   font-weight: 600;"
        "   padding: 8px 12px;"
        "   background-color: #f8f8f8;"
        "   color: #333333;"
        "   border-bottom: 1px solid #e0e0e0;"
        "}"
        
        // Text view styling
        "textview {"
        "   background-color: #ffffff;"
        "   border: 1px solid #e8e8e8;"
        "   border-radius: 4px;"
        "}"
        "textview text {"
        "   font-family: 'Monospace', 'Courier New', monospace;"
        "   font-size: 11pt;"
        "   background-color: #ffffff;"
        "   color: #2c3e50;"
        "   line-height: 1.4;"
        "}"
        
        // Tree view styling
        "treeview {"
        "   background-color: #ffffff;"
        "   border: 1px solid #e8e8e8;"
        "   color: #333333;"
        "}"
        "treeview viewport {"
        "   background-color: #ffffff;"
        "}"
        "treeview header button {"
        "   background-color: #f8f8f8;"
        "   border: none;"
        "   padding: 8px;"
        "   font-weight: 600;"
        "   color: #555555;"
        "}"
        "treeview:hover {"
        "   background-color: #f5f9ff;"
        "}"
        
        // Entry and spin button styling
        "entry, spinbutton {"
        "   border: 1px solid #d0d0d0;"
        "   border-radius: 4px;"
        "   padding: 6px 8px;"
        "   background-color: #ffffff;"
        "   color: #333333;"
        "}"
        "entry:focus, spinbutton:focus {"
        "   border-color: #4a90d9;"
        "   outline: none;"
        "   box-shadow: 0 0 0 2px rgba(74,144,217,0.2);"
        "}"
        
        // Label styling
        "label {"
        "   color: #333333;"
        "}"
        
        // Scrolled window styling
        "scrolledwindow {"
        "   border: none;"
        "   background-color: #ffffff;"
        "}"
        
        // Paned styling
        "paned {"
        "   background-color: #fafafa;"
        "}"
        
        // Paned separator (the drag bar)
        "paned separator {"
        "   background-color: #e0e0e0;"
        "   min-height: 3px;"
        "}"
        
        // Dialog styling
        "dialog {"
        "   background-color: #ffffff;"
        "}"
        "dialog label {"
        "   color: #333333;"
        "}"
        "dialog button {"
        "   background-color: #e8e8e8;"
        "   color: #333333;"
        "}"
        "dialog button:hover {"
        "   background-color: #d8d8d8;"
        "}"
        
        // Combo box styling
        "combobox {"
        "   background-color: #ffffff;"
        "   color: #333333;"
        "}"
        "combobox button {"
        "   background-color: #ffffff;"
        "   color: #333333;"
        "   border: 1px solid #d0d0d0;"
        "}"
        
        // Message area styling
        ".message-frame {"
        "   border-top: 1px solid #e0e0e0;"
        "   background-color: #f8f8f8;"
        "}"
        "";
    
    gtk_css_provider_load_from_data(provider, css, -1, NULL);
    gtk_style_context_add_provider_for_screen(screen,
        GTK_STYLE_PROVIDER(provider), GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
    
    g_object_unref(provider);
}

// ========== Main GTK Window Setup ==========
void setup_main_window() {
    apply_styling();

    GtkWidget *window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(window), "Emergency Response Centre OS Simulator");
    gtk_window_set_default_size(GTK_WINDOW(window), 1400, 900);
    g_signal_connect(window, "destroy", G_CALLBACK(gtk_main_quit), NULL);
    
    // Create a vertical paned (split pane) for resizable layout
    GtkWidget *vpaned = gtk_paned_new(GTK_ORIENTATION_VERTICAL);
    gtk_container_add(GTK_CONTAINER(window), vpaned);
    
    // Top section - Notebook (tabs)
    GtkWidget *notebook = gtk_notebook_new();
    gtk_paned_pack1(GTK_PANED(vpaned), notebook, TRUE, FALSE);
    
    // === Tab 1: Process Management ===
    GtkWidget *proc_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_container_set_border_width(GTK_CONTAINER(proc_box), 10);
    
    GtkWidget *proc_button_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 5);
    GtkWidget *create_btn = gtk_button_new_with_label("Create Process");
    GtkWidget *suspend_btn = gtk_button_new_with_label("Suspend Process");
    GtkWidget *resume_btn = gtk_button_new_with_label("Resume Process");
    GtkWidget *terminate_btn = gtk_button_new_with_label("Terminate Process");
    
    gtk_box_pack_start(GTK_BOX(proc_button_box), create_btn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(proc_button_box), suspend_btn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(proc_button_box), resume_btn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(proc_button_box), terminate_btn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(proc_box), proc_button_box, FALSE, FALSE, 0);
    
    GtkCellRenderer *renderer;
    GtkTreeViewColumn *col;
    GtkListStore *proc_store = gtk_list_store_new(6, G_TYPE_INT, G_TYPE_STRING, G_TYPE_INT, G_TYPE_INT, G_TYPE_INT, G_TYPE_STRING);
    widgets.process_tree = gtk_tree_view_new_with_model(GTK_TREE_MODEL(proc_store));
    
    renderer = gtk_cell_renderer_text_new();
    col = gtk_tree_view_column_new_with_attributes("PID", renderer, "text", 0, NULL);
    gtk_tree_view_append_column(GTK_TREE_VIEW(widgets.process_tree), col);
    
    col = gtk_tree_view_column_new_with_attributes("Name", renderer, "text", 1, NULL);
    gtk_tree_view_append_column(GTK_TREE_VIEW(widgets.process_tree), col);
    
    col = gtk_tree_view_column_new_with_attributes("Priority", renderer, "text", 2, NULL);
    gtk_tree_view_append_column(GTK_TREE_VIEW(widgets.process_tree), col);
    
    col = gtk_tree_view_column_new_with_attributes("Burst (ms)", renderer, "text", 3, NULL);
    gtk_tree_view_append_column(GTK_TREE_VIEW(widgets.process_tree), col);
    
    col = gtk_tree_view_column_new_with_attributes("Memory (KB)", renderer, "text", 4, NULL);
    gtk_tree_view_append_column(GTK_TREE_VIEW(widgets.process_tree), col);
    
    col = gtk_tree_view_column_new_with_attributes("State", renderer, "text", 5, NULL);
    gtk_tree_view_append_column(GTK_TREE_VIEW(widgets.process_tree), col);
    
    GtkWidget *proc_scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_container_add(GTK_CONTAINER(proc_scroll), widgets.process_tree);
    gtk_box_pack_start(GTK_BOX(proc_box), proc_scroll, TRUE, TRUE, 0);
    
    gtk_notebook_append_page(GTK_NOTEBOOK(notebook), proc_box, gtk_label_new("Process Management"));
    
    // === Tab 2: Resources/Deadlock ===
    GtkWidget *res_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_container_set_border_width(GTK_CONTAINER(res_box), 10);
    
    GtkWidget *res_button_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 5);
    GtkWidget *view_res_btn = gtk_button_new_with_label("Refresh Resource Table");
    GtkWidget *request_res_btn = gtk_button_new_with_label("Request Resources");
    
    gtk_box_pack_start(GTK_BOX(res_button_box), view_res_btn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(res_button_box), request_res_btn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(res_box), res_button_box, FALSE, FALSE, 0);
    
    widgets.resource_text = gtk_text_view_new();
    set_monospace_font(GTK_TEXT_VIEW(widgets.resource_text));
    gtk_text_view_set_editable(GTK_TEXT_VIEW(widgets.resource_text), FALSE);
    gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(widgets.resource_text), GTK_WRAP_WORD);
    GtkWidget *res_scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_container_add(GTK_CONTAINER(res_scroll), widgets.resource_text);
    gtk_box_pack_start(GTK_BOX(res_box), res_scroll, TRUE, TRUE, 0);
    
    gtk_notebook_append_page(GTK_NOTEBOOK(notebook), res_box, gtk_label_new("Resources & Deadlock"));
    
    // === Tab 3: System Log ===
    GtkWidget *log_tab = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_container_set_border_width(GTK_CONTAINER(log_tab), 10);
    
    GtkWidget *log_button_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 5);
    GtkWidget *refresh_log_btn = gtk_button_new_with_label("Refresh Log");
    GtkWidget *clear_logs_btn = gtk_button_new_with_label("Clear Log");
    
    gtk_box_pack_start(GTK_BOX(log_button_box), refresh_log_btn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(log_button_box), clear_logs_btn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(log_tab), log_button_box, FALSE, FALSE, 0);
    
    widgets.log_text = gtk_text_view_new();
    set_monospace_font(GTK_TEXT_VIEW(widgets.log_text));
    gtk_text_view_set_editable(GTK_TEXT_VIEW(widgets.log_text), FALSE);
    gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(widgets.log_text), GTK_WRAP_WORD);
    GtkWidget *log_scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_container_add(GTK_CONTAINER(log_scroll), widgets.log_text);
    gtk_box_pack_start(GTK_BOX(log_tab), log_scroll, TRUE, TRUE, 0);
    
    gtk_notebook_append_page(GTK_NOTEBOOK(notebook), log_tab, gtk_label_new("System Log"));
    
    // === Tab 4: Memory Management ===
    GtkWidget *mem_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_container_set_border_width(GTK_CONTAINER(mem_box), 10);

    // Buttons
    GtkWidget *mem_button_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 5);
    GtkWidget *view_mem_btn = gtk_button_new_with_label("View Memory Map");
    GtkWidget *alloc_mem_btn = gtk_button_new_with_label("Allocate Memory");
    GtkWidget *free_mem_btn = gtk_button_new_with_label("Free Memory");
    GtkWidget *mem_stats_btn = gtk_button_new_with_label("Memory Statistics");

    gtk_box_pack_start(GTK_BOX(mem_button_box), view_mem_btn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(mem_button_box), alloc_mem_btn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(mem_button_box), free_mem_btn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(mem_button_box), mem_stats_btn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(mem_box), mem_button_box, FALSE, FALSE, 0);

    // ADD THIS: Visual memory map (horizontal bar)
    GtkWidget *vis_frame = gtk_frame_new("Visual Memory Map (colored by process type)");
    widgets.memory_canvas = gtk_drawing_area_new();
    gtk_widget_set_size_request(widgets.memory_canvas, -1, 120);
    g_signal_connect(G_OBJECT(widgets.memory_canvas), "draw", G_CALLBACK(draw_memory_map), NULL);
    gtk_container_add(GTK_CONTAINER(vis_frame), widgets.memory_canvas);
    gtk_box_pack_start(GTK_BOX(mem_box), vis_frame, FALSE, FALSE, 0);

    // Text memory map (detailed)
    widgets.memory_text = gtk_text_view_new();
    set_monospace_font(GTK_TEXT_VIEW(widgets.memory_text));
    gtk_text_view_set_editable(GTK_TEXT_VIEW(widgets.memory_text), FALSE);
    gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(widgets.memory_text), GTK_WRAP_WORD);
    gtk_widget_set_size_request(widgets.memory_text, -1, 200);
    GtkWidget *mem_scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_container_add(GTK_CONTAINER(mem_scroll), widgets.memory_text);
    gtk_box_pack_start(GTK_BOX(mem_box), mem_scroll, TRUE, TRUE, 0);

    gtk_notebook_append_page(GTK_NOTEBOOK(notebook), mem_box, gtk_label_new("🧠 Memory Management"));

    // === Tab 5: CPU Scheduler ===
    GtkWidget *sched_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_container_set_border_width(GTK_CONTAINER(sched_box), 10);
    
    GtkWidget *sched_button_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 5);
    GtkWidget *fcfs_btn = gtk_button_new_with_label("Run FCFS");
    GtkWidget *priority_btn = gtk_button_new_with_label("Run Priority");
    
    gtk_box_pack_start(GTK_BOX(sched_button_box), fcfs_btn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(sched_button_box), priority_btn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(sched_box), sched_button_box, FALSE, FALSE, 0);
    
    widgets.sched_output = gtk_text_view_new();
    set_monospace_font(GTK_TEXT_VIEW(widgets.sched_output));
    gtk_text_view_set_editable(GTK_TEXT_VIEW(widgets.sched_output), FALSE);
    gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(widgets.sched_output), GTK_WRAP_WORD);
    GtkWidget *sched_scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_container_add(GTK_CONTAINER(sched_scroll), widgets.sched_output);
    gtk_box_pack_start(GTK_BOX(sched_box), sched_scroll, TRUE, TRUE, 0);
    
    gtk_notebook_append_page(GTK_NOTEBOOK(notebook), sched_box, gtk_label_new("CPU Scheduler"));
    
    // === Bottom Section - Resizable Messages Area ===
    GtkWidget *output_frame = gtk_frame_new("System Messages (Drag the bar above to resize)");
    GtkWidget *output_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
    gtk_container_add(GTK_CONTAINER(output_frame), output_box);
    
    widgets.output_text = gtk_text_view_new();
    set_monospace_font(GTK_TEXT_VIEW(widgets.output_text));
    gtk_text_view_set_editable(GTK_TEXT_VIEW(widgets.output_text), FALSE);
    gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(widgets.output_text), GTK_WRAP_WORD);
    GtkWidget *output_scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_container_add(GTK_CONTAINER(output_scroll), widgets.output_text);
    gtk_box_pack_start(GTK_BOX(output_box), output_scroll, TRUE, TRUE, 0);
    
    // Pack the bottom section into the paned (resizable)
    gtk_paned_pack2(GTK_PANED(vpaned), output_frame, FALSE, TRUE);
    
    // Set initial position - 70% for tabs (630px), 30% for messages (270px) on a 900px window
    gtk_paned_set_position(GTK_PANED(vpaned), 630);
    
    // Connect signals
    g_signal_connect(create_btn, "clicked", G_CALLBACK(on_create_process), window);
    g_signal_connect(suspend_btn, "clicked", G_CALLBACK(on_suspend_process), window);
    g_signal_connect(resume_btn, "clicked", G_CALLBACK(on_resume_process), window);
    g_signal_connect(terminate_btn, "clicked", G_CALLBACK(on_terminate_process), window);
    
    g_signal_connect(view_res_btn, "clicked", G_CALLBACK(on_view_resources), window);
    g_signal_connect(request_res_btn, "clicked", G_CALLBACK(on_request_resources), window);
    
    g_signal_connect(refresh_log_btn, "clicked", G_CALLBACK(on_refresh_logs), window);
    g_signal_connect(clear_logs_btn, "clicked", G_CALLBACK(on_clear_logs), window);
    
    g_signal_connect(view_mem_btn, "clicked", G_CALLBACK(on_view_memory), window);
    g_signal_connect(alloc_mem_btn, "clicked", G_CALLBACK(on_allocate_memory), window);
    g_signal_connect(free_mem_btn, "clicked", G_CALLBACK(on_free_memory), window);
    g_signal_connect(mem_stats_btn, "clicked", G_CALLBACK(on_memory_stats), window);
    
    g_signal_connect(fcfs_btn, "clicked", G_CALLBACK(on_run_fcfs), window);
    g_signal_connect(priority_btn, "clicked", G_CALLBACK(on_run_priority), window);
    
    // Initial refresh
    refresh_process_table();
    refresh_resource_display();
    refresh_memory_display();
    refresh_log_display();
    
    append_output("╔══════════════════════════════════════════════════════════════════╗");
    append_output("║     EMERGENCY RESPONSE CENTRE OS SIMULATOR - INITIALIZED         ║");
    append_output("╚══════════════════════════════════════════════════════════════════╝");
    append_output("");
    append_output("✓ System ready. Use tabs above to manage:");
    append_output("  • Create processes (they start in NEW state)");
    append_output("  • Allocate memory (processes become READY)");
    append_output("  • Request resources (Banker's Algorithm checks safety)");
    append_output("  • Run schedulers (FCFS or Priority)");
    append_output("");
    append_output("TIP: Drag the gray bar above this messages area to resize it!");
    
    gtk_widget_show_all(window);
}

int main(int argc, char *argv[]) {
    gtk_init(&argc, &argv);
    set_deadlock_output_callback(append_output);
    set_memory_output_callback(append_output);
    set_process_output_callback(append_output);
    set_scheduler_output_callback(append_sched_output);
    // Initialize system
    init_logger();
    init_memory();
    init_paging();
    init_resources();
    
    
    setup_main_window();
    gtk_main();
    
    return 0;
}