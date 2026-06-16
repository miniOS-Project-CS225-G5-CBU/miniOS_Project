// gui/main_gtk.c - Complete Professional GUI with Working Scheduler
// Compile: gcc -o os_gui main_gtk.c deadlock.c file_log.c memory.c process.c scheduler.c -I. `pkg-config --cflags --libs gtk+-3.0` -lm

#include <gtk/gtk.h>
#include <pango/pango.h>
#include <stdarg.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "process.h"
#include "deadlock.h"
#include "memory.h"
#include "file_log.h"
#include "scheduler.h"

// Forward declarations
void append_output(const char *text);
void append_output_formatted(const char *format, ...);
void append_sched_output_formatted(const char *format, ...);
void clear_output(void);
void refresh_all_displays(void);
void show_new_process_dialog(GtkWindow *parent);
void show_resource_request_dialog(GtkWindow *parent, int pid);
gboolean draw_memory_map(GtkWidget *widget, cairo_t *cr, gpointer data);
gboolean draw_gantt_chart(GtkWidget *widget, cairo_t *cr, gpointer data);
void on_show_detailed_stats(GtkWidget *widget, gpointer data);

// Global UI handles
typedef struct {
    GtkWidget *window;
    GtkWidget *output_text;
    GtkWidget *process_tree;
    GtkWidget *memory_canvas;
    GtkWidget *memory_level_bar;
    GtkWidget *frag_level_bar;
    GtkWidget *log_text;
    GtkWidget *sched_output;
    GtkWidget *gantt_area;
    GtkWidget *order_tree;
    GtkWidget *used_value_label;
    GtkWidget *free_value_label;
    GtkWidget *frag_value_label;
    GtkWidget *rate_value_label;
    GtkWidget *proc_value_label;
    GtkWidget *cpu_bar;
    GtkWidget *cpu_value;
    GtkWidget *wait_value;
    GtkWidget *turn_value;
    GtkWidget *proc_exec_value;
} AppWidgets;

AppWidgets widgets;
static int gui_ready = 0;

// External scheduler results
extern SchedulingResult last_scheduling_result;

// ========== Helper Functions ==========

void set_monospace_font(GtkTextView *text_view) {
    PangoFontDescription *font_desc = pango_font_description_from_string("Monospace 10");
    gtk_widget_override_font(GTK_WIDGET(text_view), font_desc);
    pango_font_description_free(font_desc);
}

void append_output(const char *text) {
    if (!gui_ready || widgets.output_text == NULL) {
        printf("%s\n", text);
        return;
    }
    GtkTextBuffer *buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(widgets.output_text));
    if (buffer == NULL) return;
    GtkTextIter end;
    gtk_text_buffer_get_end_iter(buffer, &end);
    gtk_text_buffer_insert(buffer, &end, text, -1);
    gtk_text_buffer_insert(buffer, &end, "\n", -1);
    gtk_text_view_scroll_to_iter(GTK_TEXT_VIEW(widgets.output_text), &end, 0, FALSE, 0, 0);
}

void append_output_formatted(const char *format, ...) {
    char buffer[1024];
    va_list args;
    va_start(args, format);
    vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);
    append_output(buffer);
}

void clear_output(void) {
    if (!gui_ready || widgets.output_text == NULL) return;
    GtkTextBuffer *buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(widgets.output_text));
    if (buffer == NULL) return;
    gtk_text_buffer_set_text(buffer, "", -1);
}

void append_sched_output(const char *text) {
    if (!gui_ready || widgets.sched_output == NULL) return;
    GtkTextBuffer *buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(widgets.sched_output));
    if (buffer == NULL) return;
    GtkTextIter end;
    gtk_text_buffer_get_end_iter(buffer, &end);
    gtk_text_buffer_insert(buffer, &end, text, -1);
    gtk_text_buffer_insert(buffer, &end, "\n", -1);
    gtk_text_view_scroll_to_iter(GTK_TEXT_VIEW(widgets.sched_output), &end, 0, FALSE, 0, 0);
}

void clear_sched_output(void) {
    if (!gui_ready || widgets.sched_output == NULL) return;
    GtkTextBuffer *buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(widgets.sched_output));
    if (buffer == NULL) return;
    gtk_text_buffer_set_text(buffer, "", -1);
}

// ========== Update Functions ==========

void refresh_process_table(void) {
    GtkListStore *store = (GtkListStore*)gtk_tree_view_get_model(GTK_TREE_VIEW(widgets.process_tree));
    gtk_list_store_clear(store);
    
    for (int i = 0; i < process_count; i++) {
        GtkTreeIter iter;
        gtk_list_store_append(store, &iter);
        
        char status[50] = "";
        if (process_table[i].state == NEW) {
            sprintf(status, "NEW (Needs Memory)");
        } else if (process_table[i].state == READY) {
            int idx = process_table[i].pid - 101;
            int has_res = 0;
            for (int j = 0; j < NUM_RESOURCES; j++) {
                if (allocation[idx][j] > 0) { has_res = 1; break; }
            }
            if (!has_res) {
                sprintf(status, "READY (Needs Resources)");
            } else {
                sprintf(status, "READY (Ready to Run)");
            }
        } else {
            sprintf(status, "%s", state_to_string(process_table[i].state));
        }
        
        gtk_list_store_set(store, &iter,
            0, process_table[i].pid,
            1, process_table[i].name,
            2, process_table[i].priority,
            3, process_table[i].burst_time,
            4, process_table[i].memory_required,
            5, status,
            -1);
    }
}

void refresh_resource_table(void) {
    // This is now handled by the three-table layout in setup_main_window
    // Update available resources label
    GtkWidget *avail_label = g_object_get_data(G_OBJECT(widgets.window), "avail_label");
    if (avail_label) {
        char avail_text[256];
        sprintf(avail_text, "<span weight='bold' size='large'>Available Resources:</span>  Vehicles: %d  |  Radios: %d  |  Medical Kits: %d",
                available[0], available[1], available[2]);
        gtk_label_set_markup(GTK_LABEL(avail_label), avail_text);
    }
    
    // Update system state label
    GtkWidget *state_label = g_object_get_data(G_OBJECT(widgets.window), "state_label");
    if (state_label) {
        if (is_safe_state()) {
            gtk_label_set_markup(GTK_LABEL(state_label), 
                "<span foreground='#27ae60' weight='bold'>✓ SYSTEM STATE: SAFE - No deadlock risk</span>");
        } else {
            gtk_label_set_markup(GTK_LABEL(state_label), 
                "<span foreground='#e74c3c' weight='bold'>✗ SYSTEM STATE: UNSAFE - Deadlock risk detected!</span>");
        }
    }
    
    // Update allocation, max, need tables
    GtkListStore *alloc_store = g_object_get_data(G_OBJECT(widgets.window), "alloc_store");
    GtkListStore *max_store = g_object_get_data(G_OBJECT(widgets.window), "max_store");
    GtkListStore *need_store = g_object_get_data(G_OBJECT(widgets.window), "need_store");
    
    if (!alloc_store || !max_store || !need_store) return;
    
    gtk_list_store_clear(alloc_store);
    gtk_list_store_clear(max_store);
    gtk_list_store_clear(need_store);
    
    for (int i = 0; i < process_count; i++) {
        int idx = process_table[i].pid - 101;
        if (idx >= 0 && idx < MAX_PROCESSES) {
            GtkTreeIter iter;
            
            // Allocation Table
            gtk_list_store_append(alloc_store, &iter);
            gtk_list_store_set(alloc_store, &iter,
                0, process_table[i].name,
                1, allocation[idx][0],
                2, allocation[idx][1],
                3, allocation[idx][2],
                -1);
            
            // Maximum Need Table
            gtk_list_store_append(max_store, &iter);
            gtk_list_store_set(max_store, &iter,
                0, process_table[i].name,
                1, max_need[idx][0],
                2, max_need[idx][1],
                3, max_need[idx][2],
                -1);
            
            // Remaining Need Table
            gtk_list_store_append(need_store, &iter);
            gtk_list_store_set(need_store, &iter,
                0, process_table[i].name,
                1, max_need[idx][0] - allocation[idx][0],
                2, max_need[idx][1] - allocation[idx][1],
                3, max_need[idx][2] - allocation[idx][2],
                -1);
        }
    }
}

