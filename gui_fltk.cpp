#include <FL/Fl.H>
#include <FL/Fl_Window.H>
#include <FL/Fl_Box.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Browser.H>
#include <FL/Fl_Group.H>
#include <FL/fl_draw.H>
#include <FL/Fl_Table_Row.H>
#include <FL/Fl_Input.H>
#include <FL/Fl_Int_Input.H>
#include <FL/Fl_Choice.H>
#include <FL/Fl_Scroll.H>
#include <FL/fl_ask.H>
#include <FL/Fl_Slider.H>
#include <cmath>
#include <iostream>
#include <vector>
#include <string>
#include <fstream>
#include <cstdio>
#include <cstring>
#include <ctime>

// Forward declarations
class GanttWidget;

// Include Backend Headers
extern "C" {
    #include "memory.h"
    #include "process.h"
    #include "scheduler.h"
    #include "deadlock.h"
    #include "file_log.h"
    #include "file_management.h"
}

extern MemoryBlock *memory_list;

// Color Palette
#define BG_COLOR        fl_rgb_color(0x0A, 0x0E, 0x14)
#define SURFACE_COLOR   fl_rgb_color(0x15, 0x1B, 0x24)
#define ACCENT_BLUE     fl_rgb_color(0x21, 0x96, 0xF3)
#define ACCENT_GREEN    fl_rgb_color(0x4C, 0xAF, 0x50)
#define ACCENT_RED      fl_rgb_color(0xF4, 0x43, 0x36)
#define ACCENT_ORANGE   fl_rgb_color(0xFF, 0x98, 0x00)
#define TEXT_PRIMARY    fl_rgb_color(0xE0, 0xE0, 0xE0)
#define TEXT_SECONDARY  fl_rgb_color(0x90, 0xA4, 0xAE)

// Custom Box
class StyledBox : public Fl_Box {
public:
    StyledBox(int x_pos, int y_pos, int width, int height, const char* label_str = 0) : Fl_Box(x_pos, y_pos, width, height, label_str) {
        labelcolor(TEXT_PRIMARY);
        labelfont(FL_HELVETICA_BOLD);
    }
    void draw() override {
        fl_draw_box(FL_RFLAT_BOX, x(), y(), w(), h(), SURFACE_COLOR);
        if (label()) {
            fl_color(labelcolor());
            fl_font(labelfont(), labelsize());
            fl_draw(label(), x() + 15, y() + 25);
        }
    }
};

static void show_process_popup(int pid); // Show process details popup
static void alloc_resources_cb(Fl_Widget*, void* v); // Allocate resources callback
static void alloc_memory_btn_cb(Fl_Widget*, void* v); // Allocate memory button callback

// --- Live Gantt Chart Data ---
struct GanttEntry {
    char name[30];
    int start;
    int duration;
    Fl_Color color;
};

struct GanttMetrics {
    float avg_wait;
    float avg_turnaround;
    float cpu_util;
    bool valid;
};

struct GanttTableRow {
    char name[30];
    int arrival;
    int burst;
    int waiting;
    int turnaround;
};

static std::vector<GanttEntry>    gantt_data;
static std::vector<GanttTableRow> gantt_table;
static GanttMetrics gantt_metrics = {0, 0, 0, false};
static time_t gantt_chart_time = 0;

struct GanttRun {
    std::vector<GanttEntry> entries;
    std::vector<GanttTableRow> table;
    GanttMetrics metrics;
    time_t time;
};
static std::vector<GanttRun> gantt_history;

static std::string latest_activity = "";
static time_t latest_activity_time = 0;
static bool latest_is_mem_event = false;

// Global variables for resume error display
static const char* g_resume_error_text = nullptr;
static time_t g_resume_error_start_time = 0;

static void set_resume_error() {
    g_resume_error_text = "Unable to resume due to Lack of Complete Resources";
    g_resume_error_start_time = time(NULL);
}

static int try_set_ready(int pid) {
    int proc_idx = find_process_by_pid(pid);
    if (proc_idx < 0) return 0;

    int has_mem = 0;
    MemoryBlock *mb = memory_list;
    while (mb) {
        if (!mb->is_free && mb->pid == pid) { has_mem = 1; break; }
        mb = mb->next;
    }
    if (!has_mem) return 0;

    int res_idx = PID_TO_INDEX(pid);
    int any_declared = 0;
    int any_allocated = 0;
    for (int i = 0; i < NUM_RESOURCES; i++) {
        if (max_need[res_idx][i] > 0) any_declared = 1;
        if (allocation[res_idx][i] > 0) any_allocated = 1;
    }
    if (any_declared && !any_allocated) return 0;

    if (get_process_state(pid) == NEW) {
        change_state(pid, READY);
        char log_msg[128];
        snprintf(log_msg, sizeof(log_msg), "PID %d (%s) -> READY (memory + resources allocated)", pid, process_table[proc_idx].name);
        log_event(log_msg);
    }
    return 1;
}

// Process Table using Fl_Table_Row with Actions column
class ProcessTable : public Fl_Table_Row {
    static const int COLS = 10;
    int col_widths[COLS];
    const char* headers[COLS];

    const char* cell_text(int row, int col) {
        if (row < 0 || row >= process_count) return "";
        static char buf[64];
        switch (col) {
            case 0: snprintf(buf, sizeof(buf), "%d", process_table[row].pid); break;
            case 1: return process_table[row].name;
            case 2: return state_to_string(get_process_state(process_table[row].pid));
            case 3: snprintf(buf, sizeof(buf), "%d", process_table[row].priority); break;
            case 4: snprintf(buf, sizeof(buf), "%d ms", get_remaining_burst_time(process_table[row].pid)); break;
            case 5: snprintf(buf, sizeof(buf), "%d", get_process_memory(process_table[row].pid)); break;
            case 7: return "Suspend";
            case 8: return "Resume";
            case 9: return "Terminate";
            default: return "";
        }
        return buf;
    }

    /*This function is used to render the custom action buttons (Alloc Res, Alloc Mem, Suspend, Resume, Terminate) in the Process Table in the GUI */
    void draw_btn(int bx, int by, int bw, int bh, const char* label, Fl_Color color) {
        fl_draw_box(FL_RFLAT_BOX, bx, by, bw, bh, color);
        fl_color(FL_WHITE);
        fl_font(FL_HELVETICA_BOLD, 10);
        fl_draw(label, bx, by, bw, bh, FL_ALIGN_CENTER);
    }

public:
    ProcessTable(int x_pos, int y_pos, int width, int height)
        : Fl_Table_Row(x_pos, y_pos, width, height, 0) {
        // Set column widths (in pixels)
        col_widths[0] = 70;    // PID
        col_widths[1] = 230;   // Task Name
        col_widths[2] = 90;    // State
        col_widths[3] = 70;    // Priority
        col_widths[4] = 100;   // Burst Time
        col_widths[5] = 100;   // Memory (KB)
        col_widths[6] = 230;   // Actions
        col_widths[7] = 80;    // Suspend button
        col_widths[8] = 80;    // Resume button
        col_widths[9] = 80;    // Terminate button
        
        // Column header text labels
        headers[0] = "PID";
        headers[1] = "Task Name";
        headers[2] = "State";
        headers[3] = "Priority";
        headers[4] = "Burst Time";
        headers[5] = "Memory (KB)";
        headers[6] = "Actions";
        headers[7] = "Suspend";
        headers[8] = "Resume";
        headers[9] = "Terminate";

        // Apply column widths to the table
        for (int i = 0; i < COLS; i++)
            col_width(i, col_widths[i]);

        // Table configuration
        rows(0);                 // Start with 0 rows (no processes yet)
        cols(COLS);              // Set total columns (10)
        row_header(0);           // Disable row numbering on the left edge
        col_header(1);           // Enable column headers at the top
        col_resize(0);           // Disable column resizing by user
        row_height_all(24);      // Set all rows to 24 pixels tall
        when(FL_WHEN_RELEASE);   // Trigger callbacks when mouse button is released
        color(SURFACE_COLOR);    // Set table background color
        box(FL_NO_BOX);          // Remove border around entire table
        callback(table_cb, this);// Set callback to handle button clicks
    }

    static void table_cb(Fl_Widget*, void* data) {
        ProcessTable *t = (ProcessTable*)data;
        int r = t->callback_row();    // Get which row was clicked
        int c = t->callback_col();    // Get which column was clicked
        
        // Handle Actions column (column 6: Alloc Res / Alloc Mem buttons)
        if (c == 6 && r >= 0 && r < process_count && Fl::event() == FL_RELEASE) {
            int mx = Fl::event_x();                    // Get mouse X position
            int cx, cy, cw, ch;
            t->find_cell(CONTEXT_CELL, r, c, cx, cy, cw, ch);  // Find cell coordinates/size
            int rel_x = mx - cx;                       // Mouse position relative to cell left edge
            
            // Check if this process has declared max resource needs
            int has_max = 0;
            int pid = process_table[r].pid;
            int idx = PID_TO_INDEX(pid);
            for (int i = 0; i < NUM_RESOURCES; i++)
                if (max_need[idx][i] > 0) { has_max = 1; break; }
            
            // Check if process already has memory
            int has_mem = 0;
            MemoryBlock *mb = memory_list;
            while (mb) {
                if (!mb->is_free && mb->pid == pid) { has_mem = 1; break; }
                mb = mb->next;
            }
            
            int bw = cw / 2 - 4;  // Calculate button width
            
            // If max resources declared: show two buttons (Alloc Res and Alloc Mem)
            if (has_max) {
                // Left button: Allocate Resources
                if (rel_x >= 2 && rel_x <= 2 + bw) {
                    int *pid_ptr = new int;
                    *pid_ptr = process_table[r].pid;
                    alloc_resources_cb(NULL, pid_ptr);
                } 
                // Right button: Allocate Memory (only if no memory yet)
                else if (!has_mem && rel_x >= 2 + bw + 4 && rel_x <= 2 + bw + 4 + bw) {
                    int *pid_ptr = new int;
                    *pid_ptr = process_table[r].pid;
                    alloc_memory_btn_cb(NULL, pid_ptr);
                }
            } 
            // If no max resources declared: only show Alloc Mem button (centered, if no memory yet)
            else {
                int start_x = (cw - bw) / 2;
                if (!has_mem && rel_x >= start_x && rel_x <= start_x + bw) {
                    int *pid_ptr = new int;
                    *pid_ptr = process_table[r].pid;
                    alloc_memory_btn_cb(NULL, pid_ptr);
                }
            }
        } 
        // Handle Suspend/Resume/Terminate buttons (columns 7‑9)
        else if (c >= 7 && c <= 9 && r >= 0 && r < process_count && Fl::event() == FL_RELEASE) {
            int mx = Fl::event_x();
            int cx, cy, cw, ch;
            t->find_cell(CONTEXT_CELL, r, c, cx, cy, cw, ch);
            int btn_size = ch - 4;
            int btn_x = cx + (cw - btn_size) / 2;  // Center button horizontally in cell
            
            // Check if click is within button bounds
            if (mx >= btn_x && mx <= btn_x + btn_size) {
                if (c == 7) suspend_process(process_table[r].pid);   // Column 7 = Suspend
                else if (c == 8) {  // Column 8 = Resume
                    if (!has_all_resources(process_table[r].pid)) {
                        set_resume_error();
                    } else {
                        resume_process(process_table[r].pid);
                    }
                } else if (c == 9) terminate_process(process_table[r].pid); // Column 9 = Terminate
            }
        }
        Fl::flush();  // Redraw GUI to reflect changes
    }