void update_memory_stats_display(void) {
    int total_memory = 0;
    int used_memory = 0;
    int total_capacity_used = 0;
    int total_actual_used = 0;
    int num_processes = 0;
    
    MemoryBlock *current = memory_list;
    while (current != NULL) {
        total_memory += current->size;
        if (!current->is_free) {
            used_memory += current->size;
            total_capacity_used += current->size;
            total_actual_used += current->allocated_size;
            num_processes++;
        }
        current = current->next;
    }
    int free_memory = total_memory - used_memory;
    
    int internal_frag = total_capacity_used - total_actual_used;
    float frag_percent = (total_capacity_used > 0) ? ((float)internal_frag / total_capacity_used) * 100 : 0;
    
    // Update level bars
    if (widgets.memory_level_bar) {
        gtk_level_bar_set_value(GTK_LEVEL_BAR(widgets.memory_level_bar), used_memory);
        gtk_level_bar_set_max_value(GTK_LEVEL_BAR(widgets.memory_level_bar), total_memory);
    }
    
    if (widgets.frag_level_bar) {
        gtk_level_bar_set_value(GTK_LEVEL_BAR(widgets.frag_level_bar), frag_percent);
        gtk_level_bar_set_max_value(GTK_LEVEL_BAR(widgets.frag_level_bar), 100);
    }
    
    // Update labels
    char buffer[64];
    if (widgets.used_value_label) {
        sprintf(buffer, "%d KB (%.1f%%)", used_memory, (float)used_memory / total_memory * 100);
        gtk_label_set_text(GTK_LABEL(widgets.used_value_label), buffer);
    }
    if (widgets.free_value_label) {
        sprintf(buffer, "%d KB (%.1f%%)", free_memory, (float)free_memory / total_memory * 100);
        gtk_label_set_text(GTK_LABEL(widgets.free_value_label), buffer);
    }
    if (widgets.frag_value_label) {
        sprintf(buffer, "%d KB", internal_frag);
        gtk_label_set_text(GTK_LABEL(widgets.frag_value_label), buffer);
    }
    if (widgets.rate_value_label) {
        sprintf(buffer, "%.2f%%", frag_percent);
        gtk_label_set_text(GTK_LABEL(widgets.rate_value_label), buffer);
    }
    if (widgets.proc_value_label) {
        sprintf(buffer, "%d", num_processes);
        gtk_label_set_text(GTK_LABEL(widgets.proc_value_label), buffer);
    }
}

void refresh_memory_display(void) {
    if (widgets.memory_canvas != NULL) {
        gtk_widget_queue_draw(widgets.memory_canvas);
    }
    update_memory_stats_display();
}

void refresh_log_display(void) {
    GtkListStore *log_store = g_object_get_data(G_OBJECT(widgets.window), "log_store");
    if (!log_store) return;
    
    gtk_list_store_clear(log_store);
    
    FILE* file = fopen(LOG_FILE, "r");
    if (file == NULL) {
        GtkTreeIter iter;
        gtk_list_store_append(log_store, &iter);
        gtk_list_store_set(log_store, &iter, 0, "", 1, "No log file found.", -1);
        return;
    }
    
    char line[512];
    int line_count = 0;
    
    while (fgets(line, sizeof(line), file) != NULL) {
        // Remove trailing newline
        size_t len = strlen(line);
        if (len > 0 && line[len-1] == '\n') {
            line[len-1] = '\0';
        }
        
        // Skip empty lines
        if (strlen(line) == 0) {
            continue;
        }
        
        // Parse log line format: [DD/MM/YYYY - HH:MM:SS] Message
        char timestamp[50] = "";
        char message[500] = "";
        
        if (line[0] == '[') {
            char *close_bracket = strchr(line, ']');
            if (close_bracket) {
                int ts_len = close_bracket - line - 1;
                if (ts_len > 0 && ts_len < 50) {
                    strncpy(timestamp, line + 1, ts_len);
                    timestamp[ts_len] = '\0';
                }
                // Copy message (skip the timestamp and the space after it)
                char *msg_start = close_bracket + 2;
                if (msg_start[0] == ' ') msg_start++;
                strncpy(message, msg_start, 499);
                message[499] = '\0';
            } else {
                strncpy(message, line, 499);
                message[499] = '\0';
            }
        } else {
            strncpy(message, line, 499);
            message[499] = '\0';
        }
        
        // Trim any leading/trailing spaces from message
        char *start = message;
        while (*start == ' ') start++;
        char *end = start + strlen(start) - 1;
        while (end > start && (*end == ' ' || *end == '\n')) end--;
        *(end + 1) = '\0';
        
        GtkTreeIter iter;
        gtk_list_store_append(log_store, &iter);
        gtk_list_store_set(log_store, &iter, 0, timestamp, 1, start, -1);
        line_count++;
    }
    
    // Add total log entries at the bottom
    GtkTreeIter iter;
    gtk_list_store_append(log_store, &iter);
    gtk_list_store_set(log_store, &iter, 0, "", 1, "", -1);  // Empty separator row
    
    gtk_list_store_append(log_store, &iter);
    char total_msg[100];
    sprintf(total_msg, "Total log entries: %d", line_count);
    gtk_list_store_set(log_store, &iter, 0, "", 1, total_msg, -1);
    
    fclose(file);
}

void refresh_all_displays(void) {
    refresh_process_table();
    refresh_resource_table();
    refresh_memory_display();
    refresh_log_display();
}

// ========== Draw Memory Map ==========

gboolean draw_memory_map(GtkWidget *widget, cairo_t *cr, gpointer data) {
    int width = gtk_widget_get_allocated_width(widget);
    int height = gtk_widget_get_allocated_height(widget);
    int bar_height = height - 30;
    int y_start = 5;
    
    int block_count = 0;
    MemoryBlock *current = memory_list;
    while (current != NULL) {
        block_count++;
        current = current->next;
    }
    
    if (block_count == 0) return FALSE;
    
    int available_width = width;
    int block_width = available_width / block_count;
    int x_offset = 0;
    current = memory_list;
    
    cairo_set_source_rgb(cr, 0.95, 0.95, 0.95);
    cairo_rectangle(cr, 0, y_start, available_width, bar_height);
    cairo_fill(cr);
    
    cairo_set_source_rgb(cr, 0.7, 0.7, 0.7);
    cairo_set_line_width(cr, 1);
    cairo_rectangle(cr, 0, y_start, available_width, bar_height);
    cairo_stroke(cr);
    
    int block_index = 0;
    while (current != NULL) {
        int current_width = block_width;
        if (block_index == block_count - 1) {
            current_width = available_width - x_offset;
        }
        
        if (current->is_free) {
            cairo_set_source_rgb(cr, 0.6, 0.85, 0.6);
        } else {
            int pid = current->pid;
            if (pid >= 101) {
                char *process_name = "UNKNOWN";
                for (int i = 0; i < process_count; i++) {
                    if (process_table[i].pid == pid) { process_name = process_table[i].name; break; }
                }
                if (strcmp(process_name, "AMBULANCE") == 0) cairo_set_source_rgb(cr, 0.9, 0.3, 0.3);
                else if (strcmp(process_name, "POLICE UNIT") == 0) cairo_set_source_rgb(cr, 0.2, 0.5, 0.9);
                else if (strcmp(process_name, "FIRE BRIGADE") == 0) cairo_set_source_rgb(cr, 0.95, 0.6, 0.1);
                else cairo_set_source_rgb(cr, 0.6, 0.6, 0.7);
            } else {
                cairo_set_source_rgb(cr, 0.6, 0.6, 0.7);
            }
        }
        
        cairo_rectangle(cr, x_offset, y_start, current_width - 1, bar_height);
        cairo_fill(cr);
        cairo_set_source_rgb(cr, 0.5, 0.5, 0.5);
        cairo_rectangle(cr, x_offset, y_start, current_width - 1, bar_height);
        cairo_stroke(cr);
        
        cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
        
        if (current_width >= 35) {
            if (!current->is_free) {
                char label[16];
                sprintf(label, "P%d", current->pid);
                cairo_set_font_size(cr, 9);
                cairo_set_source_rgb(cr, 1, 1, 1);
                cairo_text_extents_t extents;
                cairo_text_extents(cr, label, &extents);
                cairo_move_to(cr, x_offset + (current_width - extents.width)/2, y_start + bar_height/2 + 3);
                cairo_show_text(cr, label);
            } else {
                char label[16];
                sprintf(label, "%dK", current->size);
                cairo_set_font_size(cr, 8);
                cairo_set_source_rgb(cr, 0.2, 0.2, 0.2);
                cairo_text_extents_t extents;
                cairo_text_extents(cr, label, &extents);
                cairo_move_to(cr, x_offset + (current_width - extents.width)/2, y_start + bar_height/2 + 3);
                cairo_show_text(cr, label);
            }
        } else if (current_width >= 20 && !current->is_free) {
            char label[8];
            sprintf(label, "%d", current->pid % 100);
            cairo_set_font_size(cr, 7);
            cairo_set_source_rgb(cr, 1, 1, 1);
            cairo_text_extents_t extents;
            cairo_text_extents(cr, label, &extents);
            cairo_move_to(cr, x_offset + (current_width - extents.width)/2, y_start + bar_height/2 + 3);
            cairo_show_text(cr, label);
        }
        
        x_offset += current_width;
        current = current->next;
        block_index++;
    }
    
    return FALSE;
}

// ========== Draw Gantt Chart ==========