    void draw_cell(TableContext context, int row, int col, int cx, int cy, int cw, int ch) override {
        switch (context) {
        // Draw column headers (top row)
        case CONTEXT_COL_HEADER:
            if (col >= 0 && col < COLS) {
                fl_draw_box(FL_FLAT_BOX, cx, cy, cw, ch, fl_rgb_color(0x1A, 0x22, 0x2E)); // Dark header background
                fl_color(TEXT_PRIMARY);
                fl_font(FL_HELVETICA_BOLD, 11);
                
                // Center-align headers for the action columns (col 6‑9), left-align others
                if (col >= 6) {
                    int tw = 0, th = 0;
                    fl_measure(headers[col], tw, th);  // Get text width/height to center it
                    fl_draw(headers[col], cx + (cw - tw) / 2, cy + ch - 6);
                } else {
                    fl_draw(headers[col], cx + 4, cy + ch - 6);
                }
            }
            break;

        // Draw individual cells (process data and buttons)
        case CONTEXT_CELL:
            if (row < 0 || row >= process_count) break;  // Skip if row is invalid
            
            fl_color(BG_COLOR);
            fl_rectf(cx, cy, cw, ch);  // Fill cell with background color
            
            // Columns 0‑5: Display process data (PID, name, state, etc.)
            if (col >= 0 && col < 6) {
                fl_color(TEXT_SECONDARY);
                fl_font(FL_COURIER, 11);
                fl_draw(cell_text(row, col), cx + 4, cy + ch - 6);
            } 
            // Column 6: Actions buttons (Alloc Res / Alloc Mem)
            else if (col == 6) {
                int has_max = 0;
                int has_mem = 0;
                if (row >= 0 && row < process_count) {
                    int pid = process_table[row].pid;
                    int idx = PID_TO_INDEX(pid);
                    for (int i = 0; i < NUM_RESOURCES; i++)
                        if (max_need[idx][i] > 0) { has_max = 1; break; }
                    
                    // Check if process already has memory
                    MemoryBlock *mb = memory_list;
                    while (mb) {
                        if (!mb->is_free && mb->pid == pid) { has_mem = 1; break; }
                        mb = mb->next;
                    }
                }
                int bw = cw / 2 - 4;  // Calculate button width
                
                // If max resources declared: draw two buttons
                if (has_max) {
                    draw_btn(cx + 2, cy + 2, bw, ch - 4, "Alloc Res", ACCENT_GREEN);
                    if (has_mem) {
                        draw_btn(cx + 2 + bw + 4, cy + 2, bw, ch - 4, "Alloc Mem", fl_rgb_color(0x42, 0x42, 0x42));
                    } else {
                        draw_btn(cx + 2 + bw + 4, cy + 2, bw, ch - 4, "Alloc Mem", ACCENT_BLUE);
                    }
                } 
                // If no max resources declared: draw one centered button
                else {
                    if (has_mem) {
                        draw_btn(cx + (cw - bw) / 2, cy + 2, bw, ch - 4, "Alloc Mem", fl_rgb_color(0x42, 0x42, 0x42));
                    } else {
                        draw_btn(cx + (cw - bw) / 2, cy + 2, bw, ch - 4, "Alloc Mem", ACCENT_BLUE);
                    }
                }
            } 
            // Column 7: Suspend button (two vertical bars icon)
            else if (col == 7) {
                int btn_size = ch - 4;
                int btn_x = cx + (cw - btn_size) / 2;
                draw_btn(btn_x, cy + 2, btn_size, btn_size, "", ACCENT_ORANGE);
                
                // Draw the pause icon (two vertical bars)
                double bar_w = btn_size * 0.12;
                double gap = btn_size * 0.28;
                double lx1 = btn_x + btn_size * 0.22;
                double lx2 = btn_x + btn_size * 0.58;
                double ty = cy + 2 + btn_size * 0.2;
                double by = cy + btn_size - btn_size * 0.2;
                fl_color(FL_WHITE);
                fl_rectf(lx1, ty, bar_w, by - ty);  // Left bar
                fl_rectf(lx2, ty, bar_w, by - ty);  // Right bar
            } 
            // Column 8: Resume button (play triangle icon)
            else if (col == 8) {
                int btn_size = ch - 4;
                int btn_x = cx + (cw - btn_size) / 2;
                draw_btn(btn_x, cy + 2, btn_size, btn_size, "", ACCENT_GREEN);
                
                // Draw the play icon (right-pointing triangle)
                double pad = btn_size * 0.25;
                double lx = btn_x + pad;
                double rx = btn_x + btn_size - pad;
                double ty = cy + 2 + pad;
                double by = cy + btn_size - pad;
                double my = (ty + by) * 0.5;
                fl_color(FL_WHITE);
                fl_begin_polygon();
                fl_vertex(lx, ty);  // Top left
                fl_vertex(lx, by);  // Bottom left
                fl_vertex(rx, my);  // Right center
                fl_end_polygon();
            } 
            // Column 9: Terminate button (red "X")
            else if (col == 9) {
                int btn_size = ch - 4;
                int btn_x = cx + (cw - btn_size) / 2;
                draw_btn(btn_x, cy + 2, btn_size, btn_size, "X", ACCENT_RED);
            }
            break;

        default:
            break;
        }
    }
};

// Popup with action buttons for a single process
struct ProcessActionData {
    int pid;
    int action;
};

static void proc_action_btn_cb(Fl_Widget*, void* v) {
    ProcessActionData *d = (ProcessActionData*)v;
    if (d->action == 1)      suspend_process(d->pid);
    else if (d->action == 2) {
        if (!has_all_resources(d->pid)) {
            set_resume_error();
        } else {
            resume_process(d->pid);
        }
    }
    else if (d->action == 3) terminate_process(d->pid);
    delete d;
}

struct AllocResourceWidgets {
    Fl_Slider *slider;
    Fl_Int_Input *value_box;
};

static void alloc_slider_cb(Fl_Widget* w, void* v) {
    AllocResourceWidgets *widgets = (AllocResourceWidgets*)v;
    int val = (int)widgets->slider->value();
    char buf[16];
    snprintf(buf, sizeof(buf), "%d", val);
    widgets->value_box->value(buf);
}

static void alloc_submit_cb(Fl_Widget*, void* v) {
    struct AllocD {
        Fl_Window *win;
        int pid;
        AllocResourceWidgets *widgets[3];
    };
    AllocD *d = (AllocD*)v;

    int request[3];
    for (int i = 0; i < 3; i++)
        request[i] = d->widgets[i] ? (int)d->widgets[i]->slider->value() : 0;

    int r = try_request_resources(d->pid, request);
    if (r == 0) {
        fl_alert("Request denied - granting this would cause a deadlock.");
    } else if (r == -1) {
        fl_alert("Request failed - check if it exceeds maximum need.");
    } else {
        fl_message("Request granted successfully.");
        try_set_ready(d->pid);
    }

    d->win->hide();
    // Cleanup
    for (int i = 0; i < 3; i++) {
        if (d->widgets[i]) delete d->widgets[i];
    }
    delete d;
}

static void alloc_mem_submit_cb(Fl_Widget*, void* v) {
    struct MemD { Fl_Window *win; int pid; Fl_Choice *strategy; };
    MemD *d = (MemD*)v;
    int proc_idx = find_process_by_pid(d->pid);
    if (proc_idx < 0) { d->win->hide(); delete d; return; }

    // Check if process already has memory
    int has_mem = 0;
    MemoryBlock *mb = memory_list;
    while (mb) {
        if (!mb->is_free && mb->pid == d->pid) { has_mem = 1; break; }
        mb = mb->next;
    }

    if (!has_mem) {
        set_algorithm((allocStrategies)d->strategy->value());
        int result = alloc_memory(d->pid, process_table[proc_idx].memory_required);
        if (result != -1) {
            char log_msg[128];
            snprintf(log_msg, sizeof(log_msg),
                     "Allocated %d KB to PID %d (%s)",
                     process_table[proc_idx].memory_required, d->pid,
                     process_table[proc_idx].name);
            log_event(log_msg);
            try_set_ready(d->pid);
        }
        latest_activity = "Memory allocated for PID " + std::to_string(d->pid);
        latest_activity_time = time(NULL);
        latest_is_mem_event = true;
    }

    d->win->hide();
    delete d;
}

static void alloc_memory_btn_cb(Fl_Widget*, void* v) {
    int pid = *(int*)v;
    delete (int*)v; //Deletes the dynamically allocated 'pid_ptr' memory 'v'
    Fl_Window *popup = new Fl_Window(280, 120, "Allocate Memory");
    popup->color(BG_COLOR);

    struct MemD { Fl_Window *win; int pid; Fl_Choice *strategy; };
    MemD *d = new MemD;
    d->win = popup;
    d->pid = pid;

    Fl_Choice *strat = new Fl_Choice(120, 15, 140, 28, "Strategy:");
    strat->add("First Fit");
    strat->add("Best Fit");
    strat->value(0);
    strat->textcolor(TEXT_PRIMARY);
    strat->textfont(FL_COURIER);
    strat->color(SURFACE_COLOR);
    strat->labelcolor(TEXT_PRIMARY);
    strat->labelsize(11);
    d->strategy = strat;

    Fl_Button *submit = new Fl_Button(90, 65, 100, 30, "Allocate");
    submit->box(FL_RFLAT_BOX);
    submit->color(ACCENT_BLUE);
    submit->labelcolor(FL_WHITE);
    submit->callback(alloc_mem_submit_cb, d);

    popup->end();
    popup->set_modal();
    popup->show();
}

static void alloc_resources_cb(Fl_Widget*, void* v) {
    int pid = *(int*)v;
    delete (int*)v; //Deletes the dynamically allocated 'pid_ptr' memory 'v'
    int proc_table_idx = find_process_by_pid(pid);
    int proc_idx = PID_TO_INDEX(pid);

    int declared = 0;
    for (int i = 0; i < NUM_RESOURCES; i++)
        if (max_need[proc_idx][i] > 0) declared++;

    int popup_h = 75 + declared * 45;
    Fl_Window *popup = new Fl_Window(620, popup_h, "Alloc Resources");
    popup->color(BG_COLOR);

    // Column headers
    Fl_Box *col_alloc = new Fl_Box(10, 10, 320, 20, "Allocate");
    col_alloc->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
    col_alloc->labelcolor(TEXT_PRIMARY);
    col_alloc->labelsize(12);
    col_alloc->labelfont(FL_HELVETICA_BOLD);

    Fl_Box *col_req = new Fl_Box(360, 10, 240, 20, "Requested");
    col_req->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
    col_req->labelcolor(TEXT_PRIMARY);
    col_req->labelsize(12);
    col_req->labelfont(FL_HELVETICA_BOLD);

    struct AllocD {
        Fl_Window *win;
        int pid;
        AllocResourceWidgets *widgets[3];
    };
    AllocD *d = new AllocD;
    d->win = popup;
    d->pid = pid;
    for (int i = 0; i < 3; i++) d->widgets[i] = NULL;

    int y = 40;

    for (int i = 0; i < NUM_RESOURCES; i++) {
        if (max_need[proc_idx][i] > 0) {
            // Left column: Allocate - resource name, value box, slider
            Fl_Box *name_box = new Fl_Box(10, y, 80, 20, resource_names[i]);
            name_box->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
            name_box->labelcolor(TEXT_PRIMARY);
            name_box->labelsize(11);

            AllocResourceWidgets *w = new AllocResourceWidgets;
            w->value_box = new Fl_Int_Input(100, y, 50, 22);
            w->value_box->value("0");
            w->value_box->textcolor(TEXT_PRIMARY);
            w->value_box->textfont(FL_COURIER);
            w->value_box->color(SURFACE_COLOR);
            w->value_box->readonly(1);

            int max_grant = max_need[proc_idx][i] - allocation[proc_idx][i];
            w->slider = new Fl_Slider(160, y, 180, 22);
            w->slider->type(FL_HOR_SLIDER);
            w->slider->bounds(0, max_grant);
            w->slider->step(1);
            w->slider->value(0);
            w->slider->callback(alloc_slider_cb, w);

            d->widgets[i] = w;

            // Right column: Requested - Allocated / Max
            char info[64];
            snprintf(info, sizeof(info), "Allocated: %d / Max: %d", allocation[proc_idx][i], max_need[proc_idx][i]);
            Fl_Box *status_box = new Fl_Box(360, y, 240, 20);
            status_box->copy_label(info);
            status_box->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
            status_box->labelcolor(TEXT_SECONDARY);
            status_box->labelsize(11);

            y += 45;
        }
    }

    if (declared > 0) {
        Fl_Button *submit = new Fl_Button(220, y + 5, 100, 30, "Allocate");
        submit->box(FL_RFLAT_BOX);
        submit->color(ACCENT_GREEN);
        submit->labelcolor(FL_WHITE);
        submit->callback(alloc_submit_cb, d);
    } else {
        Fl_Box *msg = new Fl_Box(10, 40, 520, 30, "No resources declared for this process.");
        msg->align(FL_ALIGN_CENTER);
        msg->labelcolor(TEXT_SECONDARY);
        msg->labelsize(11);
    }

    popup->end();
    popup->set_modal();
    popup->show();
}