gboolean draw_gantt_chart(GtkWidget *widget, cairo_t *cr, gpointer data) {
    int width = gtk_widget_get_allocated_width(widget);
    int height = gtk_widget_get_allocated_height(widget);
    int bar_height = height - 50;  // Make room for time markers
    int y_start = 10;
    
    if (last_scheduling_result.count == 0) {
        cairo_set_source_rgb(cr, 0.95, 0.95, 0.95);
        cairo_rectangle(cr, 0, y_start, width, bar_height);
        cairo_fill(cr);
        cairo_set_source_rgb(cr, 0.7, 0.7, 0.7);
        cairo_set_line_width(cr, 1);
        cairo_rectangle(cr, 0, y_start, width, bar_height);
        cairo_stroke(cr);
        
        cairo_set_source_rgb(cr, 0.5, 0.5, 0.5);
        cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_NORMAL);
        cairo_set_font_size(cr, 11);
        cairo_move_to(cr, width/2 - 80, y_start + bar_height/2 + 3);
        cairo_show_text(cr, "Run scheduler to see Gantt chart");
        return FALSE;
    }
    
    // Calculate total burst time for proportional widths
    int total_burst = 0;
    for (int i = 0; i < last_scheduling_result.count; i++) {
        total_burst += last_scheduling_result.burst_times[i];
    }
    
    int x_offset = 0;
    int current_time = 0;
    
    // Draw background
    cairo_set_source_rgb(cr, 0.95, 0.95, 0.95);
    cairo_rectangle(cr, 0, y_start, width, bar_height);
    cairo_fill(cr);
    
    cairo_set_source_rgb(cr, 0.7, 0.7, 0.7);
    cairo_set_line_width(cr, 1);
    cairo_rectangle(cr, 0, y_start, width, bar_height);
    cairo_stroke(cr);
    
    // Draw each process block
    for (int i = 0; i < last_scheduling_result.count; i++) {
        // Calculate proportional width based on burst time
        int block_width = ((float)last_scheduling_result.burst_times[i] / total_burst) * width;
        
        // Choose color based on process type
        if (strcmp(last_scheduling_result.process_names[i], "AMBULANCE") == 0) {
            cairo_set_source_rgb(cr, 0.9, 0.3, 0.3);  // Red
        } else if (strcmp(last_scheduling_result.process_names[i], "POLICE UNIT") == 0) {
            cairo_set_source_rgb(cr, 0.2, 0.5, 0.9);  // Blue
        } else if (strcmp(last_scheduling_result.process_names[i], "FIRE BRIGADE") == 0) {
            cairo_set_source_rgb(cr, 0.95, 0.6, 0.1); // Orange
        } else {
            cairo_set_source_rgb(cr, 0.6, 0.6, 0.7);
        }
        
        // Draw block
        cairo_rectangle(cr, x_offset, y_start, block_width - 1, bar_height);
        cairo_fill(cr);
        cairo_set_source_rgb(cr, 0.5, 0.5, 0.5);
        cairo_rectangle(cr, x_offset, y_start, block_width - 1, bar_height);
        cairo_stroke(cr);
        
        // Draw process name inside block
        cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
        cairo_set_font_size(cr, 9);
        cairo_set_source_rgb(cr, 1, 1, 1);
        
        cairo_text_extents_t extents;
        cairo_text_extents(cr, last_scheduling_result.process_names[i], &extents);
        if (extents.width < block_width - 10) {
            cairo_move_to(cr, x_offset + (block_width - extents.width)/2, y_start + bar_height/2 + 3);
            cairo_show_text(cr, last_scheduling_result.process_names[i]);
        }
        
        // Draw time marker at the start of this block
        cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_NORMAL);
        cairo_set_font_size(cr, 8);
        cairo_set_source_rgb(cr, 0, 0, 0);
        
        char time_label[16];
        sprintf(time_label, "%d", current_time);
        cairo_move_to(cr, x_offset - 10, y_start + bar_height + 15);
        cairo_show_text(cr, time_label);
        
        // Draw a tick mark at the start
        cairo_move_to(cr, x_offset, y_start + bar_height + 5);
        cairo_line_to(cr, x_offset, y_start + bar_height + 10);
        cairo_stroke(cr);
        
        x_offset += block_width;
        current_time += last_scheduling_result.burst_times[i];
    }
    
    // Draw final time marker at the end
    cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_NORMAL);
    cairo_set_font_size(cr, 8);
    cairo_set_source_rgb(cr, 0, 0, 0);
    
    char end_label[16];
    sprintf(end_label, "%d", current_time);
    cairo_move_to(cr, x_offset - 10, y_start + bar_height + 15);
    cairo_show_text(cr, end_label);
    
    // Draw final tick mark
    cairo_move_to(cr, x_offset, y_start + bar_height + 5);
    cairo_line_to(cr, x_offset, y_start + bar_height + 10);
    cairo_stroke(cr);
    
    // Draw the timeline line
    cairo_move_to(cr, 0, y_start + bar_height + 5);
    cairo_line_to(cr, width, y_start + bar_height + 5);
    cairo_stroke(cr);
    
    return FALSE;
}

// ========== Detailed Stats Callback ==========

void on_show_detailed_stats(GtkWidget *widget, gpointer data) {
    clear_sched_output();
    append_sched_output("══════════════════════════════════════════════════════════════════");
    append_sched_output("                    MEMORY USAGE STATISTICS");
    append_sched_output("══════════════════════════════════════════════════════════════════");
    
    int total_capacity_used = 0, total_actual_used = 0, total_free = 0, num_processes = 0;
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
    
    append_sched_output_formatted("Total RAM:           2 MB");
    append_sched_output_formatted("Actual Used:         %.2f MB", (float)total_actual_used / 1024);
    append_sched_output_formatted("Fragmentation Loss:  %.2f MB", (float)internal_frag / 1024);
    append_sched_output_formatted("Free Space:          %.2f MB", (float)total_free / 1024);
    append_sched_output_formatted("Active Processes:    %d", num_processes);
    append_sched_output_formatted("Fragmentation Rate:  %.2f%%", frag_percent);
    append_sched_output("══════════════════════════════════════════════════════════════════");
}

void append_sched_output_formatted(const char *format, ...) {
    char buffer[1024];
    va_list args;
    va_start(args, format);
    vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);
    append_sched_output(buffer);
}

// ========== Dialogs ==========

void show_new_process_dialog(GtkWindow *parent) {
    GtkWidget *dialog = gtk_dialog_new_with_buttons("Create New Process",
        parent, GTK_DIALOG_MODAL, "_Create", GTK_RESPONSE_ACCEPT, "_Cancel", GTK_RESPONSE_REJECT, NULL);
    gtk_window_set_default_size(GTK_WINDOW(dialog), 450, 550);
    
    GtkWidget *content = gtk_dialog_get_content_area(GTK_DIALOG(dialog));
    gtk_box_set_spacing(GTK_BOX(content), 10);
    gtk_container_set_border_width(GTK_CONTAINER(content), 15);
    
    GtkWidget *grid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(grid), 10);
    gtk_grid_set_column_spacing(GTK_GRID(grid), 10);
    
    int row = 0;
    
    gtk_grid_attach(GTK_GRID(grid), gtk_label_new("Process Name:"), 0, row, 1, 1);
    GtkWidget *name_combo = gtk_combo_box_text_new();
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(name_combo), "AMBULANCE");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(name_combo), "POLICE UNIT");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(name_combo), "FIRE BRIGADE");
    gtk_combo_box_set_active(GTK_COMBO_BOX(name_combo), 0);
    gtk_grid_attach(GTK_GRID(grid), name_combo, 1, row, 1, 1);
    row++;
    
    gtk_grid_attach(GTK_GRID(grid), gtk_label_new("Priority (1=Highest):"), 0, row, 1, 1);
    GtkWidget *priority_spin = gtk_spin_button_new_with_range(1, 3, 1);
    gtk_grid_attach(GTK_GRID(grid), priority_spin, 1, row, 1, 1);
    row++;
    
    gtk_grid_attach(GTK_GRID(grid), gtk_label_new("Burst Time (ms):"), 0, row, 1, 1);
    GtkWidget *burst_spin = gtk_spin_button_new_with_range(1, 100, 1);
    gtk_grid_attach(GTK_GRID(grid), burst_spin, 1, row, 1, 1);
    row++;
    
    gtk_grid_attach(GTK_GRID(grid), gtk_label_new("Memory Required (KB):"), 0, row, 1, 1);
    GtkWidget *memory_spin = gtk_spin_button_new_with_range(1, 2048, 1);
    gtk_grid_attach(GTK_GRID(grid), memory_spin, 1, row, 1, 1);
    row++;
    
    gtk_box_pack_start(GTK_BOX(content), grid, FALSE, FALSE, 0);
    
    GtkWidget *mem_frame = gtk_frame_new("Memory Allocation Strategy");
    GtkWidget *mem_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_container_set_border_width(GTK_CONTAINER(mem_box), 10);
    GtkWidget *strategy_combo = gtk_combo_box_text_new();
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(strategy_combo), "First Fit");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(strategy_combo), "Best Fit");
    gtk_combo_box_set_active(GTK_COMBO_BOX(strategy_combo), 0);
    gtk_box_pack_start(GTK_BOX(mem_box), gtk_label_new("Strategy:"), FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(mem_box), strategy_combo, FALSE, FALSE, 0);
    gtk_container_add(GTK_CONTAINER(mem_frame), mem_box);
    gtk_box_pack_start(GTK_BOX(content), mem_frame, FALSE, FALSE, 5);
    
    GtkWidget *max_frame = gtk_frame_new("Maximum Resource Needs (Banker's Algorithm)");
    GtkWidget *max_grid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(max_grid), 10);
    gtk_grid_set_column_spacing(GTK_GRID(max_grid), 10);
    gtk_container_set_border_width(GTK_CONTAINER(max_grid), 10);
    
    GtkWidget *max_vehicles = gtk_spin_button_new_with_range(0, 10, 1);
    GtkWidget *max_radios = gtk_spin_button_new_with_range(0, 10, 1);
    GtkWidget *max_kits = gtk_spin_button_new_with_range(0, 10, 1);
    
    gtk_grid_attach(GTK_GRID(max_grid), gtk_label_new("Max Vehicles:"), 0, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(max_grid), max_vehicles, 1, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(max_grid), gtk_label_new("Max Radios:"), 0, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(max_grid), max_radios, 1, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(max_grid), gtk_label_new("Max Medical Kits:"), 0, 2, 1, 1);
    gtk_grid_attach(GTK_GRID(max_grid), max_kits, 1, 2, 1, 1);
    
    gtk_container_add(GTK_CONTAINER(max_frame), max_grid);
    gtk_box_pack_start(GTK_BOX(content), max_frame, FALSE, FALSE, 5);
    
    GtkWidget *req_frame = gtk_frame_new("Initial Resource Request");
    GtkWidget *req_grid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(req_grid), 10);
    gtk_grid_set_column_spacing(GTK_GRID(req_grid), 10);
    gtk_container_set_border_width(GTK_CONTAINER(req_grid), 10);
    
    GtkWidget *req_vehicles = gtk_spin_button_new_with_range(0, 10, 1);
    GtkWidget *req_radios = gtk_spin_button_new_with_range(0, 10, 1);
    GtkWidget *req_kits = gtk_spin_button_new_with_range(0, 10, 1);
    
    gtk_grid_attach(GTK_GRID(req_grid), gtk_label_new("Request Vehicles:"), 0, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(req_grid), req_vehicles, 1, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(req_grid), gtk_label_new("Request Radios:"), 0, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(req_grid), req_radios, 1, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(req_grid), gtk_label_new("Request Medical Kits:"), 0, 2, 1, 1);
    gtk_grid_attach(GTK_GRID(req_grid), req_kits, 1, 2, 1, 1);
    
    gtk_container_add(GTK_CONTAINER(req_frame), req_grid);
    gtk_box_pack_start(GTK_BOX(content), req_frame, FALSE, FALSE, 5);
    
    gtk_widget_show_all(dialog);
    
    if (gtk_dialog_run(GTK_DIALOG(dialog)) == GTK_RESPONSE_ACCEPT) {
        const char* name = gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(name_combo));
        int priority = gtk_spin_button_get_value(GTK_SPIN_BUTTON(priority_spin));
        int burst = gtk_spin_button_get_value(GTK_SPIN_BUTTON(burst_spin));
        int memory = gtk_spin_button_get_value(GTK_SPIN_BUTTON(memory_spin));
        int strategy = gtk_combo_box_get_active(GTK_COMBO_BOX(strategy_combo));
        int max_v = gtk_spin_button_get_value(GTK_SPIN_BUTTON(max_vehicles));
        int max_r = gtk_spin_button_get_value(GTK_SPIN_BUTTON(max_radios));
        int max_k = gtk_spin_button_get_value(GTK_SPIN_BUTTON(max_kits));
        int req_v = gtk_spin_button_get_value(GTK_SPIN_BUTTON(req_vehicles));
        int req_r = gtk_spin_button_get_value(GTK_SPIN_BUTTON(req_radios));
        int req_k = gtk_spin_button_get_value(GTK_SPIN_BUTTON(req_kits));
        
        int pid = create_process_with_params(name, priority, burst, memory);
        if (pid == -1) {
            append_output("✗ Failed to create process - table full");
            gtk_widget_destroy(dialog);
            return;
        }
        append_output_formatted("✓ Process %s created with PID %d", name, pid);
        
        set_algorithm(strategy == 0 ? FIRST_FIT : BEST_FIT);
        int addr = alloc_memory(pid, memory);
        if (addr != -1) {
            init_page_table(pid);
            for (int i = 0; i < process_count; i++) {
                if (process_table[i].pid == pid && process_table[i].state == NEW) {
                    process_table[i].state = READY;
                    change_state(pid, READY);
                    break;
                }
            }
            append_output_formatted("✓ Memory allocated: %d KB", memory);
        } else {
            append_output_formatted("✗ Memory allocation failed for PID %d", pid);
        }
        
        set_max_need(pid, max_v, max_r, max_k);
        append_output("✓ Maximum resource needs set");
        
        int request[3] = {req_v, req_r, req_k};
        int result = request_resources(pid, request);
        if (result == 0) {
            append_output_formatted("✓ Resource request granted: [%d,%d,%d]", req_v, req_r, req_k);
        } else if (result == -6) {
            append_output("✗ Request denied - Would cause deadlock");
        } else if (result == -5) {
            append_output("✗ Request denied - Insufficient resources");
        } else if (result == -4) {
            append_output("✗ Request denied - Exceeds maximum need");
        } else {
            append_output("✗ Resource request failed");
        }
        
        refresh_all_displays();
    }
    gtk_widget_destroy(dialog);
}

void show_resource_request_dialog(GtkWindow *parent, int pid) {
    int proc_idx = pid - 101;
    if (proc_idx < 0 || proc_idx >= MAX_PROCESSES) return;
    
    if (max_need[proc_idx][0] == 0 && max_need[proc_idx][1] == 0 && max_need[proc_idx][2] == 0) {
        append_output_formatted("✗ PID %d has no max needs set. Create a new process instead.", pid);
        return;
    }
    
    GtkWidget *dialog = gtk_dialog_new_with_buttons("Request Additional Resources",
        parent, GTK_DIALOG_MODAL, "_Request", GTK_RESPONSE_ACCEPT, "_Cancel", GTK_RESPONSE_REJECT, NULL);
    gtk_window_set_default_size(GTK_WINDOW(dialog), 400, 320);
    
    GtkWidget *content = gtk_dialog_get_content_area(GTK_DIALOG(dialog));
    gtk_box_set_spacing(GTK_BOX(content), 10);
    gtk_container_set_border_width(GTK_CONTAINER(content), 15);
    
    char title[256];
    sprintf(title, "<span weight='bold'>Process: %s (PID: %d)</span>\nMax Need: V=%d, R=%d, K=%d",
        process_table[proc_idx].name, pid,
        max_need[proc_idx][0], max_need[proc_idx][1], max_need[proc_idx][2]);
    GtkWidget *info_label = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(info_label), title);
    gtk_box_pack_start(GTK_BOX(content), info_label, FALSE, FALSE, 5);
    
    gtk_box_pack_start(GTK_BOX(content), gtk_separator_new(GTK_ORIENTATION_HORIZONTAL), FALSE, FALSE, 5);
    
    GtkWidget *grid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(grid), 10);
    gtk_grid_set_column_spacing(GTK_GRID(grid), 10);
    
    GtkWidget *req_vehicles = gtk_spin_button_new_with_range(0, 10, 1);
    GtkWidget *req_radios = gtk_spin_button_new_with_range(0, 10, 1);
    GtkWidget *req_kits = gtk_spin_button_new_with_range(0, 10, 1);
    
    gtk_grid_attach(GTK_GRID(grid), gtk_label_new("Request Vehicles:"), 0, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), req_vehicles, 1, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), gtk_label_new("Request Radios:"), 0, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), req_radios, 1, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), gtk_label_new("Request Medical Kits:"), 0, 2, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), req_kits, 1, 2, 1, 1);
    
    gtk_box_pack_start(GTK_BOX(content), grid, FALSE, FALSE, 0);
    
    char current[256];
    sprintf(current, "\nCurrent Allocation: V=%d, R=%d, K=%d",
        allocation[proc_idx][0], allocation[proc_idx][1], allocation[proc_idx][2]);
    GtkWidget *current_label = gtk_label_new(current);
    gtk_box_pack_start(GTK_BOX(content), current_label, FALSE, FALSE, 5);
    
    gtk_widget_show_all(dialog);
    
    if (gtk_dialog_run(GTK_DIALOG(dialog)) == GTK_RESPONSE_ACCEPT) {
        int request[3] = {
            gtk_spin_button_get_value(GTK_SPIN_BUTTON(req_vehicles)),
            gtk_spin_button_get_value(GTK_SPIN_BUTTON(req_radios)),
            gtk_spin_button_get_value(GTK_SPIN_BUTTON(req_kits))
        };
        
        int result = request_resources(pid, request);
        if (result == 0) {
            append_output_formatted("✓ Resources granted to PID %d: [%d,%d,%d]", pid, request[0], request[1], request[2]);
        } else if (result == -4) {
            append_output_formatted("✗ Request exceeds maximum need for PID %d", pid);
        } else if (result == -5) {
            append_output_formatted("✗ Insufficient resources available for PID %d", pid);
        } else if (result == -6) {
            append_output_formatted("✗ Request would cause deadlock for PID %d", pid);
        } else {
            append_output_formatted("✗ Resource request failed for PID %d", pid);
        }
        refresh_all_displays();
    }
    gtk_widget_destroy(dialog);
}

// ========== Callbacks ==========

void on_new_process(GtkWidget *widget, gpointer data) {
    show_new_process_dialog(GTK_WINDOW(widgets.window));
}

void on_request_resources(GtkWidget *widget, gpointer data) {
    GtkTreeIter iter;
    GtkTreeModel *model;
    GtkTreeSelection *selection = GTK_TREE_SELECTION(data);
    
    if (gtk_tree_selection_get_selected(selection, &model, &iter)) {
        int pid;
        gtk_tree_model_get(model, &iter, 0, &pid, -1);
        show_resource_request_dialog(GTK_WINDOW(widgets.window), pid);
    }
}