void show_process_popup(int pid) {
    if (process_count == 0) return;

    int proc_idx = find_process_by_pid(pid);
    char title[64];
    snprintf(title, sizeof(title), "Process %d: %s", pid, process_table[proc_idx].name);
    Fl_Window *popup = new Fl_Window(480, 80, title);
    popup->color(BG_COLOR);

    int y = 15;
    int x = 10;

    int *pid_ptr = new int;
    *pid_ptr = pid;
    Fl_Button *alloc = new Fl_Button(x, y, 90, 28, "Alloc Resources");
    alloc->box(FL_RFLAT_BOX);
    alloc->color(ACCENT_GREEN);
    alloc->labelcolor(FL_WHITE);
    alloc->labelsize(10);
    alloc->callback(alloc_resources_cb, pid_ptr);
    x += 100;

    int *mem_pid_ptr = new int;
    *mem_pid_ptr = pid;
    Fl_Button *mem = new Fl_Button(x, y, 90, 28, "Alloc Memory");
    mem->box(FL_RFLAT_BOX);
    mem->color(ACCENT_BLUE);
    mem->labelcolor(FL_WHITE);
    mem->labelsize(10);
    mem->callback(alloc_memory_btn_cb, mem_pid_ptr);

    popup->end();
    popup->set_modal();
    popup->show();
}

struct CreateProcessDialogData {
    Fl_Window *win;
    Fl_Choice *name_choice;
    Fl_Int_Input *prio_input;
    Fl_Slider *prio_slider;
    Fl_Int_Input *burst_input;
    Fl_Slider *burst_slider;
    Fl_Int_Input *mem_input;
    Fl_Slider *mem_slider;
    Fl_Int_Input *veh_input;
    Fl_Slider *veh_slider;
    Fl_Int_Input *rad_input;
    Fl_Slider *rad_slider;
    Fl_Int_Input *med_input;
    Fl_Slider *med_slider;
};

static void sync_prio_slider_cb(Fl_Widget* w, void* v) {
    CreateProcessDialogData* d = (CreateProcessDialogData*)v;
    int val = (int)d->prio_slider->value();
    char buf[16];
    snprintf(buf, sizeof(buf), "%d", val);
    d->prio_input->value(buf);
}

static void sync_prio_input_cb(Fl_Widget* w, void* v) {
    CreateProcessDialogData* d = (CreateProcessDialogData*)v;
    int val = atoi(d->prio_input->value());
    if (val < 1) val = 1;
    if (val > 3) val = 3;
    d->prio_slider->value(val);
}

static void sync_burst_slider_cb(Fl_Widget* w, void* v) {
    CreateProcessDialogData* d = (CreateProcessDialogData*)v;
    int val = (int)d->burst_slider->value();
    char buf[16];
    snprintf(buf, sizeof(buf), "%d", val);
    d->burst_input->value(buf);
}

static void sync_burst_input_cb(Fl_Widget* w, void* v) {
    CreateProcessDialogData* d = (CreateProcessDialogData*)v;
    int val = atoi(d->burst_input->value());
    if (val < 1) val = 1;
    if (val > 100) val = 100;
    d->burst_slider->value(val);
}

static void sync_mem_slider_cb(Fl_Widget* w, void* v) {
    CreateProcessDialogData* d = (CreateProcessDialogData*)v;
    int val = (int)d->mem_slider->value();
    char buf[16];
    snprintf(buf, sizeof(buf), "%d", val);
    d->mem_input->value(buf);
}

static void sync_mem_input_cb(Fl_Widget* w, void* v) {
    CreateProcessDialogData* d = (CreateProcessDialogData*)v;
    int val = atoi(d->mem_input->value());
    if (val < 1) val = 1;
    if (val > 1000) val = 1000;
    d->mem_slider->value(val);
}

static void sync_veh_slider_cb(Fl_Widget* w, void* v) {
    CreateProcessDialogData* d = (CreateProcessDialogData*)v;
    int val = (int)d->veh_slider->value();
    char buf[16];
    snprintf(buf, sizeof(buf), "%d", val);
    d->veh_input->value(buf);
}

static void sync_veh_input_cb(Fl_Widget* w, void* v) {
    CreateProcessDialogData* d = (CreateProcessDialogData*)v;
    int val = atoi(d->veh_input->value());
    if (val < 0) val = 0;
    if (val > 5) val = 5;
    d->veh_slider->value(val);
}

static void sync_rad_slider_cb(Fl_Widget* w, void* v) {
    CreateProcessDialogData* d = (CreateProcessDialogData*)v;
    int val = (int)d->rad_slider->value();
    char buf[16];
    snprintf(buf, sizeof(buf), "%d", val);
    d->rad_input->value(buf);
}

static void sync_rad_input_cb(Fl_Widget* w, void* v) {
    CreateProcessDialogData* d = (CreateProcessDialogData*)v;
    int val = atoi(d->rad_input->value());
    if (val < 0) val = 0;
    if (val > 3) val = 3;
    d->rad_slider->value(val);
}

static void sync_med_slider_cb(Fl_Widget* w, void* v) {
    CreateProcessDialogData* d = (CreateProcessDialogData*)v;
    int val = (int)d->med_slider->value();
    char buf[16];
    snprintf(buf, sizeof(buf), "%d", val);
    d->med_input->value(buf);
}

static void sync_med_input_cb(Fl_Widget* w, void* v) {
    CreateProcessDialogData* d = (CreateProcessDialogData*)v;
    int val = atoi(d->med_input->value());
    if (val < 0) val = 0;
    if (val > 4) val = 4;
    d->med_slider->value(val);
}



static const Fl_Color GANTT_COLORS[] = {
    fl_rgb_color(0x21, 0x96, 0xF3),
    fl_rgb_color(0x4C, 0xAF, 0x50),
    fl_rgb_color(0xFF, 0x98, 0x00),
    fl_rgb_color(0xAB, 0x47, 0xBC),
    fl_rgb_color(0x00, 0xBC, 0xD4),
    fl_rgb_color(0xFF, 0x57, 0x22),
    fl_rgb_color(0x8B, 0xC3, 0x4A),
    fl_rgb_color(0xEC, 0x40, 0x7A),
};

class GanttWidget : public Fl_Widget {
    static const char* state_text;
    static Fl_Color state_color;
    static const char* resume_error_text;
    static time_t resume_error_start_time;
    static int warning_batch;
    static time_t warning_cycle_start;
public:
    GanttWidget(int x_pos, int y_pos, int width, int height)
        : Fl_Widget(x_pos, y_pos, width, height, 0) {}

    static void set_system_state(const char* text, Fl_Color color) {
        state_text = text;
        state_color = color;
    }

    static void set_resume_error() {
        resume_error_text = "Unable to resume due to Lack of Complete Resources";
        resume_error_start_time = time(NULL);
    }