void on_terminate_selected(GtkWidget *widget, gpointer data) {
    GtkTreeIter iter;
    GtkTreeModel *model;
    GtkTreeSelection *selection = GTK_TREE_SELECTION(data);
    
    if (gtk_tree_selection_get_selected(selection, &model, &iter)) {
        int pid;
        gtk_tree_model_get(model, &iter, 0, &pid, -1);
        
        GtkWidget *dialog = gtk_message_dialog_new(GTK_WINDOW(widgets.window),
            GTK_DIALOG_MODAL, GTK_MESSAGE_QUESTION, GTK_BUTTONS_YES_NO,
            "Terminate process PID %d?\nThis will free all memory and resources.", pid);
        
        if (gtk_dialog_run(GTK_DIALOG(dialog)) == GTK_RESPONSE_YES) {
            terminate_process(pid);
            append_output_formatted("✓ Process %d terminated", pid);
            refresh_all_displays();
        }
        gtk_widget_destroy(dialog);
    }
}

void on_suspend_selected(GtkWidget *widget, gpointer data) {
    GtkTreeIter iter;
    GtkTreeModel *model;
    GtkTreeSelection *selection = GTK_TREE_SELECTION(data);
    
    if (gtk_tree_selection_get_selected(selection, &model, &iter)) {
        int pid;
        gtk_tree_model_get(model, &iter, 0, &pid, -1);
        suspend_process(pid);
        append_output_formatted("✓ Process %d suspended", pid);
        refresh_all_displays();
    }
}

void on_resume_selected(GtkWidget *widget, gpointer data) {
    GtkTreeIter iter;
    GtkTreeModel *model;
    GtkTreeSelection *selection = GTK_TREE_SELECTION(data);
    
    if (gtk_tree_selection_get_selected(selection, &model, &iter)) {
        int pid;
        gtk_tree_model_get(model, &iter, 0, &pid, -1);
        resume_process(pid);
        append_output_formatted("✓ Process %d resumed", pid);
        refresh_all_displays();
    }
}

void on_refresh_logs(GtkWidget *widget, gpointer data) {
    refresh_log_display();
    append_output("System log refreshed");
}

void on_clear_logs(GtkWidget *widget, gpointer data) {
    GtkWidget *dialog = gtk_message_dialog_new(GTK_WINDOW(widgets.window),
        GTK_DIALOG_MODAL, GTK_MESSAGE_QUESTION, GTK_BUTTONS_YES_NO,
        "Clear all system logs?");
    if (gtk_dialog_run(GTK_DIALOG(dialog)) == GTK_RESPONSE_YES) {
        clear_log();
        append_output("✓ System logs cleared");
        refresh_log_display();
    }
    gtk_widget_destroy(dialog);
}

void on_run_fcfs(GtkWidget *widget, gpointer data) {
    // Clear previous execution order
    GtkListStore *order_store = g_object_get_data(G_OBJECT(widgets.window), "order_store");
    if (order_store) {
        gtk_list_store_clear(order_store);
    }
    
    // Run the scheduler
    run_fcfs();
    
    // Update execution order table with results
    if (order_store && last_scheduling_result.count > 0) {
        for (int i = 0; i < last_scheduling_result.count; i++) {
            GtkTreeIter iter;
            gtk_list_store_append(order_store, &iter);
            char order_num[8];
            sprintf(order_num, "%d", i + 1);
            gtk_list_store_set(order_store, &iter,
                0, order_num,
                1, last_scheduling_result.process_names[i],
                2, last_scheduling_result.burst_times[i],
                3, last_scheduling_result.priorities[i],
                -1);
        }
    }
    
    // Update metrics
    if (widgets.cpu_bar && last_scheduling_result.count > 0) {
        gtk_level_bar_set_value(GTK_LEVEL_BAR(widgets.cpu_bar), last_scheduling_result.cpu_utilization);
        
        char val[32];
        sprintf(val, "%.1f%%", last_scheduling_result.cpu_utilization);
        gtk_label_set_text(GTK_LABEL(widgets.cpu_value), val);
        
        sprintf(val, "%.2f ms", last_scheduling_result.avg_waiting_time);
        gtk_label_set_text(GTK_LABEL(widgets.wait_value), val);
        
        sprintf(val, "%.2f ms", last_scheduling_result.avg_turnaround_time);
        gtk_label_set_text(GTK_LABEL(widgets.turn_value), val);
        
        sprintf(val, "%d", last_scheduling_result.count);
        gtk_label_set_text(GTK_LABEL(widgets.proc_exec_value), val);
    }
    
    // Refresh Gantt chart
    if (widgets.gantt_area) {
        gtk_widget_queue_draw(widgets.gantt_area);
    }
    
    refresh_all_displays();
}

void on_run_priority(GtkWidget *widget, gpointer data) {
    // Clear previous execution order
    GtkListStore *order_store = g_object_get_data(G_OBJECT(widgets.window), "order_store");
    if (order_store) {
        gtk_list_store_clear(order_store);
    }
    
    // Run the scheduler
    run_priority();
    
    // Update execution order table with results
    if (order_store && last_scheduling_result.count > 0) {
        for (int i = 0; i < last_scheduling_result.count; i++) {
            GtkTreeIter iter;
            gtk_list_store_append(order_store, &iter);
            char order_num[8];
            sprintf(order_num, "%d", i + 1);
            gtk_list_store_set(order_store, &iter,
                0, order_num,
                1, last_scheduling_result.process_names[i],
                2, last_scheduling_result.burst_times[i],
                3, last_scheduling_result.priorities[i],
                -1);
        }
    }
    
    // Update metrics
    if (widgets.cpu_bar && last_scheduling_result.count > 0) {
        gtk_level_bar_set_value(GTK_LEVEL_BAR(widgets.cpu_bar), last_scheduling_result.cpu_utilization);
        
        char val[32];
        sprintf(val, "%.1f%%", last_scheduling_result.cpu_utilization);
        gtk_label_set_text(GTK_LABEL(widgets.cpu_value), val);
        
        sprintf(val, "%.2f ms", last_scheduling_result.avg_waiting_time);
        gtk_label_set_text(GTK_LABEL(widgets.wait_value), val);
        
        sprintf(val, "%.2f ms", last_scheduling_result.avg_turnaround_time);
        gtk_label_set_text(GTK_LABEL(widgets.turn_value), val);
        
        sprintf(val, "%d", last_scheduling_result.count);
        gtk_label_set_text(GTK_LABEL(widgets.proc_exec_value), val);
    }
    
    // Refresh Gantt chart
    if (widgets.gantt_area) {
        gtk_widget_queue_draw(widgets.gantt_area);
    }
    
    refresh_all_displays();
}

// ========== Setup Main Window ==========