    void draw() override {
        fl_draw_box(FL_RFLAT_BOX, x(), y(), w(), h(), fl_rgb_color(0x15, 0x1B, 0x24));
        fl_color(fl_rgb_color(0xE0, 0xE0, 0xE0));
        fl_font(FL_HELVETICA_BOLD, 13);
        fl_draw("Live Activities", x() + 15, y() + 20);

        int split_x = x() + (w() * 3 / 4);
        time_t now = time(NULL);

        // --- Resume error (full-widget overlay) ---
        if (resume_error_text && resume_error_start_time != 0) {
            double errt = difftime(now, resume_error_start_time);
            if (errt < 3.0) {
                fl_color(ACCENT_RED);
                fl_font(FL_HELVETICA_BOLD, 21);
                fl_draw(resume_error_text, x(), y(), w(), h(), FL_ALIGN_CENTER);
                return;
            } else if (errt < 8.0) {
                fl_color(fl_rgb_color(0x90, 0xA4, 0xAE));
                fl_font(FL_HELVETICA_ITALIC, 21);
                fl_draw("Hint: Use 'Alloc Res' in the Actions column to allocate more resources.", x(), y(), w(), h(), FL_ALIGN_CENTER);
                return;
            } else {
                resume_error_text = nullptr;
                resume_error_start_time = 0;
            }
        }

        // ============================================================
        // RIGHT PANEL (25%) ── Always visible status sidebar
        // ============================================================
        int rp_x = split_x + 8;
        int rp_w = x() + w() - 10 - rp_x;

        fl_color(fl_rgb_color(0x37, 0x47, 0x51));
        fl_line(split_x, y() + 25, split_x, y() + h() - 5);

        fl_color(TEXT_PRIMARY);
        fl_font(FL_HELVETICA_BOLD, 11);
        fl_draw("System Status", rp_x, y() + 20);

        int new_cnt = 0, ready_cnt = 0, running_cnt = 0, waiting_cnt = 0, term_cnt = 0;
        for (int i = 0; i < process_count; i++) {
            switch (get_process_state(process_table[i].pid)) {
                case NEW:       new_cnt++;    break;
                case READY:     ready_cnt++;  break;
                case RUNNING:   running_cnt++; break;
                case WAITING:   waiting_cnt++; break;
                case TERMINATED: term_cnt++;  break;
            }
        }
        struct { const char* name; int count; Fl_Color dot; } states[5] = {
            {"NEW",    new_cnt,    ACCENT_ORANGE},
            {"READY",  ready_cnt,  ACCENT_GREEN},
            {"RUNNING", running_cnt, ACCENT_BLUE},
            {"WAITING", waiting_cnt, fl_rgb_color(0xFF, 0x98, 0x00)},
            {"TERM",   term_cnt,   fl_rgb_color(0x78, 0x78, 0x78)}
        };
        int sy = y() + 35;
        fl_font(FL_COURIER_BOLD, 11);
        for (int i = 0; i < 5; i++) {
            fl_color(states[i].dot);
            fl_rectf(rp_x, sy - 6, 8, 8);
            fl_color(TEXT_PRIMARY);
            char line[32];
            snprintf(line, sizeof(line), "%s  %d", states[i].name, states[i].count);
            fl_draw(line, rp_x + 14, sy);
            sy += 16;
        }

        sy += 2;
        fl_color(fl_rgb_color(0x37, 0x47, 0x51));
        fl_line(rp_x, sy, rp_x + rp_w, sy);
        sy += 8;

        struct { const char* name; int val; int max; } res[3] = {
            {"Vehicles",    available[0], 5},
            {"Radios",      available[1], 3},
            {"Medical Kits", available[2], 4}
        };
        fl_font(FL_COURIER, 9);
        for (int i = 0; i < 3; i++) {
            char lbl[32];
            snprintf(lbl, sizeof(lbl), "%s: %d/%d", res[i].name, res[i].val, res[i].max);
            fl_color(res[i].val == 0 ? ACCENT_RED : TEXT_SECONDARY);
            fl_draw(lbl, rp_x, sy - 2);
            int bar_y = sy + 6;
            fl_draw_box(FL_FLAT_BOX, rp_x, bar_y, rp_w, 8, fl_rgb_color(0x2A, 0x2A, 0x2A));
            int fw = res[i].max > 0 ? (int)((float)res[i].val / res[i].max * rp_w) : 0;
            if (fw > 0) {
                Fl_Color bc = res[i].val == 0 ? ACCENT_RED : (res[i].val <= res[i].max / 2 ? ACCENT_ORANGE : ACCENT_GREEN);
                fl_draw_box(FL_FLAT_BOX, rp_x, bar_y, fw, 8, bc);
            }
            sy += 22;
        }

        if (state_text) {
            fl_font(FL_HELVETICA_BOLD, 12);
            fl_color(state_color);
            fl_draw(state_text, rp_x, y() + h() - 12, rp_w, 0, FL_ALIGN_LEFT);
        }

        // ============================================================
        // LEFT PANEL (75%) ── Dynamic content, big & visible
        // ============================================================
        int lp_x = x() + 18;
        int lp_w = split_x - 18 - 12;
        int content_y = y() + 32;

        int used_mem = 0, total_mem = 0;
        MemoryBlock* mb = memory_list;
        while (mb) { total_mem += mb->size; if (!mb->is_free) used_mem += mb->size; mb = mb->next; }
        float usage_pct = total_mem > 0 ? (float)used_mem / total_mem * 100.0f : 0;

        bool res_exhausted = false;
        const char* exhausted_name = "";
        for (int i = 0; i < NUM_RESOURCES; i++) {
            if (available[i] == 0) { res_exhausted = true; exhausted_name = resource_names[i]; break; }
        }

        bool show_gantt = (!gantt_data.empty()) && (difftime(now, gantt_chart_time) <= 10.0);

        if (show_gantt) {
            int total_time = 0;
            for (auto &e : gantt_data) total_time += e.duration;
            if (total_time > 0) {
                int bar_h = 24, bar_y = content_y;
                int cur_x = lp_x;
                for (size_t i = 0; i < gantt_data.size(); i++) {
                    auto &e = gantt_data[i];
                    int bw = (int)((float)e.duration / total_time * lp_w);
                    if (bw < 2) bw = 2;
                    fl_draw_box(FL_FLAT_BOX, cur_x, bar_y, bw, bar_h, e.color);
                    fl_color(FL_WHITE);
                    fl_font(FL_HELVETICA_BOLD, 11);
                    fl_draw(e.name, cur_x + 3, bar_y + bar_h / 2 + 4, bw - 6, 0, FL_ALIGN_LEFT | FL_ALIGN_CLIP);
                    cur_x += bw;
                }

                int my = bar_y + bar_h + 12;
                if (gantt_metrics.valid) {
                    char m1[96], m2[96];
                    snprintf(m1, sizeof(m1), "Avg Wait: %.2f ms", gantt_metrics.avg_wait);
                    snprintf(m2, sizeof(m2), "Avg TAT: %.2f ms  CPU: %.2f%%", gantt_metrics.avg_turnaround, gantt_metrics.cpu_util);
                    fl_font(FL_COURIER_BOLD, 13);
                    fl_color(ACCENT_BLUE);
                    fl_draw(m1, lp_x, my, lp_w / 3, 18, FL_ALIGN_LEFT | FL_ALIGN_CLIP);
                    fl_draw(m2, lp_x + lp_w / 3, my, lp_w / 3, 18, FL_ALIGN_LEFT | FL_ALIGN_CLIP);

                    if (gantt_history.size() >= 1) {
                        float prev_wait = gantt_history.back().metrics.avg_wait;
                        float delta = gantt_metrics.avg_wait - prev_wait;
                        const char* arrow;
                        Fl_Color ac;
                        if (delta < -1.0f) { arrow = "↓ better"; ac = ACCENT_GREEN; }
                        else if (delta > 1.0f) { arrow = "↑ worse"; ac = ACCENT_RED; }
                        else { arrow = "→ stable"; ac = ACCENT_ORANGE; }
                        fl_color(ac);
                        fl_draw(arrow, lp_x + lp_w * 2 / 3, my, lp_w / 3, 18, FL_ALIGN_LEFT | FL_ALIGN_CLIP);
                    }
                }

                int mm_y = (gantt_metrics.valid ? my + 22 : my + 6);
                fl_draw_box(FL_FLAT_BOX, lp_x, mm_y, lp_w, 16, fl_rgb_color(0x2A, 0x2A, 0x2A));
                int mw = (int)(usage_pct / 100.0f * lp_w);
                if (mw > 0) {
                    Fl_Color mc = usage_pct > 80 ? ACCENT_RED : (usage_pct > 50 ? ACCENT_ORANGE : ACCENT_GREEN);
                    fl_draw_box(FL_FLAT_BOX, lp_x, mm_y, mw, 16, mc);
                }
                char meml[64];
                snprintf(meml, sizeof(meml), "Memory: %.0f%% used", usage_pct);
                fl_color(FL_WHITE);
                fl_font(FL_HELVETICA_BOLD, 11);
                fl_draw(meml, lp_x + 3, mm_y + 12, lp_w - 6, 0, FL_ALIGN_LEFT | FL_ALIGN_CLIP);

                return;
            }
        }

        // --- Stacked Warnings (up to 3, sized by count) ---
        struct Warning { std::string text; Fl_Color color; };
        std::vector<Warning> warnings;

        if (res_exhausted)
            warnings.push_back({"ALERT: No " + std::string(exhausted_name) + " available", ACCENT_RED});
        if (process_count >= MAX_PROCESSES)
            warnings.push_back({"ALERT: Process table full — terminate a process", ACCENT_RED});
        else if (process_count >= 8) {
            char buf[64];
            snprintf(buf, sizeof(buf), "Warning: %d/%d processes — near max capacity", process_count, MAX_PROCESSES);
            warnings.push_back({buf, ACCENT_ORANGE});
        }
        if (usage_pct > 80.0f)
            warnings.push_back({"Memory pressure high — run processes before adding more", ACCENT_ORANGE});
        if (new_cnt > 0) {
            for (int i = 0; i < process_count; i++) {
                if (get_process_state(process_table[i].pid) == NEW) {
                    int idx = PID_TO_INDEX(process_table[i].pid);
                    int has_res = 0;
                    for (int j = 0; j < NUM_RESOURCES; j++)
                        if (max_need[idx][j] > 0) { has_res = 1; break; }
                    std::string w = "PID " + std::to_string(process_table[i].pid) + " (" + process_table[i].name + ") ";
                    w += has_res ? "needs Memory + Resources" : "needs Memory allocation";
                    warnings.push_back({w, ACCENT_ORANGE});
                    break;
                }
            }
        }
        if (ready_cnt > 0)
            warnings.push_back({std::to_string(ready_cnt) + " process(es) READY — Run Scheduler", ACCENT_GREEN});
        if (waiting_cnt > 0)
            warnings.push_back({"Processes in WAITING — may need more resources", ACCENT_ORANGE});
        if (process_count == 0)
            warnings.push_back({"No processes — click '+ Create Process' to begin", ACCENT_BLUE});

        if (warnings.empty()) {
            char def[128];
            snprintf(def, sizeof(def), "Resource pool: %d/%d units available",
                     available[0] + available[1] + available[2], 5 + 3 + 4);
            warnings.push_back({def, TEXT_SECONDARY});
        }

        size_t total_w = warnings.size();
        size_t start = 0;
        size_t n = total_w;
        if (total_w > 3) {
            n = 3;
            if (difftime(now, warning_cycle_start) >= 5.0) {
                int num_batches = (int)((total_w + 2) / 3);
                warning_batch = (warning_batch + 1) % num_batches;
                warning_cycle_start = now;
            }
            start = warning_batch * 3;
            if (start + n > total_w) start = total_w - n;
        } else {
            warning_batch = 0;
            warning_cycle_start = now;
        }
        int font_sz = n == 1 ? 20 : (n == 2 ? 16 : 14);
        int line_h  = font_sz + 10;
        int warn_y = content_y + 6;

        for (size_t i = 0; i < n; i++) {
            fl_font(FL_HELVETICA_BOLD, font_sz);
            fl_color(warnings[start + i].color);
            fl_draw(warnings[start + i].text.c_str(), lp_x, warn_y, lp_w, line_h + 4, FL_ALIGN_LEFT | FL_ALIGN_CLIP);
            warn_y += line_h + 2;
        }

        // --- Memory bar (width-clipped) ---
        int mem_y = warn_y + 4;
        fl_draw_box(FL_FLAT_BOX, lp_x, mem_y, lp_w, 18, fl_rgb_color(0x2A, 0x2A, 0x2A));
        int mem_fw = (int)(usage_pct / 100.0f * lp_w);
        if (mem_fw > 0) {
            Fl_Color mc = usage_pct > 80 ? ACCENT_RED : (usage_pct > 50 ? ACCENT_ORANGE : ACCENT_GREEN);
            fl_draw_box(FL_FLAT_BOX, lp_x, mem_y, mem_fw, 18, mc);
        }
        char ml[64];
        MemoryUsageStats mstats = get_usage_stats();
        snprintf(ml, sizeof(ml), "Memory: %.0f%% used (%d KB payload, %.1f%% frag)",
                 usage_pct, mstats.total_actual_used / 1024, mstats.frag_percent);
        fl_color(FL_WHITE);
        fl_font(FL_HELVETICA_BOLD, 12);
        fl_draw(ml, lp_x + 4, mem_y + 13, lp_w - 8, 0, FL_ALIGN_LEFT | FL_ALIGN_CLIP);

        // --- Recent activity ---
        double tsa = difftime(now, latest_activity_time);
        if (!latest_activity.empty() && tsa < 10.0) {
            int ay = mem_y + 24;
            fl_color(fl_rgb_color(0xB0, 0xBE, 0xC5));
            fl_font(FL_HELVETICA_ITALIC, 13);
            std::string act = "Last event: " + latest_activity;
            fl_draw(act.c_str(), lp_x, ay + 10, lp_w, 20, FL_ALIGN_LEFT | FL_ALIGN_CLIP);
        }
    }  // end draw()
};

// Initialize static variables for GanttWidget
const char* GanttWidget::state_text = nullptr;
Fl_Color GanttWidget::state_color = ACCENT_GREEN;
const char* GanttWidget::resume_error_text = nullptr;
time_t GanttWidget::resume_error_start_time = 0;
int GanttWidget::warning_batch = 0;
time_t GanttWidget::warning_cycle_start = 0;

class MemoryBarWidget : public Fl_Widget {
    int hovered_block;
public:
    MemoryBarWidget(int x_pos, int y_pos, int width, int height)
        : Fl_Widget(x_pos, y_pos, width, height, 0), hovered_block(-1) {}

    void draw() override {
        fl_draw_box(FL_RFLAT_BOX, x(), y(), w(), h(), SURFACE_COLOR);

        fl_color(TEXT_PRIMARY);
        fl_font(FL_HELVETICA_BOLD, 13);
        fl_draw("Memory Partitions", x() + 15, y() + 20);

        int bar_x = x() + 15;
        int bar_y = y() + 30;
        int bar_w = w() - 30;
        int bar_h = h() - 40;
        if (bar_w < 10 || bar_h < 5) return;

        const int SEP = 3;

        MemoryBlock *curr = memory_list;
        double total_sqrt = 0;
        int num_blocks = 0;
        while (curr) { total_sqrt += std::sqrt((double)curr->size); num_blocks++; curr = curr->next; }

        if (total_sqrt == 0) {
            fl_color(TEXT_SECONDARY);
            fl_font(FL_HELVETICA, 11);
            fl_draw("No memory blocks", bar_x, bar_y + bar_h / 2 + 4);
            return;
        }

        int draw_w = bar_w - (num_blocks - 1) * SEP;
        if (draw_w < num_blocks) draw_w = num_blocks;

        fl_color(fl_rgb_color(0x37, 0x47, 0x51));
        fl_rect(bar_x - 1, bar_y - 1, bar_w + 2, bar_h + 2);

        curr = memory_list;
        int bx = bar_x;
        int idx = 0;
        while (curr) {
            double sqrt_size = std::sqrt((double)curr->size);
            int bw = (int)(sqrt_size / total_sqrt * draw_w);
            if (bw < 2) bw = 2;
            if (bx + bw > bar_x + draw_w + idx * SEP) bw = bar_x + draw_w + idx * SEP - bx;

            fl_draw_box(FL_FLAT_BOX, bx, bar_y, bw, bar_h,
                        curr->is_free ? ACCENT_GREEN : TEXT_SECONDARY);

            {
                char lbl[32];
                int size_kb = curr->size / 1024;
                if (size_kb >= 1024)
                    snprintf(lbl, sizeof(lbl), "%d MB", size_kb / 1024);
                else if (size_kb <= 4)
                    snprintf(lbl, sizeof(lbl), "%d", size_kb);
                else
                    snprintf(lbl, sizeof(lbl), "%d KB", size_kb);

                int font_size = (int)(bw / 14.0f);
                if (font_size < 7) font_size = 7;
                if (font_size > 14) font_size = 14;

                fl_color(fl_rgb_color(0x0A, 0x0E, 0x14));
                fl_font(FL_HELVETICA_BOLD, font_size);
                fl_draw(lbl, bx + 2, bar_y, bw - 4, bar_h, FL_ALIGN_CENTER | FL_ALIGN_CLIP);
            }

            bx += bw;
            curr = curr->next;
            if (curr) bx += SEP;
            idx++;
        }

        if (hovered_block >= 0) {
            curr = memory_list;
            for (int i = 0; i < hovered_block && curr; i++) curr = curr->next;
            if (curr) {
                char tip[128];
                int size_kb = curr->size / 1024;
                snprintf(tip, sizeof(tip), "%s  |  %d KB",
                         curr->is_free ? "Free" : "Allocated", size_kb);
                int tw = (int)fl_width(tip) + 12;
                int tx = Fl::event_x() + 12;
                if (tx + tw > x() + w()) tx = Fl::event_x() - tw - 5;
                fl_color(fl_rgb_color(0x0D, 0x11, 0x17));
                fl_rectf(tx, Fl::event_y() - 16, tw, 18);
                fl_color(TEXT_PRIMARY);
                fl_font(FL_HELVETICA, 10);
                fl_draw(tip, tx + 5, Fl::event_y() - 2);
            }
        }
    }

    int handle(int event) override {
        switch (event) {
        case FL_ENTER:
        case FL_LEAVE:
            hovered_block = -1;
            redraw();
            return 1;
        case FL_MOVE: {
            int old = hovered_block;
            hovered_block = block_at(Fl::event_x(), Fl::event_y());
            if (hovered_block != old) redraw();
            return 1;
        }
        case FL_PUSH:
            if (hovered_block >= 0)
                show_block_info(hovered_block);
            return 1;
        default:
            return Fl_Widget::handle(event);
        }
    }

private:
    int block_at(int mx, int my) {
        int bar_x = x() + 15, bar_y = y() + 30;
        int bar_w = w() - 30, bar_h = h() - 40;
        if (mx < bar_x || mx >= bar_x + bar_w || my < bar_y || my >= bar_y + bar_h)
            return -1;

        const int SEP = 3;
        MemoryBlock *curr = memory_list;
        double total_sqrt = 0;
        int num = 0;
        MemoryBlock *t = memory_list;
        while (t) { total_sqrt += std::sqrt((double)t->size); num++; t = t->next; }
        if (total_sqrt == 0) return -1;

        int draw_w = bar_w - (num - 1) * SEP;
        if (draw_w < num) draw_w = num;

        int rel = mx - bar_x, pos = 0, idx = 0;
        while (curr) {
            double sqrt_size = std::sqrt((double)curr->size);
            int bw = (int)(sqrt_size / total_sqrt * draw_w);
            if (bw < 2) bw = 2;
            if (pos + bw > draw_w) bw = draw_w - pos;
            if (rel >= pos && rel < pos + bw) return idx;
            pos += bw;
            curr = curr->next;
            if (curr) pos += SEP;
            idx++;
        }
        return -1;
    }

    void show_block_info(int idx) {
        MemoryBlock *curr = memory_list;
        for (int i = 0; i < idx && curr; i++) curr = curr->next;
        if (!curr) return;
        char buf[256];
        snprintf(buf, sizeof(buf),
                 "Block %d\nSize: %d KB\nStatus: %s",
                 idx, curr->size / 1024, curr->is_free ? "Free" : "Allocated");
        fl_alert("%s", buf);
    }
};

class MemoryPieWidget : public Fl_Widget {
public:
    MemoryPieWidget(int x_pos, int y_pos, int width, int height)
        : Fl_Widget(x_pos, y_pos, width, height, 0) {}

    void draw() override {
        fl_draw_box(FL_RFLAT_BOX, x(), y(), w(), h(), SURFACE_COLOR);

        fl_color(TEXT_PRIMARY);
        fl_font(FL_HELVETICA_BOLD, 13);
        fl_draw("Memory Usage", x() + 15, y() + 20);

        MemoryUsageStats stats = get_usage_stats();
        int free_bytes = stats.total_free;
        int used_bytes = MAX_RAM_SIZE - free_bytes;
        int total = MAX_RAM_SIZE;
        float free_ratio = (float)free_bytes / total;
        float used_ratio = (float)used_bytes / total;

        int pie_d = (h() < w() ? h() : w()) - 70;
        if (pie_d < 30) pie_d = 30;
        int cx = x() + w() / 2;
        int cy = y() + 45 + pie_d / 2;

        int used_angle = (int)(used_ratio * 360);
        if (used_angle >= 360 && used_ratio > 0) used_angle = 359;

        // Used portion (gray) starting from top (90 deg) going CCW
        if (used_angle > 0) {
            fl_color(fl_rgb_color(0x78, 0x78, 0x78));
            fl_pie(cx - pie_d/2, cy - pie_d/2, pie_d, pie_d, 90, 90 + used_angle);
        }
        // Free portion (green)
        if (free_ratio > 0) {
            fl_color(ACCENT_GREEN);
            fl_pie(cx - pie_d/2, cy - pie_d/2, pie_d, pie_d, 90 + used_angle, 90 + 360);
        }

        // Center percentage label
        char pct[16];
        snprintf(pct, sizeof(pct), "%.0f%%", used_ratio * 100);
        fl_color(TEXT_PRIMARY);
        fl_font(FL_HELVETICA_BOLD, 16);
        fl_draw(pct, cx - 25, cy - 8, 50, 16, FL_ALIGN_CENTER);
        fl_font(FL_HELVETICA, 10);
        fl_color(TEXT_SECONDARY);
        fl_draw("Used", cx - 25, cy + 10, 50, 12, FL_ALIGN_CENTER);

        // Legend
        int leg_x = x() + 30;
        int leg_y = y() + h() - 50;

        fl_color(ACCENT_GREEN);
        fl_rectf(leg_x, leg_y, 10, 10);
        fl_color(TEXT_SECONDARY);
        fl_font(FL_HELVETICA, 9);
        char free_lbl[48];
        snprintf(free_lbl, sizeof(free_lbl), "Free  %.1f MB (%.0f%%)",
                 (float)free_bytes/(1024*1024), free_ratio*100);
        fl_draw(free_lbl, leg_x + 15, leg_y + 9);

        fl_color(fl_rgb_color(0x78, 0x78, 0x78));
        fl_rectf(leg_x, leg_y + 16, 10, 10);
        fl_color(TEXT_SECONDARY);
        char used_lbl[48];
        snprintf(used_lbl, sizeof(used_lbl), "Used  %.1f MB (%.0f%%)",
                 (float)used_bytes/(1024*1024), used_ratio*100);
        fl_draw(used_lbl, leg_x + 15, leg_y + 25);
    }
};

struct SchedDialogData {
    Fl_Window *win;
    Fl_Choice *alg_choice;
};

// Forward declare for callbacks
class MiniOSDashboard;

struct SchedRunState {
    Fl_Window *popup;
    Fl_Browser *browser;
    PCB *snapshot;
    int n;
    int current;
    int cur_time;
};

static MiniOSDashboard *g_dashboard = nullptr;

extern "C" void gui_error_callback(const char* msg) {
    fl_alert("%s", msg);
}

class MiniOSDashboard : public Fl_Window {
    ProcessTable *proc_table;
    Fl_Browser *event_stream;
    MemoryBarWidget *mem_bar;
    GanttWidget *gantt_widget;
    std::streampos last_log_pos = 0;

    void update_gui() {
        // Update Processes
        proc_table->rows(process_count);
        proc_table->redraw();

        
        if (is_safe_state()) {
            GanttWidget::set_system_state("System State: SAFE", ACCENT_GREEN);
        } else {
            static char gui_reason[256];
            snprintf(gui_reason, sizeof(gui_reason), "System State: UNSAFE — %s", unsafe_reason);
            GanttWidget::set_system_state(gui_reason, ACCENT_RED);
        }
        gantt_widget->redraw();

        // Update Memory Bar
        mem_bar->redraw();

        // Update Event Stream
        std::ifstream log_file("emergency.log", std::ios::in);
        if (log_file.is_open()) {
            log_file.seekg(0, std::ios::end);
            std::streampos current_size = log_file.tellg();
            
            if (current_size > last_log_pos) {
                log_file.seekg(last_log_pos);
                std::string line;
                while (std::getline(log_file, line)) {
                    if (!line.empty()) {
                        event_stream->add(line.c_str());
                        event_stream->bottomline(event_stream->size()); // Auto-scroll
                        
                        std::string clean_line = line;
                        size_t pos = clean_line.find("] ");
                        if (clean_line.length() > 0 && clean_line[0] == '[' && pos != std::string::npos) {
                            clean_line = clean_line.substr(pos + 2);
                        }
                        latest_activity = clean_line;
                        latest_activity_time = time(NULL);
                        latest_is_mem_event = (clean_line.find("Allocated") != std::string::npos 
                                            || clean_line.find("allocated") != std::string::npos
                                            || clean_line.find("Memory freed") != std::string::npos
                                            || clean_line.find("Freed memory") != std::string::npos
                                            || clean_line.find("Failed to free") != std::string::npos
                                            || clean_line.find("free_memory") != std::string::npos);
                    }
                }
                log_file.clear(); // Clear EOF/fail flags so tellg() returns a valid position
                last_log_pos = log_file.tellg();
            }
            log_file.close();
        }

        redraw();
    }

    static void timer_cb(void* v) {
        ((MiniOSDashboard*)v)->update_gui();
        Fl::repeat_timeout(0.2, timer_cb, v);
    }

    struct MedWidgets {
        Fl_Int_Input *input;
        Fl_Slider *slider;
    };

    static void exit_cb(Fl_Widget*, void* v) {
        log_event("System Shutdown by the User");
        Fl::wait(0.5); //Creates a delay to log the event before shutting down
        ((Fl_Window*)v)->hide(); //Shutdown the system
    }

    static void name_choice_cb(Fl_Widget* w, void* v) {
        Fl_Choice *choice = (Fl_Choice*)w;
        MedWidgets *med = (MedWidgets*)v;
        if (strcmp(choice->text(), "POLICE UNIT") == 0) {
            med->input->value("0");
            med->input->deactivate();
            med->slider->value(0);
            med->slider->deactivate();
        } else {
            med->input->activate();
            med->slider->activate();
        }
    }

    static void submit_process_cb(Fl_Widget*, void* v) {
        CreateProcessDialogData *data = (CreateProcessDialogData*)v;
        
        const char* name = data->name_choice->text();
        int prio = atoi(data->prio_input->value());
        int burst = atoi(data->burst_input->value());
        int mem = atoi(data->mem_input->value());
        int veh = atoi(data->veh_input->value());
        int rad = atoi(data->rad_input->value());
        int med = atoi(data->med_input->value());
        
        if (prio <= 0) prio = 1;
        if (burst <= 0) burst = 50;
        if (burst > 100) burst = 100;
        if (mem <= 0) mem = 25;
        if (veh < 0) veh = 0;
        if (rad < 0) rad = 0;
        if (med < 0) med = 0;
        
        int pid = create_process(name, prio, burst, mem);
        
        if (pid != -1 && (veh > 0 || rad > 0 || med > 0)) {
            int request[NUM_RESOURCES] = {veh, rad, med};
            set_max_need(pid, request);
            char log_msg[128];
            snprintf(log_msg, sizeof(log_msg), "Max need set for PID %d: Veh=%d Rad=%d Med=%d", pid, veh, rad, med);
            log_event(log_msg);
        }
        
        data->win->hide();
        delete data;
    }