void setup_main_window(void) {
    widgets.window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(widgets.window), "Emergency Response Centre OS Simulator");
    gtk_window_set_default_size(GTK_WINDOW(widgets.window), 1400, 900);
    g_signal_connect(widgets.window, "destroy", G_CALLBACK(gtk_main_quit), NULL);
    
    // Create vertical paned FIRST (this creates the resizable divider)
    GtkWidget *vpaned = gtk_paned_new(GTK_ORIENTATION_VERTICAL);
    gtk_container_add(GTK_CONTAINER(widgets.window), vpaned);
    
    // Create notebook for tabs
    GtkWidget *notebook = gtk_notebook_new();
    
    // Pack notebook into TOP section (resize = TRUE, shrink = FALSE)
    gtk_paned_pack1(GTK_PANED(vpaned), notebook, TRUE, FALSE);
    
    // ========== HOME TAB ==========
    GtkWidget *home_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_container_set_border_width(GTK_CONTAINER(home_box), 15);
    
    GtkWidget *welcome_label = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(welcome_label), 
        "<span size='large' weight='bold'>Emergency Response Centre OS Simulator</span>\n\n"
        "<span>This simulator demonstrates Operating System concepts including:</span>\n"
        "  • Process Management (Create, Suspend, Resume, Terminate)\n"
        "  • Memory Management (First Fit, Best Fit, Fragmentation)\n"
        "  • Deadlock Handling (Banker's Algorithm)\n"
        "  • CPU Scheduling (FCFS, Priority)\n\n"
        "<span weight='bold'>Workflow:</span>\n"
        "  1. Click 'New Process' to create a process (sets everything at once)\n"
        "  2. Click 'Request More Resources' to request additional resources\n"
        "  3. Use the 'Scheduler' tab to run processes\n");
    gtk_label_set_justify(GTK_LABEL(welcome_label), GTK_JUSTIFY_LEFT);
    gtk_box_pack_start(GTK_BOX(home_box), welcome_label, FALSE, FALSE, 0);
    
    GtkWidget *proc_frame = gtk_frame_new("Process List");
    GtkWidget *proc_list_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
    gtk_container_add(GTK_CONTAINER(proc_frame), proc_list_box);
    
    GtkListStore *proc_store = gtk_list_store_new(6, G_TYPE_INT, G_TYPE_STRING, G_TYPE_INT, G_TYPE_INT, G_TYPE_INT, G_TYPE_STRING);
    widgets.process_tree = gtk_tree_view_new_with_model(GTK_TREE_MODEL(proc_store));
    
    GtkCellRenderer *renderer = gtk_cell_renderer_text_new();
    gtk_tree_view_append_column(GTK_TREE_VIEW(widgets.process_tree), 
        gtk_tree_view_column_new_with_attributes("PID", renderer, "text", 0, NULL));
    gtk_tree_view_append_column(GTK_TREE_VIEW(widgets.process_tree), 
        gtk_tree_view_column_new_with_attributes("Name", renderer, "text", 1, NULL));
    gtk_tree_view_append_column(GTK_TREE_VIEW(widgets.process_tree), 
        gtk_tree_view_column_new_with_attributes("Priority", renderer, "text", 2, NULL));
    gtk_tree_view_append_column(GTK_TREE_VIEW(widgets.process_tree), 
        gtk_tree_view_column_new_with_attributes("Burst", renderer, "text", 3, NULL));
    gtk_tree_view_append_column(GTK_TREE_VIEW(widgets.process_tree), 
        gtk_tree_view_column_new_with_attributes("Memory(KB)", renderer, "text", 4, NULL));
    gtk_tree_view_append_column(GTK_TREE_VIEW(widgets.process_tree), 
        gtk_tree_view_column_new_with_attributes("Status", renderer, "text", 5, NULL));
    
    GtkWidget *proc_scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_container_add(GTK_CONTAINER(proc_scroll), widgets.process_tree);
    gtk_box_pack_start(GTK_BOX(proc_list_box), proc_scroll, TRUE, TRUE, 0);
    
    GtkTreeSelection *selection = gtk_tree_view_get_selection(GTK_TREE_VIEW(widgets.process_tree));
    
    GtkWidget *action_buttons = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    GtkWidget *new_btn = gtk_button_new_with_label("+ New Process");
    GtkWidget *request_res_btn = gtk_button_new_with_label("Request More Resources");
    GtkWidget *suspend_btn = gtk_button_new_with_label("Suspend");
    GtkWidget *resume_btn = gtk_button_new_with_label("Resume");
    GtkWidget *terminate_btn = gtk_button_new_with_label("Terminate");
    
    g_signal_connect(new_btn, "clicked", G_CALLBACK(on_new_process), NULL);
    g_signal_connect(request_res_btn, "clicked", G_CALLBACK(on_request_resources), selection);
    g_signal_connect(suspend_btn, "clicked", G_CALLBACK(on_suspend_selected), selection);
    g_signal_connect(resume_btn, "clicked", G_CALLBACK(on_resume_selected), selection);
    g_signal_connect(terminate_btn, "clicked", G_CALLBACK(on_terminate_selected), selection);
    
    gtk_box_pack_start(GTK_BOX(action_buttons), new_btn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(action_buttons), request_res_btn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(action_buttons), suspend_btn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(action_buttons), resume_btn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(action_buttons), terminate_btn, FALSE, FALSE, 0);
    
    gtk_box_pack_start(GTK_BOX(proc_list_box), action_buttons, FALSE, FALSE, 5);
    gtk_box_pack_start(GTK_BOX(home_box), proc_frame, TRUE, TRUE, 0);
    
    gtk_notebook_append_page(GTK_NOTEBOOK(notebook), home_box, gtk_label_new("Home"));
    
    // === RESOURCES TAB - Three Tables with Centered Headers and Content ===
    GtkWidget *res_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_container_set_border_width(GTK_CONTAINER(res_box), 10);

    // Available resources label
    GtkWidget *avail_label = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(avail_label), "<span weight='bold' size='large'>Available Resources:</span>  Vehicles: 5  |  Radios: 3  |  Medical Kits: 4");
    gtk_box_pack_start(GTK_BOX(res_box), avail_label, FALSE, FALSE, 5);
    g_object_set_data(G_OBJECT(widgets.window), "avail_label", avail_label);

    // System state label
    GtkWidget *state_label = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(state_label), "<span foreground='#27ae60' weight='bold'>✓ SYSTEM STATE: SAFE - No deadlock risk</span>");
    gtk_box_pack_start(GTK_BOX(res_box), state_label, FALSE, FALSE, 5);
    g_object_set_data(G_OBJECT(widgets.window), "state_label", state_label);

    // Create a horizontal box for the three tables
    GtkWidget *tables_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 15);
    gtk_box_pack_start(GTK_BOX(res_box), tables_box, TRUE, TRUE, 0);

    // ========== TABLE 1: ALLOCATION ==========
    GtkWidget *alloc_frame = gtk_frame_new("ALLOCATION (Currently Holding)");
    GtkWidget *alloc_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
    gtk_container_add(GTK_CONTAINER(alloc_frame), alloc_box);

    GtkListStore *alloc_store = gtk_list_store_new(4, G_TYPE_STRING, G_TYPE_INT, G_TYPE_INT, G_TYPE_INT);
    GtkWidget *alloc_tree = gtk_tree_view_new_with_model(GTK_TREE_MODEL(alloc_store));
    gtk_tree_view_set_headers_visible(GTK_TREE_VIEW(alloc_tree), TRUE);

    GtkCellRenderer *alloc_renderer = gtk_cell_renderer_text_new();
    gtk_cell_renderer_set_alignment(alloc_renderer, 0.5, 0.5);

    GtkTreeViewColumn *alloc_col;

    alloc_col = gtk_tree_view_column_new_with_attributes("Process", alloc_renderer, "text", 0, NULL);
    gtk_tree_view_column_set_alignment(alloc_col, 0.5);
    gtk_tree_view_column_set_expand(alloc_col, TRUE);
    gtk_tree_view_append_column(GTK_TREE_VIEW(alloc_tree), alloc_col);

    alloc_col = gtk_tree_view_column_new_with_attributes("Vehicles", alloc_renderer, "text", 1, NULL);
    gtk_tree_view_column_set_alignment(alloc_col, 0.5);
    gtk_tree_view_column_set_expand(alloc_col, TRUE);
    gtk_tree_view_append_column(GTK_TREE_VIEW(alloc_tree), alloc_col);

    alloc_col = gtk_tree_view_column_new_with_attributes("Radios", alloc_renderer, "text", 2, NULL);
    gtk_tree_view_column_set_alignment(alloc_col, 0.5);
    gtk_tree_view_column_set_expand(alloc_col, TRUE);
    gtk_tree_view_append_column(GTK_TREE_VIEW(alloc_tree), alloc_col);

    alloc_col = gtk_tree_view_column_new_with_attributes("Kits", alloc_renderer, "text", 3, NULL);
    gtk_tree_view_column_set_alignment(alloc_col, 0.5);
    gtk_tree_view_column_set_expand(alloc_col, TRUE);
    gtk_tree_view_append_column(GTK_TREE_VIEW(alloc_tree), alloc_col);

    GtkWidget *alloc_scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(alloc_scroll), GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);
    gtk_container_add(GTK_CONTAINER(alloc_scroll), alloc_tree);
    gtk_box_pack_start(GTK_BOX(alloc_box), alloc_scroll, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(tables_box), alloc_frame, TRUE, TRUE, 0);

    // ========== TABLE 2: MAXIMUM NEED ==========
    GtkWidget *max_frame = gtk_frame_new("MAXIMUM NEED");
    GtkWidget *max_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
    gtk_container_add(GTK_CONTAINER(max_frame), max_box);

    GtkListStore *max_store = gtk_list_store_new(4, G_TYPE_STRING, G_TYPE_INT, G_TYPE_INT, G_TYPE_INT);
    GtkWidget *max_tree = gtk_tree_view_new_with_model(GTK_TREE_MODEL(max_store));
    gtk_tree_view_set_headers_visible(GTK_TREE_VIEW(max_tree), TRUE);

    GtkCellRenderer *max_renderer = gtk_cell_renderer_text_new();
    gtk_cell_renderer_set_alignment(max_renderer, 0.5, 0.5);

    GtkTreeViewColumn *max_col;

    max_col = gtk_tree_view_column_new_with_attributes("Process", max_renderer, "text", 0, NULL);
    gtk_tree_view_column_set_alignment(max_col, 0.5);
    gtk_tree_view_column_set_expand(max_col, TRUE);
    gtk_tree_view_append_column(GTK_TREE_VIEW(max_tree), max_col);

    max_col = gtk_tree_view_column_new_with_attributes("Vehicles", max_renderer, "text", 1, NULL);
    gtk_tree_view_column_set_alignment(max_col, 0.5);
    gtk_tree_view_column_set_expand(max_col, TRUE);
    gtk_tree_view_append_column(GTK_TREE_VIEW(max_tree), max_col);

    max_col = gtk_tree_view_column_new_with_attributes("Radios", max_renderer, "text", 2, NULL);
    gtk_tree_view_column_set_alignment(max_col, 0.5);
    gtk_tree_view_column_set_expand(max_col, TRUE);
    gtk_tree_view_append_column(GTK_TREE_VIEW(max_tree), max_col);

    max_col = gtk_tree_view_column_new_with_attributes("Kits", max_renderer, "text", 3, NULL);
    gtk_tree_view_column_set_alignment(max_col, 0.5);
    gtk_tree_view_column_set_expand(max_col, TRUE);
    gtk_tree_view_append_column(GTK_TREE_VIEW(max_tree), max_col);

    GtkWidget *max_scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(max_scroll), GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);
    gtk_container_add(GTK_CONTAINER(max_scroll), max_tree);
    gtk_box_pack_start(GTK_BOX(max_box), max_scroll, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(tables_box), max_frame, TRUE, TRUE, 0);

    // ========== TABLE 3: REMAINING NEED ==========
    GtkWidget *need_frame = gtk_frame_new("REMAINING NEED (Max - Allocation)");
    GtkWidget *need_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
    gtk_container_add(GTK_CONTAINER(need_frame), need_box);

    GtkListStore *need_store = gtk_list_store_new(4, G_TYPE_STRING, G_TYPE_INT, G_TYPE_INT, G_TYPE_INT);
    GtkWidget *need_tree = gtk_tree_view_new_with_model(GTK_TREE_MODEL(need_store));
    gtk_tree_view_set_headers_visible(GTK_TREE_VIEW(need_tree), TRUE);

    GtkCellRenderer *need_renderer = gtk_cell_renderer_text_new();
    gtk_cell_renderer_set_alignment(need_renderer, 0.5, 0.5);

    GtkTreeViewColumn *need_col;

    need_col = gtk_tree_view_column_new_with_attributes("Process", need_renderer, "text", 0, NULL);
    gtk_tree_view_column_set_alignment(need_col, 0.5);
    gtk_tree_view_column_set_expand(need_col, TRUE);
    gtk_tree_view_append_column(GTK_TREE_VIEW(need_tree), need_col);

    need_col = gtk_tree_view_column_new_with_attributes("Vehicles", need_renderer, "text", 1, NULL);
    gtk_tree_view_column_set_alignment(need_col, 0.5);
    gtk_tree_view_column_set_expand(need_col, TRUE);
    gtk_tree_view_append_column(GTK_TREE_VIEW(need_tree), need_col);

    need_col = gtk_tree_view_column_new_with_attributes("Radios", need_renderer, "text", 2, NULL);
    gtk_tree_view_column_set_alignment(need_col, 0.5);
    gtk_tree_view_column_set_expand(need_col, TRUE);
    gtk_tree_view_append_column(GTK_TREE_VIEW(need_tree), need_col);

    need_col = gtk_tree_view_column_new_with_attributes("Kits", need_renderer, "text", 3, NULL);
    gtk_tree_view_column_set_alignment(need_col, 0.5);
    gtk_tree_view_column_set_expand(need_col, TRUE);
    gtk_tree_view_append_column(GTK_TREE_VIEW(need_tree), need_col);

    GtkWidget *need_scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(need_scroll), GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);
    gtk_container_add(GTK_CONTAINER(need_scroll), need_tree);
    gtk_box_pack_start(GTK_BOX(need_box), need_scroll, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(tables_box), need_frame, TRUE, TRUE, 0);

    // Store the stores for updating
    g_object_set_data(G_OBJECT(widgets.window), "alloc_store", alloc_store);
    g_object_set_data(G_OBJECT(widgets.window), "max_store", max_store);
    g_object_set_data(G_OBJECT(widgets.window), "need_store", need_store);

    // Refresh button
    GtkWidget *res_button_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 5);
    GtkWidget *refresh_res_btn = gtk_button_new_with_label("Refresh Resource Tables");
    g_signal_connect(refresh_res_btn, "clicked", G_CALLBACK(refresh_resource_table), NULL);
    gtk_box_pack_start(GTK_BOX(res_button_box), refresh_res_btn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(res_box), res_button_box, FALSE, FALSE, 5);

    gtk_notebook_append_page(GTK_NOTEBOOK(notebook), res_box, gtk_label_new("Resources"));
    
    // ========== MEMORY TAB ==========
    GtkWidget *mem_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_container_set_border_width(GTK_CONTAINER(mem_box), 10);
    
    GtkWidget *vis_frame = gtk_frame_new("Visual Memory Map");
    widgets.memory_canvas = gtk_drawing_area_new();
    gtk_widget_set_hexpand(widgets.memory_canvas, TRUE);
    gtk_widget_set_size_request(widgets.memory_canvas, -1, 120);
    g_signal_connect(G_OBJECT(widgets.memory_canvas), "draw", G_CALLBACK(draw_memory_map), NULL);
    gtk_container_add(GTK_CONTAINER(vis_frame), widgets.memory_canvas);
    gtk_box_pack_start(GTK_BOX(mem_box), vis_frame, FALSE, FALSE, 0);
    
    GtkWidget *stats_frame = gtk_frame_new("Memory Statistics");
    GtkWidget *stats_grid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(stats_grid), 10);
    gtk_grid_set_column_spacing(GTK_GRID(stats_grid), 15);
    gtk_container_set_border_width(GTK_CONTAINER(stats_grid), 15);
    
    GtkWidget *total_label = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(total_label), "<span weight='bold'>Total RAM:</span>");
    GtkWidget *total_value = gtk_label_new("2 MB");
    gtk_grid_attach(GTK_GRID(stats_grid), total_label, 0, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(stats_grid), total_value, 1, 0, 1, 1);
    
    GtkWidget *used_label = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(used_label), "<span weight='bold'>Memory Usage:</span>");
    widgets.memory_level_bar = gtk_level_bar_new();
    gtk_level_bar_set_mode(GTK_LEVEL_BAR(widgets.memory_level_bar), GTK_LEVEL_BAR_MODE_CONTINUOUS);
    gtk_level_bar_set_min_value(GTK_LEVEL_BAR(widgets.memory_level_bar), 0);
    gtk_level_bar_set_max_value(GTK_LEVEL_BAR(widgets.memory_level_bar), 2048);
    gtk_widget_set_size_request(widgets.memory_level_bar, 200, 20);
    gtk_grid_attach(GTK_GRID(stats_grid), used_label, 0, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(stats_grid), widgets.memory_level_bar, 1, 1, 1, 1);
    widgets.used_value_label = gtk_label_new("0 KB (0%)");
    gtk_grid_attach(GTK_GRID(stats_grid), widgets.used_value_label, 2, 1, 1, 1);
    
    GtkWidget *free_label = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(free_label), "<span weight='bold'>Free Space:</span>");
    widgets.free_value_label = gtk_label_new("2048 KB (100%)");
    gtk_grid_attach(GTK_GRID(stats_grid), free_label, 0, 2, 1, 1);
    gtk_grid_attach(GTK_GRID(stats_grid), widgets.free_value_label, 1, 2, 1, 1);
    
    GtkWidget *frag_header = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(frag_header), "<span weight='bold'>Fragmentation:</span>");
    widgets.frag_level_bar = gtk_level_bar_new();
    gtk_level_bar_set_mode(GTK_LEVEL_BAR(widgets.frag_level_bar), GTK_LEVEL_BAR_MODE_CONTINUOUS);
    gtk_level_bar_set_min_value(GTK_LEVEL_BAR(widgets.frag_level_bar), 0);
    gtk_level_bar_set_max_value(GTK_LEVEL_BAR(widgets.frag_level_bar), 100);
    gtk_widget_set_size_request(widgets.frag_level_bar, 200, 20);
    gtk_grid_attach(GTK_GRID(stats_grid), frag_header, 0, 3, 1, 1);
    gtk_grid_attach(GTK_GRID(stats_grid), widgets.frag_level_bar, 1, 3, 1, 1);
    widgets.rate_value_label = gtk_label_new("0.00%");
    gtk_grid_attach(GTK_GRID(stats_grid), widgets.rate_value_label, 2, 3, 1, 1);
    
    GtkWidget *frag_loss_label = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(frag_loss_label), "<span weight='bold'>Fragmentation Loss:</span>");
    widgets.frag_value_label = gtk_label_new("0 KB");
    gtk_grid_attach(GTK_GRID(stats_grid), frag_loss_label, 0, 4, 1, 1);
    gtk_grid_attach(GTK_GRID(stats_grid), widgets.frag_value_label, 1, 4, 1, 1);
    
    GtkWidget *proc_count_label = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(proc_count_label), "<span weight='bold'>Active Processes:</span>");
    widgets.proc_value_label = gtk_label_new("0");
    gtk_grid_attach(GTK_GRID(stats_grid), proc_count_label, 0, 5, 1, 1);
    gtk_grid_attach(GTK_GRID(stats_grid), widgets.proc_value_label, 1, 5, 1, 1);
    
    gtk_container_add(GTK_CONTAINER(stats_frame), stats_grid);
    gtk_box_pack_start(GTK_BOX(mem_box), stats_frame, FALSE, FALSE, 5);
    
    gtk_notebook_append_page(GTK_NOTEBOOK(notebook), mem_box, gtk_label_new("Memory"));
    
    // ========== SCHEDULER TAB ==========
    GtkWidget *sched_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_container_set_border_width(GTK_CONTAINER(sched_box), 10);
    
    GtkWidget *sched_button_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    GtkWidget *fcfs_btn = gtk_button_new_with_label("Run FCFS Scheduling");
    GtkWidget *priority_btn = gtk_button_new_with_label("Run Priority Scheduling");
    gtk_box_pack_start(GTK_BOX(sched_button_box), fcfs_btn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(sched_button_box), priority_btn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(sched_box), sched_button_box, FALSE, FALSE, 5);
    
    GtkWidget *metrics_frame = gtk_frame_new("Scheduling Metrics");
    GtkWidget *metrics_grid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(metrics_grid), 10);
    gtk_grid_set_column_spacing(GTK_GRID(metrics_grid), 15);
    gtk_container_set_border_width(GTK_CONTAINER(metrics_grid), 15);
    
    GtkWidget *cpu_label = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(cpu_label), "<span weight='bold'>CPU Utilization:</span>");
    widgets.cpu_bar = gtk_level_bar_new();
    gtk_level_bar_set_mode(GTK_LEVEL_BAR(widgets.cpu_bar), GTK_LEVEL_BAR_MODE_CONTINUOUS);
    gtk_level_bar_set_min_value(GTK_LEVEL_BAR(widgets.cpu_bar), 0);
    gtk_level_bar_set_max_value(GTK_LEVEL_BAR(widgets.cpu_bar), 100);
    gtk_widget_set_size_request(widgets.cpu_bar, 200, 20);
    widgets.cpu_value = gtk_label_new("0%");
    gtk_grid_attach(GTK_GRID(metrics_grid), cpu_label, 0, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(metrics_grid), widgets.cpu_bar, 1, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(metrics_grid), widgets.cpu_value, 2, 0, 1, 1);
    
    GtkWidget *wait_label = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(wait_label), "<span weight='bold'>Avg Waiting Time:</span>");
    widgets.wait_value = gtk_label_new("0.00 ms");
    gtk_grid_attach(GTK_GRID(metrics_grid), wait_label, 0, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(metrics_grid), widgets.wait_value, 1, 1, 1, 1);
    
    GtkWidget *turn_label = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(turn_label), "<span weight='bold'>Avg Turnaround Time:</span>");
    widgets.turn_value = gtk_label_new("0.00 ms");
    gtk_grid_attach(GTK_GRID(metrics_grid), turn_label, 0, 2, 1, 1);
    gtk_grid_attach(GTK_GRID(metrics_grid), widgets.turn_value, 1, 2, 1, 1);
    
    GtkWidget *proc_exec_label = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(proc_exec_label), "<span weight='bold'>Processes Executed:</span>");
    widgets.proc_exec_value = gtk_label_new("0");
    gtk_grid_attach(GTK_GRID(metrics_grid), proc_exec_label, 0, 3, 1, 1);
    gtk_grid_attach(GTK_GRID(metrics_grid), widgets.proc_exec_value, 1, 3, 1, 1);
    
    gtk_container_add(GTK_CONTAINER(metrics_frame), metrics_grid);
    gtk_box_pack_start(GTK_BOX(sched_box), metrics_frame, FALSE, FALSE, 5);
    
    GtkWidget *gantt_frame = gtk_frame_new("Gantt Chart");
    widgets.gantt_area = gtk_drawing_area_new();
    gtk_widget_set_size_request(widgets.gantt_area, -1, 100);
    g_signal_connect(G_OBJECT(widgets.gantt_area), "draw", G_CALLBACK(draw_gantt_chart), NULL);
    gtk_container_add(GTK_CONTAINER(gantt_frame), widgets.gantt_area);
    gtk_box_pack_start(GTK_BOX(sched_box), gantt_frame, FALSE, FALSE, 5);
    
    GtkWidget *order_frame = gtk_frame_new("Execution Order");
    GtkListStore *order_store = gtk_list_store_new(4, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_INT, G_TYPE_INT);
    widgets.order_tree = gtk_tree_view_new_with_model(GTK_TREE_MODEL(order_store));
    gtk_tree_view_set_headers_visible(GTK_TREE_VIEW(widgets.order_tree), TRUE);
    
    GtkCellRenderer *order_renderer = gtk_cell_renderer_text_new();
    gtk_cell_renderer_set_alignment(order_renderer, 0.5, 0.5);
    GtkTreeViewColumn *order_col;
    
    order_col = gtk_tree_view_column_new_with_attributes("#", order_renderer, "text", 0, NULL);
    gtk_tree_view_column_set_alignment(order_col, 0.5);
    gtk_tree_view_column_set_expand(order_col, TRUE);
    gtk_tree_view_append_column(GTK_TREE_VIEW(widgets.order_tree), order_col);
    
    order_col = gtk_tree_view_column_new_with_attributes("Process", order_renderer, "text", 1, NULL);
    gtk_tree_view_column_set_alignment(order_col, 0.5);
    gtk_tree_view_column_set_expand(order_col, TRUE);
    gtk_tree_view_append_column(GTK_TREE_VIEW(widgets.order_tree), order_col);
    
    order_col = gtk_tree_view_column_new_with_attributes("Priority", order_renderer, "text", 3, NULL);
    gtk_tree_view_column_set_alignment(order_col, 0.5);
    gtk_tree_view_column_set_expand(order_col, TRUE);
    gtk_tree_view_append_column(GTK_TREE_VIEW(widgets.order_tree), order_col);
    
    order_col = gtk_tree_view_column_new_with_attributes("Burst (ms)", order_renderer, "text", 2, NULL);
    gtk_tree_view_column_set_alignment(order_col, 0.5);
    gtk_tree_view_column_set_expand(order_col, TRUE);
    gtk_tree_view_append_column(GTK_TREE_VIEW(widgets.order_tree), order_col);
    
    GtkWidget *order_scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(order_scroll), GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);
    gtk_container_add(GTK_CONTAINER(order_scroll), widgets.order_tree);
    gtk_widget_set_size_request(order_scroll, -1, 150);
    gtk_box_pack_start(GTK_BOX(sched_box), order_scroll, TRUE, TRUE, 0);
    
    g_object_set_data(G_OBJECT(widgets.window), "order_store", order_store);
    
    gtk_notebook_append_page(GTK_NOTEBOOK(notebook), sched_box, gtk_label_new("Scheduler"));
    
    g_signal_connect(fcfs_btn, "clicked", G_CALLBACK(on_run_fcfs), NULL);
    g_signal_connect(priority_btn, "clicked", G_CALLBACK(on_run_priority), NULL);
    
    // ========== SYSTEM LOG TAB ==========
    GtkWidget *log_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_container_set_border_width(GTK_CONTAINER(log_box), 10);
    
    GtkWidget *log_button_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 5);
    GtkWidget *refresh_log_btn = gtk_button_new_with_label("Refresh Log");
    GtkWidget *clear_log_btn = gtk_button_new_with_label("Clear Log");
    gtk_box_pack_start(GTK_BOX(log_button_box), refresh_log_btn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(log_button_box), clear_log_btn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(log_box), log_button_box, FALSE, FALSE, 5);
    
    // Use TreeView for logs (like other tabs)
    GtkListStore *log_store = gtk_list_store_new(2, G_TYPE_STRING, G_TYPE_STRING);
    GtkWidget *log_tree = gtk_tree_view_new_with_model(GTK_TREE_MODEL(log_store));
    gtk_tree_view_set_headers_visible(GTK_TREE_VIEW(log_tree), TRUE);
    
    GtkCellRenderer *log_renderer = gtk_cell_renderer_text_new();
    GtkTreeViewColumn *log_col1 = gtk_tree_view_column_new_with_attributes("Timestamp", log_renderer, "text", 0, NULL);
    gtk_tree_view_column_set_fixed_width(log_col1, 180);
    gtk_tree_view_append_column(GTK_TREE_VIEW(log_tree), log_col1);
    
    GtkTreeViewColumn *log_col2 = gtk_tree_view_column_new_with_attributes("Event", log_renderer, "text", 1, NULL);
    gtk_tree_view_column_set_expand(log_col2, TRUE);
    gtk_tree_view_append_column(GTK_TREE_VIEW(log_tree), log_col2);
    
    GtkWidget *log_scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(log_scroll), GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);
    gtk_container_add(GTK_CONTAINER(log_scroll), log_tree);
    gtk_box_pack_start(GTK_BOX(log_box), log_scroll, TRUE, TRUE, 0);
    
    g_object_set_data(G_OBJECT(widgets.window), "log_store", log_store);
    
    g_signal_connect(refresh_log_btn, "clicked", G_CALLBACK(on_refresh_logs), NULL);
    g_signal_connect(clear_log_btn, "clicked", G_CALLBACK(on_clear_logs), NULL);
    
    gtk_notebook_append_page(GTK_NOTEBOOK(notebook), log_box, gtk_label_new("System Log"));
    
    // ========== BOTTOM SECTION - RESIZABLE SYSTEM MESSAGES ==========
    GtkWidget *output_scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(output_scroll), GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);
    widgets.output_text = gtk_text_view_new();
    set_monospace_font(GTK_TEXT_VIEW(widgets.output_text));
    gtk_text_view_set_editable(GTK_TEXT_VIEW(widgets.output_text), FALSE);
    gtk_container_add(GTK_CONTAINER(output_scroll), widgets.output_text);
    
    // Pack messages into BOTTOM section of paned (resizable)
    gtk_paned_pack2(GTK_PANED(vpaned), output_scroll, FALSE, TRUE);
    
    // Set initial position (adjust this number to your preference)
    gtk_paned_set_position(GTK_PANED(vpaned), 700);
    
    gui_ready = 1;
    refresh_all_displays();
    
    append_output("══════════════════════════════════════════════════════════════════");
    append_output("     EMERGENCY RESPONSE CENTRE OS SIMULATOR - INITIALIZED");
    append_output("══════════════════════════════════════════════════════════════════");
    append_output("✓ System ready");
    append_output("  • Click 'New Process' to create and configure a process");
    append_output("  • Click 'Request More Resources' for additional resource requests");
    append_output("  • Use the 'Scheduler' tab to run FCFS or Priority scheduling");
    
    gtk_widget_show_all(widgets.window);
}

// ========== Main ==========

int main(int argc, char *argv[]) {
    gtk_init(&argc, &argv);
    
    set_deadlock_output_callback(append_output);
    set_memory_output_callback(append_output);
    set_process_output_callback(append_output);
    set_scheduler_output_callback(append_sched_output);
    
    init_logger();
    init_memory();
    init_paging();
    init_resources();
    
    setup_main_window();
    gtk_main();
    
    return 0;
}