    static void create_process_cb(Fl_Widget*, void*) {
        Fl_Window *popup = new Fl_Window(580, 370, "Create New Process");
        
        Fl_Choice *name_ch = new Fl_Choice(140, 20, 150, 30, "Task Name:");
        name_ch->add("AMBULANCE");
        name_ch->add("POLICE UNIT");
        name_ch->add("FIRE BRIGED");
        name_ch->value(0);
        
        Fl_Int_Input *prio_in = new Fl_Int_Input(140, 60, 100, 30, "Priority (1-3):");
        prio_in->value("1");
        Fl_Slider *prio_sl = new Fl_Slider(250, 60, 300, 30);
        prio_sl->type(FL_HOR_SLIDER);
        prio_sl->bounds(1, 3);
        prio_sl->step(1);
        prio_sl->value(1);
        
        Fl_Int_Input *burst_in = new Fl_Int_Input(140, 100, 100, 30, "Burst Time (ms):");
        burst_in->value("50");
        Fl_Slider *burst_sl = new Fl_Slider(250, 100, 300, 30);
        burst_sl->type(FL_HOR_SLIDER);
        burst_sl->bounds(1, 100);
        burst_sl->step(1);
        burst_sl->value(50);
        
        Fl_Int_Input *mem_in = new Fl_Int_Input(140, 140, 100, 30, "Memory (KB):");
        mem_in->value("25");
        Fl_Slider *mem_sl = new Fl_Slider(250, 140, 300, 30);
        mem_sl->type(FL_HOR_SLIDER);
        mem_sl->bounds(1, 1000);
        mem_sl->step(1);
        mem_sl->value(25);
        
        Fl_Int_Input *veh_in = new Fl_Int_Input(140, 180, 100, 30, "Vehicles:");
        veh_in->value("0");
        Fl_Slider *veh_sl = new Fl_Slider(250, 180, 300, 30);
        veh_sl->type(FL_HOR_SLIDER);
        veh_sl->bounds(0, 5);
        veh_sl->step(1);
        veh_sl->value(0);
        
        Fl_Int_Input *rad_in = new Fl_Int_Input(140, 220, 100, 30, "Radios:");
        rad_in->value("0");
        Fl_Slider *rad_sl = new Fl_Slider(250, 220, 300, 30);
        rad_sl->type(FL_HOR_SLIDER);
        rad_sl->bounds(0, 3);
        rad_sl->step(1);
        rad_sl->value(0);
        
        Fl_Int_Input *med_in = new Fl_Int_Input(140, 260, 100, 30, "Medical Kits:");
        med_in->value("0");
        Fl_Slider *med_sl = new Fl_Slider(250, 260, 300, 30);
        med_sl->type(FL_HOR_SLIDER);
        med_sl->bounds(0, 4);
        med_sl->step(1);
        med_sl->value(0);
        
        MedWidgets *med_widgets = new MedWidgets;
        med_widgets->input = med_in;
        med_widgets->slider = med_sl;
        name_ch->callback(name_choice_cb, med_widgets);
        
        Fl_Button *submit = new Fl_Button(240, 310, 100, 30, "Submit");
        submit->box(FL_RFLAT_BOX);
        submit->color(ACCENT_BLUE);
        submit->labelcolor(FL_WHITE);
        
        CreateProcessDialogData *data = new CreateProcessDialogData;
        data->win = popup;
        data->name_choice = name_ch;
        data->prio_input = prio_in;
        data->prio_slider = prio_sl;
        data->burst_input = burst_in;
        data->burst_slider = burst_sl;
        data->mem_input = mem_in;
        data->mem_slider = mem_sl;
        data->veh_input = veh_in;
        data->veh_slider = veh_sl;
        data->rad_input = rad_in;
        data->rad_slider = rad_sl;
        data->med_input = med_in;
        data->med_slider = med_sl;

        // Link sliders and inputs to callbacks
        prio_sl->callback(sync_prio_slider_cb, data);
        prio_in->callback(sync_prio_input_cb, data);
        burst_sl->callback(sync_burst_slider_cb, data);
        burst_in->callback(sync_burst_input_cb, data);
        mem_sl->callback(sync_mem_slider_cb, data);
        mem_in->callback(sync_mem_input_cb, data);
        veh_sl->callback(sync_veh_slider_cb, data);
        veh_in->callback(sync_veh_input_cb, data);
        rad_sl->callback(sync_rad_slider_cb, data);
        rad_in->callback(sync_rad_input_cb, data);
        med_sl->callback(sync_med_slider_cb, data);
        med_in->callback(sync_med_input_cb, data);
        
        submit->callback(submit_process_cb, data);
        
        popup->end();
        popup->set_modal();
        popup->show();
    }

    static void sched_start_cb(void* v) {
        SchedRunState *s = (SchedRunState*)v;
        PCB *p = &s->snapshot[s->current];

        // Find the process in the original table
        int k = -1;
        for (int idx = 0; idx < process_count; idx++) {
            if (process_table[idx].pid == p->pid) {
                k = idx;
                break;
            }
        }

        char buf[200];
        snprintf(buf, sizeof(buf), "@b%s [PID %d] >>> RUNNING <<<",
                 p->name, p->pid);
        s->browser->add(buf);
        s->browser->bottomline(s->browser->size());

        change_state(p->pid, RUNNING);

        int original_burst = p->burst_time;
        split_burst(p->pid);
        int executed_time = original_burst - process_table[k].remaining_burst_time;
        if (executed_time < 1) executed_time = 1;

        double delay = executed_time / 1000.0;
        Fl::repeat_timeout(delay, sched_complete_cb, s);
    }

    static void sched_complete_cb(void* v) {
        SchedRunState *s = (SchedRunState*)v;
        PCB *p = &s->snapshot[s->current];

        // Find the process in the original table
        int k = -1;
        for (int idx = 0; idx < process_count; idx++) {
            if (process_table[idx].pid == p->pid) {
                k = idx;
                break;
            }
        }

        char buf[200];
        if (k != -1 && process_table[k].remaining_burst_time <= 0) {
            // Terminate if done
            int wt = s->cur_time - p->arrival_time;
            if (wt < 0) wt = 0;
            int tat = wt + p->burst_time;
            p->waiting_time = wt;
            p->turnaround_time = tat;
            s->cur_time += p->burst_time;
            
            snprintf(buf, sizeof(buf), "  %s [PID %d] COMPLETED (wait %d ms, turnaround %d ms)",
                     p->name, p->pid, wt, tat);
            s->browser->add(buf);
            s->browser->bottomline(s->browser->size());
            
            change_state(p->pid, TERMINATED);
            free_memory_silent(p->pid);
            release_all_resources(p->pid);
            
            for (int j = k; j < process_count - 1; j++) {
                process_table[j] = process_table[j + 1];
            }
            process_count--;
            
            char log_msg[100];
            snprintf(log_msg, sizeof(log_msg), "Scheduler: %s executed (%d ms)", p->name, p->burst_time);
            log_event(log_msg);
        } else {
            // Still has remaining burst time - move to WAITING
            int wt = s->cur_time - p->arrival_time;
            if (wt < 0) wt = 0;
            p->waiting_time = wt;
            s->cur_time += (p->burst_time - process_table[k].remaining_burst_time);
            
            snprintf(buf, sizeof(buf), "  %s [PID %d] MOVED TO WAITING (remaining %d ms)",
                     p->name, p->pid, process_table[k].remaining_burst_time);
            s->browser->add(buf);
            s->browser->bottomline(s->browser->size());
            
            char log_msg[100];
            snprintf(log_msg, sizeof(log_msg), "Scheduler: %s moved to WAITING (remaining %d ms)",
                     p->name, process_table[k].remaining_burst_time);
            log_event(log_msg);
        }

        s->current++;

        if (s->current >= s->n) {
            Fl::repeat_timeout(0.5, sched_finish_cb, s);
        } else {
            Fl::repeat_timeout(0.3, sched_start_cb, s);
        }
    }

    static void sched_finish_cb(void* v) {
        SchedRunState *s = (SchedRunState*)v;

        s->popup->hide();

        g_dashboard->build_gantt_from_snapshot(s->snapshot, s->n);
        Fl::redraw();

        delete[] s->snapshot;
        delete s;
    }

    void build_gantt_from_snapshot(PCB snapshot[], int n) {
        if (gantt_metrics.valid) {
            GanttRun past;
            past.entries = std::move(gantt_data);
            past.table   = std::move(gantt_table);
            past.metrics = gantt_metrics;
            past.time    = gantt_chart_time;
            gantt_history.push_back(std::move(past));
        }
        gantt_data.clear();
        gantt_table.clear();

        for (int i = 0; i < n; i++) {
            GanttEntry e;
            strncpy(e.name, snapshot[i].name, 29);
            e.name[29] = '\0';
            e.start    = snapshot[i].waiting_time;
            e.duration = snapshot[i].burst_time;
            e.color    = GANTT_COLORS[i % 8];
            gantt_data.push_back(e);

            GanttTableRow row;
            strncpy(row.name, snapshot[i].name, 29); row.name[29] = '\0';
            row.arrival    = snapshot[i].arrival_time;
            row.burst      = snapshot[i].burst_time;
            row.waiting    = snapshot[i].waiting_time;
            row.turnaround = snapshot[i].turnaround_time;
            gantt_table.push_back(row);
        }

        if (n > 0) {
            SchedMetrics m = compute_sched_metrics(snapshot, n);
            gantt_metrics.avg_wait      = m.avg_wait;
            gantt_metrics.avg_turnaround = m.avg_turnaround;
            gantt_metrics.cpu_util      = m.cpu_util;
            gantt_metrics.valid         = true;
            gantt_chart_time            = time(NULL);
        }
    }

    static void submit_sched_cb(Fl_Widget*, void* v) {
        SchedDialogData *data = (SchedDialogData*)v;
        int alg = data->alg_choice->value();

        data->win->hide();
        delete data;

        if (g_dashboard == nullptr) return;

        PCB snapshot_buf[MAX_PROCESSES];
        int n = 0;
        for (int i = 0; i < process_count; i++)
            if (process_table[i].state == READY || process_table[i].state == WAITING) snapshot_buf[n++] = process_table[i];

        if (n == 0) {
            fl_alert("No processes in READY or WAITING state to schedule.");
            return;
        }

        if (alg == 1) {
            for (int i = 0; i < n-1; i++)
                for (int j = 0; j < n-i-1; j++)
                    if (snapshot_buf[j].priority > snapshot_buf[j+1].priority)
                    { PCB t = snapshot_buf[j]; snapshot_buf[j] = snapshot_buf[j+1]; snapshot_buf[j+1] = t; }
        }

        PCB *snapshot = new PCB[n];
        memcpy(snapshot, snapshot_buf, n * sizeof(PCB));

        Fl_Window *popup = new Fl_Window(550, 300, "Scheduler Running...");
        Fl_Browser *browser = new Fl_Browser(10, 10, 530, 250);
        browser->box(FL_NO_BOX);
        browser->color(fl_rgb_color(0x0D, 0x11, 0x17));
        browser->textcolor(fl_rgb_color(0xE0, 0xE0, 0xE0));
        browser->textfont(FL_COURIER);
        browser->textsize(13);

        for (int i = 0; i < n; i++) {
            char buf[128];
            snprintf(buf, sizeof(buf), "  %s [PID %d]  WAITING (%d ms)",
                     snapshot[i].name, snapshot[i].pid, snapshot[i].burst_time);
            browser->add(buf);
        }
        browser->add("---");
        popup->end();
        popup->set_modal();
        popup->show();

        SchedRunState *s = new SchedRunState;
        s->popup = popup;
        s->browser = browser;
        s->snapshot = snapshot;
        s->n = n;
        s->current = 0;
        s->cur_time = 0;

        Fl::add_timeout(0.5, sched_start_cb, s);
    }

    static void run_sched_cb(Fl_Widget*, void*) {
        Fl_Window *popup = new Fl_Window(250, 110, "Run Scheduler");
        Fl_Choice *alg_ch = new Fl_Choice(90, 20, 120, 30, "Algorithm:");
        alg_ch->add("FCFS");
        alg_ch->add("Priority");
        alg_ch->value(0);
        
        Fl_Button *submit = new Fl_Button(75, 65, 100, 30, "Run");
        submit->box(FL_RFLAT_BOX);
        submit->color(ACCENT_BLUE);
        submit->labelcolor(FL_WHITE);
        
        SchedDialogData *data = new SchedDialogData;
        data->win = popup;
        data->alg_choice = alg_ch;
        
        submit->callback(submit_sched_cb, data);
        
        popup->end();
        popup->set_modal();
        popup->show();
    }

    // ---- Process Action Helpers ----
    static void pid_action_cb(Fl_Widget*, void* v) {
        // v encodes: low 16 bits = action (0=suspend,1=resume,2=terminate), high bits = ptr to struct
        // Use a simple wrapper struct instead
        struct PidData { Fl_Window *win; Fl_Int_Input *pid_in; int action; };
        PidData *d = (PidData*)v;
        int pid = atoi(d->pid_in->value());
        if (d->action == 0)      suspend_process(pid);
        else if (d->action == 1) {
            if (!has_all_resources(pid)) {
                set_resume_error();
            } else {
                resume_process(pid);
            }
        }
        else                     terminate_process(pid);
        d->win->hide();
        delete d;
    }

    static void make_pid_popup(const char* title, int action, Fl_Color btn_color) {
        struct PidData { Fl_Window *win; Fl_Int_Input *pid_in; int action; };
        Fl_Window *popup = new Fl_Window(260, 110, title);
        Fl_Int_Input *pid_in = new Fl_Int_Input(100, 20, 130, 30, "Process ID:");
        Fl_Button *ok = new Fl_Button(80, 65, 100, 30, title);
        ok->box(FL_RFLAT_BOX);
        ok->color(btn_color);
        ok->labelcolor(FL_WHITE);
        PidData *d = new PidData;
        d->win    = popup;
        d->pid_in = pid_in;
        d->action = action;
        ok->callback(pid_action_cb, d);
        popup->end();
        popup->set_modal();
        popup->show();
    }

    static void suspend_cb(Fl_Widget*, void*)  { make_pid_popup("Suspend",   0, ACCENT_ORANGE); }
    static void resume_cb(Fl_Widget*, void*)   { make_pid_popup("Resume",    1, ACCENT_GREEN);  }
    static void terminate_cb(Fl_Widget*, void*){ make_pid_popup("Terminate", 2, ACCENT_RED);    }

    // ---- Process Manager (popup listing processes with Manage buttons) ----
    static void manage_processes_cb(Fl_Widget*, void*) {
        if (process_count == 0) return;

        int ph = process_count * 34 + 30;
        if (ph > 400) ph = 400;
        Fl_Window *popup = new Fl_Window(400, ph, "Process Manager");
        popup->color(BG_COLOR);

        for (int i = 0; i < process_count; i++) {
            int pid = process_table[i].pid;
            int y = i * 34 + 10;

            char label[128];
            snprintf(label, sizeof(label), "%d: %s", pid, process_table[i].name);

            Fl_Box *lbl = new Fl_Box(10, y, 180, 28, label);
            lbl->align(FL_ALIGN_LEFT | FL_ALIGN_CENTER);
            lbl->color(BG_COLOR);
            lbl->labelcolor(TEXT_PRIMARY);
            lbl->labelfont(FL_COURIER);
            lbl->labelsize(11);

            int *pid_ptr = new int;
            *pid_ptr = pid;
            Fl_Button *manage = new Fl_Button(280, y, 100, 28, "Manage");
            manage->box(FL_RFLAT_BOX);
            manage->color(ACCENT_BLUE);
            manage->labelcolor(FL_WHITE);
            manage->labelsize(10);
            manage->callback(open_single_popup_cb, pid_ptr);
        }

        popup->end();
        popup->set_modal();
        popup->show();
    }

    static void open_single_popup_cb(Fl_Widget*, void* v) {
        int pid = *(int*)v;
        delete (int*)v;
        show_process_popup(pid);
    }

    static void close_log_viewer_cb(Fl_Widget*, void* v) {
        ((Fl_Window*)v)->hide();
    }

    static void view_logs_cb(Fl_Widget*, void*) {
        Fl_Window *log_win = new Fl_Window(900, 650, "Event Log Viewer");
        log_win->color(BG_COLOR);

        Fl_Browser *log_browser = new Fl_Browser(10, 10, 880, 590);
        log_browser->box(FL_NO_BOX);
        log_browser->color(fl_rgb_color(0x0D, 0x11, 0x17));
        log_browser->textcolor(TEXT_SECONDARY);
        log_browser->textfont(FL_COURIER);
        log_browser->textsize(13);

        std::ifstream log_file("emergency.log", std::ios::in);
        if (log_file.is_open()) {
            std::string line;
            while (std::getline(log_file, line)) {
                if (!line.empty()) {
                    log_browser->add(line.c_str());
                }
            }
            log_file.close();
        }
        log_browser->bottomline(log_browser->size());

        Fl_Button *close_btn = new Fl_Button(400, 610, 100, 28, "Close");
        close_btn->box(FL_RFLAT_BOX);
        close_btn->color(ACCENT_RED);
        close_btn->labelcolor(FL_WHITE);
        close_btn->callback(close_log_viewer_cb, log_win);

        log_win->end();
        log_win->set_modal();
        log_win->show();
    }

    static void alloc_mem_cb(Fl_Widget*, void*) {
        const char *pid_str = fl_input("Enter Process ID to allocate memory:");
        if (!pid_str) return;
        int pid = atoi(pid_str);
        int idx = find_process_by_pid(pid);
        if (idx == -1) {
            fl_alert("Process %d not found.", pid);
            return;
        }
        if (process_table[idx].state != NEW) {
            fl_alert("Process %d is not in NEW state.", pid);
            return;
        }
        int strat = fl_choice("Select Memory Allocation Strategy",
                              "First Fit", "Best Fit", NULL);
        if (strat < 0) return;
        set_algorithm((allocStrategies)strat);
        int result = alloc_memory(pid, process_table[idx].memory_required);
        if (result != -1) {
            change_state(pid, READY);
            char log_msg[128];
            snprintf(log_msg, sizeof(log_msg),
                     "Allocated %d KB to PID %d (%s) -> READY",
                     process_table[idx].memory_required, pid, process_table[idx].name);
            log_event(log_msg);
        } else {
            fl_alert("Memory allocation failed for PID %d.", pid);
        }
        latest_activity = "Memory allocated for PID " + std::to_string(pid);
        latest_activity_time = time(NULL);
        latest_is_mem_event = true;
    }

    struct ResourceWindowData {
        Fl_Box *veh_label;
        Fl_Box *rad_label;
        Fl_Box *med_label;
    };

    static void resources_timer_cb(void* v) {
        ResourceWindowData *data = (ResourceWindowData*)v;
        char buf[64];

        snprintf(buf, sizeof(buf), "Vehicles: %d", available[0]);
        data->veh_label->copy_label(buf);

        snprintf(buf, sizeof(buf), "Radios: %d", available[1]);
        data->rad_label->copy_label(buf);

        snprintf(buf, sizeof(buf), "Medical Kits: %d", available[2]);
        data->med_label->copy_label(buf);

        Fl::repeat_timeout(0.15, resources_timer_cb, v);
    }

    static void close_resources_window_cb(Fl_Widget* w, void* v) {
        Fl::remove_timeout(resources_timer_cb, v);
        delete (ResourceWindowData*)v;
        w->window()->hide();
    }

    static void resources_cb(Fl_Widget*, void*) {
        Fl_Window *win = new Fl_Window(300, 180, "Resources");
        win->color(BG_COLOR);

        char buf[64];

        snprintf(buf, sizeof(buf), "Vehicles: %d", available[0]);
        Fl_Box *veh = new Fl_Box(30, 30, 240, 25, "");
        veh->copy_label(buf);
        veh->labelcolor(TEXT_PRIMARY);
        veh->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
        veh->labelsize(16);

        snprintf(buf, sizeof(buf), "Radios: %d", available[1]);
        Fl_Box *rad = new Fl_Box(30, 65, 240, 25, "");
        rad->copy_label(buf);
        rad->labelcolor(TEXT_PRIMARY);
        rad->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
        rad->labelsize(16);

        snprintf(buf, sizeof(buf), "Medical Kits: %d", available[2]);
        Fl_Box *med = new Fl_Box(30, 100, 240, 25, "");
        med->copy_label(buf);
        med->labelcolor(TEXT_PRIMARY);
        med->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
        med->labelsize(16);

        ResourceWindowData *data = new ResourceWindowData;
        data->veh_label = veh;
        data->rad_label = rad;
        data->med_label = med;

        Fl_Button *close = new Fl_Button(100, 140, 100, 28, "Close");
        close->box(FL_RFLAT_BOX);
        close->color(ACCENT_RED);
        close->labelcolor(FL_WHITE);
        close->callback(close_resources_window_cb, data);

        win->end();
        win->set_modal();
        Fl::add_timeout(0.15, resources_timer_cb, data);
        win->show();
    }

class GanttBarWidget : public Fl_Widget {
public:
    GanttBarWidget(int x_pos, int y_pos, int width, int height)
        : Fl_Widget(x_pos, y_pos, width, height, 0) {}

    void draw() override {
        fl_draw_box(FL_FLAT_BOX, x(), y(), w(), h(), fl_rgb_color(0x15, 0x1B, 0x24)); // SURFACE_COLOR
        if (gantt_data.empty()) return;

        int total_time = 0;
        for (auto &e : gantt_data) total_time += e.duration;
        if (total_time == 0) return;

        int pad_l = 15, pad_r = 15;
        int draw_w = w() - pad_l - pad_r;
        int bar_h  = 36;
        int bar_y  = y() + 45;

        fl_color(fl_rgb_color(0xE0, 0xE0, 0xE0)); // TEXT_PRIMARY
        fl_font(FL_HELVETICA_BOLD, 12);
        fl_draw("Execution Sequence", x() + pad_l, y() + 25);

        int cur_x = x() + pad_l;
        for (int i = 0; i < (int)gantt_data.size(); i++) {
            auto &e = gantt_data[i];
            int bw = (int)((float)e.duration / total_time * draw_w);
            if (bw < 2) bw = 2;

            fl_draw_box(FL_FLAT_BOX, cur_x, bar_y, bw, bar_h, e.color);

            fl_color(FL_WHITE);
            fl_font(FL_HELVETICA_BOLD, 10);
            if (bw > 20) fl_draw(e.name, cur_x + 3, bar_y + bar_h / 2 + 4, bw - 6, 0, FL_ALIGN_LEFT | FL_ALIGN_CLIP);

            char ts[16];
            snprintf(ts, sizeof(ts), "%d", e.start);
            fl_color(fl_rgb_color(0x90, 0xA4, 0xAE));
            fl_font(FL_HELVETICA, 9);
            fl_draw(ts, cur_x, bar_y + bar_h + 14);

            cur_x += bw;
        }

        char ts_end[16];
        snprintf(ts_end, sizeof(ts_end), "%d ms", total_time);
        fl_color(fl_rgb_color(0x90, 0xA4, 0xAE));
        fl_font(FL_HELVETICA, 9);
        fl_draw(ts_end, x() + pad_l + draw_w - 30, bar_y + bar_h + 14);

        fl_color(fl_rgb_color(0x37, 0x47, 0x51));
        fl_line(x() + pad_l, bar_y + bar_h + 2, x() + pad_l + draw_w, bar_y + bar_h + 2);
    }
};

    static void gantt_details_cb(Fl_Widget*, void*) {
        int num_runs = (int)gantt_history.size() + (gantt_metrics.valid ? 1 : 0);
        if (num_runs == 0) {
            Fl_Window *win = new Fl_Window(600, 250, "Gantt Chart Details");
            win->color(BG_COLOR);
            Fl_Box *msg = new Fl_Box(20, 100, 560, 30, "No scheduling data available. Please run the scheduler.");
            msg->labelcolor(TEXT_SECONDARY);
            msg->labelsize(16);
            msg->align(FL_ALIGN_CENTER);
            win->end();
            win->show();
            return;
        }

        int total_h = 50 + num_runs * 200;
        if (total_h < 550) total_h = 550;
        if (total_h > 900) total_h = 900;
        Fl_Window *win = new Fl_Window(620, total_h, "Gantt Chart History");
        win->color(BG_COLOR);

        Fl_Scroll *scroll = new Fl_Scroll(10, 10, 600, total_h - 50);
        scroll->color(BG_COLOR);
        scroll->type(Fl_Scroll::VERTICAL);

        int y_pos = 10;
        char buf[200];
        int run_num = 1;

        for (int hi = 0; hi < (int)gantt_history.size(); hi++) {
            char label[64];
            struct tm *lt = localtime(&gantt_history[hi].time);
            snprintf(label, sizeof(label), "Run %d  [%02d:%02d:%02d]", run_num++,
                     lt->tm_hour, lt->tm_min, lt->tm_sec);
            std::vector<GanttTableRow> &tbl = gantt_history[hi].table;
            if (tbl.empty()) continue;

            Fl_Box *hdr = new Fl_Box(20, y_pos, 560, 24, 0);
            hdr->copy_label(label);
            hdr->labelcolor(ACCENT_BLUE);
            hdr->labelfont(FL_HELVETICA_BOLD);
            hdr->labelsize(14);
            hdr->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
            y_pos += 28;

            Fl_Browser *br = new Fl_Browser(20, y_pos, 560, (int)tbl.size() * 20 + 40);
            br->color(SURFACE_COLOR);
            br->textcolor(TEXT_PRIMARY);
            br->textfont(FL_COURIER);
            br->textsize(13);
            br->add("Process Name             | Arr | Burst | Wait | Turnaround");
            br->add("-------------------------+-----+-------+------+-----------");
            for (int i = 0; i < (int)tbl.size(); i++) {
                snprintf(buf, sizeof(buf), "%-24s | %3d | %5d | %4d | %10d",
                         tbl[i].name, tbl[i].arrival, tbl[i].burst,
                         tbl[i].waiting, tbl[i].turnaround);
                br->add(buf);
            }
            y_pos += br->h() + 5;

            if (gantt_history[hi].metrics.valid) {
                GanttMetrics &met = gantt_history[hi].metrics;
                Fl_Box *m = new Fl_Box(20, y_pos, 560, 50, "");
                m->box(FL_RFLAT_BOX);
                m->color(SURFACE_COLOR);
                snprintf(buf, sizeof(buf),
                         "Avg Wait: %.2f ms  |  Avg Turnaround: %.2f ms  |  CPU Util: %.2f%%",
                         met.avg_wait, met.avg_turnaround, met.cpu_util);
                m->copy_label(buf);
                m->labelcolor(ACCENT_BLUE);
                m->labelfont(FL_COURIER_BOLD);
                m->labelsize(12);
                m->align(FL_ALIGN_CENTER | FL_ALIGN_INSIDE);
                y_pos += 55;
            }
            y_pos += 10;
        }

        if (gantt_metrics.valid) {
            Fl_Box *hdr = new Fl_Box(20, y_pos, 560, 24, "Run (Latest)");
            hdr->labelcolor(ACCENT_BLUE);
            hdr->labelfont(FL_HELVETICA_BOLD);
            hdr->labelsize(14);
            hdr->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
            y_pos += 28;

            Fl_Browser *br = new Fl_Browser(20, y_pos, 560, (int)gantt_table.size() * 20 + 40);
            br->color(SURFACE_COLOR);
            br->textcolor(TEXT_PRIMARY);
            br->textfont(FL_COURIER);
            br->textsize(13);
            br->add("Process Name             | Arr | Burst | Wait | Turnaround");
            br->add("-------------------------+-----+-------+------+-----------");
            for (int i = 0; i < (int)gantt_table.size(); i++) {
                snprintf(buf, sizeof(buf), "%-24s | %3d | %5d | %4d | %10d",
                         gantt_table[i].name, gantt_table[i].arrival, gantt_table[i].burst,
                         gantt_table[i].waiting, gantt_table[i].turnaround);
                br->add(buf);
            }
            y_pos += br->h() + 5;

            {
                Fl_Box *m = new Fl_Box(20, y_pos, 560, 50, "");
                m->box(FL_RFLAT_BOX);
                m->color(SURFACE_COLOR);
                snprintf(buf, sizeof(buf),
                         "Avg Wait: %.2f ms  |  Avg Turnaround: %.2f ms  |  CPU Util: %.2f%%",
                         gantt_metrics.avg_wait, gantt_metrics.avg_turnaround, gantt_metrics.cpu_util);
                m->copy_label(buf);
                m->labelcolor(ACCENT_BLUE);
                m->labelfont(FL_COURIER_BOLD);
                m->labelsize(12);
                m->align(FL_ALIGN_CENTER | FL_ALIGN_INSIDE);
                y_pos += 55;
            }
            y_pos += 10;
        }

        scroll->end();
        win->end();
        win->show();
    }

    static void mem_stats_cb(Fl_Widget*, void*) {
        Fl_Window *win = new Fl_Window(1000, 700, "Memory Statistics");
        win->color(BG_COLOR);

        Fl_Browser *browser = new Fl_Browser(10, 10, 540, 640);
        browser->box(FL_NO_BOX);
        browser->color(fl_rgb_color(0x0D, 0x11, 0x17));
        browser->textcolor(TEXT_SECONDARY);
        browser->textfont(FL_COURIER);
        browser->textsize(14);

        MemoryBlock *curr = memory_list;
        char buf[512];
        browser->add("--- Memory Blocks ---");
        browser->add("ID\tSize (KB)\tAddr\tStatus\tPID\tAlloc'd (KB)");
        while (curr) {
            snprintf(buf, sizeof(buf), "%d\t%d\t\t%d\t%s\t%d\t%d",
                     curr->block_id, curr->size / 1024, curr->start_addr,
                     curr->is_free ? "FREE" : "USED",
                     curr->is_free ? -1 : curr->pid,
                     curr->is_free ? 0 : curr->allocated_size / 1024);
            browser->add(buf);
            curr = curr->next;
        }
        browser->bottomline(browser->size());

        // Memory Usage pie chart (right side, top)
        MemoryPieWidget *pie = new MemoryPieWidget(560, 10, 430, 280);

        // Usage statistics labels (right side, below pie)
        MemoryUsageStats s = get_usage_stats();

        const char *statNames[5] = {"Actual Used:", "Wasted (Frag):", "Free Space:", "Active Processes:", "Fragmentation Rate:"};
        char statBuf[5][64];
        Fl_Color statColors[5] = {ACCENT_BLUE, ACCENT_ORANGE, ACCENT_GREEN, TEXT_PRIMARY, ACCENT_RED};

        snprintf(statBuf[0], sizeof(statBuf[0]), "%.2f MB", (float)s.total_actual_used / (1024.0f * 1024.0f));
        snprintf(statBuf[1], sizeof(statBuf[1]), "%.2f MB", s.internal_frag / (1024.0f * 1024.0f));
        snprintf(statBuf[2], sizeof(statBuf[2]), "%.2f MB", (float)s.total_free / (1024.0f * 1024.0f));
        snprintf(statBuf[3], sizeof(statBuf[3]), "%d", s.num_processes);
        snprintf(statBuf[4], sizeof(statBuf[4]), "%.2f%%", s.frag_percent);

        for (int i = 0; i < 5; i++) {
            int sy = 300 + i * 25;
            Fl_Box *lbl = new Fl_Box(570, sy, 200, 22, statNames[i]);
            lbl->labelcolor(TEXT_SECONDARY);
            lbl->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
            lbl->labelsize(13);

            Fl_Box *val = new Fl_Box(750, sy, 230, 22, "");
            val->copy_label(statBuf[i]);
            val->labelcolor(statColors[i]);
            val->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
            val->labelsize(13);
            val->labelfont(FL_HELVETICA_BOLD);
        }

        Fl_Button *close = new Fl_Button(450, 660, 100, 28, "Close");
        close->box(FL_RFLAT_BOX);
        close->color(ACCENT_RED);
        close->labelcolor(FL_WHITE);
        close->callback(close_log_viewer_cb, win);

        win->end();
        win->set_modal();
        win->show();
    }

    static void free_mem_cb(Fl_Widget*, void*) {
        const char *pid_str = fl_input("Enter Process ID to free memory:");
        if (!pid_str) return;
        int pid = atoi(pid_str);
        free_memory(pid);
        char log_msg[128];
        snprintf(log_msg, sizeof(log_msg), "Freed memory for PID %d", pid);
        log_event(log_msg);
        latest_activity = "Freed memory for PID " + std::to_string(pid);
        latest_activity_time = time(NULL);
        latest_is_mem_event = true;
    }

public:
    void handle_error(const char* msg) {
        if (event_stream) {
            char buf[512];
            snprintf(buf, sizeof(buf), "@b[ERROR] %s", msg);
            event_stream->add(buf);
            event_stream->bottomline(event_stream->size());
        }
        fl_alert("%s", msg);
    }

    MiniOSDashboard(int W, int H) : Fl_Window(W, H, "miniOS Industrial Dashboard") {
        g_dashboard = this;
        set_error_handler(gui_error_callback);
        color(BG_COLOR);

        // Header
        Fl_Box *header = new Fl_Box(20, 10, 500, 50, "EMERGENCY RESPONSE CENTRE");
        header->labelcolor(TEXT_PRIMARY);
        header->labelsize(28);
        header->labelfont(FL_HELVETICA_BOLD);
        header->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);

        // Off Button
        Fl_Button *off_btn = new Fl_Button(1120, 20, 60, 30, "\u23FB");
        off_btn->box(FL_RFLAT_BOX);
        off_btn->color(ACCENT_RED);
        off_btn->labelcolor(FL_WHITE);
        off_btn->callback(exit_cb, this);

        const int gap = 24;
        Fl_Button *resources_btn = new Fl_Button(560, 20, 105, 30, "Resources");
        resources_btn->box(FL_RFLAT_BOX);
        resources_btn->color(ACCENT_BLUE);
        resources_btn->labelcolor(FL_WHITE);
        resources_btn->callback(resources_cb);

        Fl_Button *mem_stats_btn = new Fl_Button(689, 20, 120, 30, "Mem Stats");
        mem_stats_btn->box(FL_RFLAT_BOX);
        mem_stats_btn->color(ACCENT_BLUE);
        mem_stats_btn->labelcolor(FL_WHITE);
        mem_stats_btn->callback(mem_stats_cb);

        Fl_Button *gantt_btn = new Fl_Button(833, 20, 120, 30, "Gantt Chart");
        gantt_btn->box(FL_RFLAT_BOX);
        gantt_btn->color(ACCENT_BLUE);
        gantt_btn->labelcolor(FL_WHITE);
        gantt_btn->callback(gantt_details_cb);

        Fl_Button *run_sched_btn = new Fl_Button(977, 20, 120, 30, "Run Scheduler");
        run_sched_btn->box(FL_RFLAT_BOX);
        run_sched_btn->color(ACCENT_BLUE);
        run_sched_btn->labelcolor(FL_WHITE);
        run_sched_btn->callback(run_sched_cb);

        // --- TOP ROW ---
        // Live Gantt Chart Widget (full width)
        gantt_widget = new GanttWidget(20, 70, 1160, 225);
        
        // Memory Bar (partition-style, below Process Widget)
        mem_bar = new MemoryBarWidget(20, 565, 1160, 65);

        // Free Memory button (inside Memory Bar, far right)
        Fl_Button *free_btn = new Fl_Button(1035, 568, 130, 26, "Free Memory");
        free_btn->box(FL_RFLAT_BOX);
        free_btn->color(ACCENT_RED);
        free_btn->labelcolor(FL_WHITE);
        free_btn->callback(free_mem_cb);

        // --- BOTTOM ROW ---
        // Process Widget
        StyledBox *proc_box = new StyledBox(20, 315, 1160, 245, "Process Table");
        proc_table = new ProcessTable(35, 355, 1130, 185);
        proc_table->end();

        // Event Stream
        StyledBox *log_box = new StyledBox(20, 645, 1160, 140, "Persistent Event Stream");
        event_stream = new Fl_Browser(35, 680, 1020, 100);
        event_stream->box(FL_NO_BOX);
        event_stream->color(fl_rgb_color(0x0D, 0x11, 0x17));
        event_stream->selection_color(fl_rgb_color(0x0D, 0x11, 0x17));
        event_stream->textcolor(TEXT_SECONDARY);
        event_stream->textfont(FL_COURIER);
        event_stream->add("System boot sequence completed...");

        Fl_Button *view_log_btn = new Fl_Button(1060, 650, 105, 25, "View Logs");
        view_log_btn->box(FL_RFLAT_BOX);
        view_log_btn->color(ACCENT_BLUE);
        view_log_btn->labelcolor(FL_WHITE);
        view_log_btn->callback(view_logs_cb);

        // Buttons
        Fl_Button *create_btn = new Fl_Button(1035, 320, 130, 30, "+ Create Process");
        create_btn->box(FL_RFLAT_BOX);
        create_btn->color(ACCENT_BLUE);
        create_btn->labelcolor(FL_WHITE);
        create_btn->callback(create_process_cb);


        resizable(this);
        end();
        Fl::add_timeout(0.2, timer_cb, this);
    }
};

int main(int argc, char **argv) {
    // Initialize Backend State
    init_logger();
    clear_log();
    init_memory();
    init_paging();
    init_resources();
    init_file_management();
    
    MiniOSDashboard *win = new MiniOSDashboard(1200, 800);
    win->show(argc, argv);
    return Fl::run();
}