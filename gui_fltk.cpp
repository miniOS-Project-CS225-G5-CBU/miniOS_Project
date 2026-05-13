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
#include <iostream>
#include <vector>
#include <string>
#include <fstream>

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

// Custom Box for Modern Look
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

// Process Table using Fl_Browser for simplicity in multi-column look
class ProcessBrowser : public Fl_Browser {
public:
    ProcessBrowser(int x_pos, int y_pos, int width, int height, const char* label_str = 0) : Fl_Browser(x_pos, y_pos, width, height, label_str) {
        static int widths[] = {80, 150, 100, 80, 80, 80, 0};
        column_widths(widths);
        column_char('\t');
        color(SURFACE_COLOR);
        textcolor(TEXT_PRIMARY);
        textsize(12);
        box(FL_NO_BOX);
    }
};

struct CreateProcessDialogData {
    Fl_Window *win;
    Fl_Choice *name_choice;
    Fl_Int_Input *prio_input;
    Fl_Int_Input *burst_input;
    Fl_Int_Input *mem_input;
};

struct AllocDialogData {
    Fl_Window *win;
    Fl_Int_Input *pid_input;
    Fl_Choice *strat_choice;
};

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
public:
    GanttWidget(int x_pos, int y_pos, int width, int height)
        : Fl_Widget(x_pos, y_pos, width, height, 0) {}

    void draw() override {
        fl_draw_box(FL_RFLAT_BOX, x(), y(), w(), h(), fl_rgb_color(0x15, 0x1B, 0x24));

        // Title
        fl_color(fl_rgb_color(0xE0, 0xE0, 0xE0));
        fl_font(FL_HELVETICA_BOLD, 13);
        fl_draw("Gantt Chart", x() + 15, y() + 20);

        if (gantt_data.empty()) {
            fl_color(fl_rgb_color(0x90, 0xA4, 0xAE));
            fl_font(FL_HELVETICA, 12);
            fl_draw("No scheduling data. Run the scheduler to see the chart.",
                    x() + 15, y() + h() / 2);
            return;
        }

        // Calculate total time
        int total_time = 0;
        for (auto &e : gantt_data) total_time += e.duration;
        if (total_time == 0) return;

        const int pad_l = 20, pad_r = 20, pad_t = 35, pad_b = 45;
        int draw_w = w() - pad_l - pad_r;
        int bar_h  = 36;
        int bar_y  = y() + pad_t;

        // Draw bars
        int cur_x = x() + pad_l;
        for (int i = 0; i < (int)gantt_data.size(); i++) {
            auto &e = gantt_data[i];
            int bw = (int)((float)e.duration / total_time * draw_w);
            if (bw < 2) bw = 2;

            // Bar fill
            fl_draw_box(FL_FLAT_BOX, cur_x, bar_y, bw, bar_h, e.color);

            // Process name inside bar
            fl_color(FL_WHITE);
            fl_font(FL_HELVETICA_BOLD, 10);
            if (bw > 20) fl_draw(e.name, cur_x + 3, bar_y + bar_h / 2 + 4, bw - 6, 0,
                                 FL_ALIGN_LEFT | FL_ALIGN_CLIP);

            // Start time label below bar
            char ts[16];
            sprintf(ts, "%d", e.start);
            fl_color(fl_rgb_color(0x90, 0xA4, 0xAE));
            fl_font(FL_HELVETICA, 9);
            fl_draw(ts, cur_x, bar_y + bar_h + 14);

            cur_x += bw;
        }

        // End time label
        char ts_end[16];
        sprintf(ts_end, "%d ms", total_time);
        fl_color(fl_rgb_color(0x90, 0xA4, 0xAE));
        fl_font(FL_HELVETICA, 9);
        fl_draw(ts_end, x() + pad_l + draw_w - 30, bar_y + bar_h + 14);

        // Time-axis line
        fl_color(fl_rgb_color(0x37, 0x47, 0x51));
        fl_line(x() + pad_l, bar_y + bar_h + 2, x() + pad_l + draw_w, bar_y + bar_h + 2);

        // --- Per-process scheduling table ---
        int table_y = bar_y + bar_h + 28;
        if (!gantt_table.empty()) {
            // Header
            fl_font(FL_HELVETICA_BOLD, 10);
            fl_color(TEXT_PRIMARY);
            int cols[5] = {0, 130, 225, 320, 415};
            fl_draw("Name",       x() + pad_l + cols[0], table_y);
            fl_draw("Arrival",    x() + pad_l + cols[1], table_y);
            fl_draw("Burst",      x() + pad_l + cols[2], table_y);
            fl_draw("Waiting",    x() + pad_l + cols[3], table_y);
            fl_draw("Turnaround", x() + pad_l + cols[4], table_y);

            // Separator
            fl_color(fl_rgb_color(0x37, 0x47, 0x51));
            fl_line(x() + pad_l, table_y + 4, x() + pad_l + draw_w, table_y + 4);

            // Rows
            fl_font(FL_COURIER, 10);
            int row_y = table_y + 18;
            for (auto &r : gantt_table) {
                char a[12], b[12], w[12], t[12];
                sprintf(a, "%d", r.arrival);
                sprintf(b, "%d ms", r.burst);
                sprintf(w, "%d ms", r.waiting);
                sprintf(t, "%d ms", r.turnaround);
                fl_color(TEXT_SECONDARY);
                fl_draw(r.name, x() + pad_l + cols[0], row_y);
                fl_draw(a,      x() + pad_l + cols[1], row_y);
                fl_draw(b,      x() + pad_l + cols[2], row_y);
                fl_draw(w,      x() + pad_l + cols[3], row_y);
                fl_draw(t,      x() + pad_l + cols[4], row_y);
                row_y += 15;
            }
        }

        // --- Metrics section below the table ---
        if (gantt_metrics.valid) {
            int row_count = (int)gantt_table.size();
            int my = bar_y + bar_h + 62 + row_count * 15;
            char m1[64], m2[64], m3[64];
            sprintf(m1, "Avg Wait: %.2f ms", gantt_metrics.avg_wait);
            sprintf(m2, "Avg Turnaround: %.2f ms", gantt_metrics.avg_turnaround);
            sprintf(m3, "CPU Util: %.2f%%", gantt_metrics.cpu_util);
            fl_font(FL_COURIER_BOLD, 11);
            fl_color(ACCENT_BLUE);
            fl_draw(m1, x() + pad_l,       my);
            fl_draw(m2, x() + pad_l + 170, my);
            fl_draw(m3, x() + pad_l + 370, my);
        }
    }  // end draw()
};

struct SchedDialogData {
    Fl_Window *win;
    Fl_Choice *alg_choice;
};

class MiniOSDashboard : public Fl_Window {
    ProcessBrowser *proc_table;
    Fl_Browser *event_stream;
    std::vector<Fl_Box*> memory_blocks;
    Fl_Box *res_labels[3];
    Fl_Box *system_state_label;
    GanttWidget *gantt_widget;
    std::streampos last_log_pos = 0;

    void update_gui() {
        // Update Processes
        proc_table->clear();
        proc_table->add("@bPID\t@bTask Name\t@bState\t@bPriority\t@bBurst Time\t@bMemory (KB)");
        for (int i = 0; i < process_count; i++) {
            char buf[256];
            sprintf(buf, "%d\t%s\t%s\t%d\t%d\t%d", 
                    process_table[i].pid, 
                    process_table[i].name, 
                    state_to_string(process_table[i].state),
                    process_table[i].priority,
                    process_table[i].burst_time,
                    process_table[i].memory_required);
            proc_table->add(buf);
        }

        // Update Resources
        char res_buf[64];
        sprintf(res_buf, "Vehicles: %d", available[0]);
        res_labels[0]->copy_label(res_buf);
        sprintf(res_buf, "Radios: %d", available[1]);
        res_labels[1]->copy_label(res_buf);
        sprintf(res_buf, "Medical Kits: %d", available[2]);
        res_labels[2]->copy_label(res_buf);
        
        if (is_safe_state()) {
            system_state_label->copy_label("System State: SAFE");
            system_state_label->labelcolor(ACCENT_GREEN);
        } else {
            system_state_label->copy_label("System State: UNSAFE");
            system_state_label->labelcolor(ACCENT_RED);
        }

        // Update Memory
        MemoryBlock *curr = memory_list;
        int idx = 0;
        while (curr && idx < memory_blocks.size()) {
            memory_blocks[idx]->color(curr->is_free ? ACCENT_GREEN : ACCENT_RED);
            curr = curr->next;
            idx++;
        }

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
                    }
                }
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

    static void exit_cb(Fl_Widget*, void* v) {
        ((Fl_Window*)v)->hide();
    }

    static void submit_process_cb(Fl_Widget*, void* v) {
        CreateProcessDialogData *data = (CreateProcessDialogData*)v;
        
        const char* name = data->name_choice->text();
        int prio = atoi(data->prio_input->value());
        int burst = atoi(data->burst_input->value());
        int mem = atoi(data->mem_input->value());
        
        if (prio <= 0) prio = 1;
        if (burst <= 0) burst = 1000;
        if (mem <= 0) mem = 256;
        
        create_process(name, prio, burst, mem);
        
        data->win->hide();
        delete data;
    }

    static void create_process_cb(Fl_Widget*, void*) {
        Fl_Window *popup = new Fl_Window(320, 250, "Create New Process");
        
        Fl_Choice *name_ch = new Fl_Choice(140, 20, 150, 30, "Task Name:");
        name_ch->add("AMBULANCE");
        name_ch->add("POLICE UNIT");
        name_ch->add("FIRE BRIGED");
        name_ch->value(0);
        
        Fl_Int_Input *prio_in = new Fl_Int_Input(140, 60, 150, 30, "Priority (1-3):");
        prio_in->value("1");
        
        Fl_Int_Input *burst_in = new Fl_Int_Input(140, 100, 150, 30, "Burst Time (ms):");
        burst_in->value("1000");
        
        Fl_Int_Input *mem_in = new Fl_Int_Input(140, 140, 150, 30, "Memory (KB):");
        mem_in->value("256");
        
        Fl_Button *submit = new Fl_Button(110, 190, 100, 30, "Submit");
        submit->box(FL_RFLAT_BOX);
        submit->color(ACCENT_BLUE);
        submit->labelcolor(FL_WHITE);
        
        CreateProcessDialogData *data = new CreateProcessDialogData;
        data->win = popup;
        data->name_choice = name_ch;
        data->prio_input = prio_in;
        data->burst_input = burst_in;
        data->mem_input = mem_in;
        
        submit->callback(submit_process_cb, data);
        
        popup->end();
        popup->set_modal();
        popup->show();
    }

    static void submit_alloc_cb(Fl_Widget*, void* v) {
        AllocDialogData *data = (AllocDialogData*)v;
        int pid = atoi(data->pid_input->value());
        int strat = data->strat_choice->value(); // 0 = First Fit, 1 = Best Fit
        
        int proc_idx = -1;
        for(int i = 0; i < process_count; i++){
            if(process_table[i].pid == pid){
                proc_idx = i;
                break;
            }
        }
        
        if (proc_idx != -1 && process_table[proc_idx].state == NEW) {
            set_algorithm((allocStrategies)strat);
            if(alloc_memory(pid, process_table[proc_idx].memory_required) != -1){
                init_page_table(pid);
                process_table[proc_idx].state = READY;
            }
        }
        
        data->win->hide();
        delete data;
    }

    static void alloc_memory_cb(Fl_Widget*, void*) {
        Fl_Window *popup = new Fl_Window(300, 150, "Allocate Memory");
        
        Fl_Int_Input *pid_in = new Fl_Int_Input(120, 20, 150, 30, "Process ID:");
        
        Fl_Choice *strat_ch = new Fl_Choice(120, 60, 150, 30, "Strategy:");
        strat_ch->add("First Fit");
        strat_ch->add("Best Fit");
        strat_ch->value(0);
        
        Fl_Button *submit = new Fl_Button(100, 100, 100, 30, "Allocate");
        submit->box(FL_RFLAT_BOX);
        submit->color(ACCENT_BLUE);
        submit->labelcolor(FL_WHITE);
        
        AllocDialogData *data = new AllocDialogData;
        data->win = popup;
        data->pid_input = pid_in;
        data->strat_choice = strat_ch;
        
        submit->callback(submit_alloc_cb, data);
        
        popup->end();
        popup->set_modal();
        popup->show();
    }

    static void submit_dealloc_cb(Fl_Widget*, void* v) {
        AllocDialogData *data = (AllocDialogData*)v;
        int pid = atoi(data->pid_input->value());
        
        free_memory(pid);
        
        for(int i = 0; i < process_count; i++){
            if(process_table[i].pid == pid){
                process_table[i].state = NEW;
                break;
            }
        }
        
        data->win->hide();
        delete data;
    }

    static void dealloc_memory_cb(Fl_Widget*, void*) {
        Fl_Window *popup = new Fl_Window(300, 110, "Deallocate Memory");
        
        Fl_Int_Input *pid_in = new Fl_Int_Input(120, 20, 150, 30, "Process ID:");
        
        Fl_Button *submit = new Fl_Button(100, 65, 100, 30, "Deallocate");
        submit->box(FL_RFLAT_BOX);
        submit->color(ACCENT_RED);
        submit->labelcolor(FL_WHITE);
        
        AllocDialogData *data = new AllocDialogData;
        data->win = popup;
        data->pid_input = pid_in;
        data->strat_choice = nullptr;
        
        submit->callback(submit_dealloc_cb, data);
        
        popup->end();
        popup->set_modal();
        popup->show();
    }

    static void stats_btn_cb(Fl_Widget*, void*) {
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
        
        char buf[512];
        sprintf(buf, "--- Memory Usage Statistics ---\n\n"
                     "Actual Used:        %.2f MB\n"
                     "Wasted (Frag):      %.2f MB\n"
                     "Free Space:         %.2f MB\n"
                     "Active Processes:   %d\n"
                     "Fragmentation Rate: %.2f%%", 
                     (float)total_actual_used/1024,
                     (float)internal_frag/1024,
                     (float)total_free/1024,
                     num_processes,
                     frag_percent);
                     
        Fl_Window *popup = new Fl_Window(380, 200, "Memory Statistics");
        Fl_Box *text = new Fl_Box(20, 20, 340, 160);
        text->copy_label(buf);
        text->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);
        text->labelfont(FL_COURIER);
        text->labelsize(14);
        popup->end();
        popup->set_modal();
        popup->show();
    }

    static void submit_sched_cb(Fl_Widget*, void* v) {
        SchedDialogData *data = (SchedDialogData*)v;
        int alg = data->alg_choice->value();

        // Capture READY processes before running
        PCB snapshot[MAX_PROCESSES];
        int n = 0;
        for (int i = 0; i < process_count; i++)
            if (process_table[i].state == READY)
                snapshot[n++] = process_table[i];

        // Sort by arrival time for chart order
        for (int i = 0; i < n-1; i++)
            for (int j = 0; j < n-i-1; j++)
                if ((alg == 0 && snapshot[j].arrival_time > snapshot[j+1].arrival_time) ||
                    (alg == 1 && snapshot[j].priority    > snapshot[j+1].priority))
                { PCB t = snapshot[j]; snapshot[j] = snapshot[j+1]; snapshot[j+1] = t; }

        // Run the actual scheduler
        if (alg == 0) run_fcfs();
        else          run_priority();

        // Build Gantt data from snapshot
        gantt_data.clear();
        gantt_table.clear();
        int cur_time = 0;
        // Compute metrics (same formula as display_metrics() in scheduler.c)
        float total_wait = 0, total_ta = 0;
        int total_burst = 0;
        int start_time = (n > 0) ? snapshot[0].arrival_time : 0;
        int last_finish = start_time;

        for (int i = 0; i < n; i++) {
            GanttEntry e;
            strncpy(e.name, snapshot[i].name, 29);
            e.name[29] = '\0';
            e.start    = cur_time;
            e.duration = snapshot[i].burst_time;
            e.color    = GANTT_COLORS[i % 8];
            gantt_data.push_back(e);

            // Accumulate metrics
            int wt = cur_time - snapshot[i].arrival_time;
            if (wt < 0) wt = 0;
            int tat = wt + snapshot[i].burst_time;
            total_wait  += wt;
            total_ta    += tat;
            total_burst += snapshot[i].burst_time;
            last_finish += snapshot[i].burst_time;
            cur_time    += snapshot[i].burst_time;

            // Table row
            GanttTableRow row;
            strncpy(row.name, snapshot[i].name, 29); row.name[29] = '\0';
            row.arrival    = snapshot[i].arrival_time;
            row.burst      = snapshot[i].burst_time;
            row.waiting    = wt;
            row.turnaround = tat;
            gantt_table.push_back(row);
        }

        if (n > 0) {
            gantt_metrics.avg_wait      = total_wait / n;
            gantt_metrics.avg_turnaround = total_ta   / n;
            float span = (float)(last_finish - start_time);
            gantt_metrics.cpu_util      = (span > 0) ? (total_burst / span) * 100.0f : 0.0f;
            gantt_metrics.valid         = true;
        }

        Fl::redraw();
        data->win->hide();
        delete data;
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
        else if (d->action == 1) resume_process(pid);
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

    static void view_table_cb(Fl_Widget*, void*) {
        Fl_Window *popup = new Fl_Window(640, 300, "Process Table");
        Fl_Browser *br = new Fl_Browser(10, 10, 620, 240);
        static int widths[] = {60, 120, 90, 70, 80, 90, 0};
        br->column_widths(widths);
        br->column_char('\t');
        br->textfont(FL_COURIER);
        br->textsize(12);
        br->add("@bPID\t@bName\t@bState\t@bPriority\t@bBurst\t@bMemory");
        for (int i = 0; i < process_count; i++) {
            char row[256];
            sprintf(row, "%d\t%s\t%s\t%d\t%d ms\t%d KB",
                process_table[i].pid,
                process_table[i].name,
                state_to_string(process_table[i].state),
                process_table[i].priority,
                process_table[i].burst_time,
                process_table[i].memory_required);
            br->add(row);
        }
        if (process_count == 0)
            br->add("No processes in table.");
        Fl_Button *close = new Fl_Button(270, 260, 100, 30, "Close");
        close->box(FL_RFLAT_BOX);
        close->callback(exit_cb, popup);
        popup->end();
        popup->set_modal();
        popup->show();
    }

public:
    MiniOSDashboard(int W, int H) : Fl_Window(W, H, "miniOS Industrial Dashboard") {
        color(BG_COLOR);

        // Header
        Fl_Box *header = new Fl_Box(20, 10, 500, 50, "EMERGENCY RESPONSE CENTRE");
        header->labelcolor(TEXT_PRIMARY);
        header->labelsize(28);
        header->labelfont(FL_HELVETICA_BOLD);
        header->align(FL_ALIGN_LEFT | FL_ALIGN_INSIDE);

        // Off Button
        Fl_Button *off_btn = new Fl_Button(1120, 20, 60, 30, "Exit");
        off_btn->box(FL_RFLAT_BOX);
        off_btn->color(ACCENT_RED);
        off_btn->labelcolor(FL_WHITE);
        off_btn->callback(exit_cb, this);

        Fl_Button *run_sched_btn = new Fl_Button(970, 20, 130, 30, "Run Scheduler");
        run_sched_btn->box(FL_RFLAT_BOX);
        run_sched_btn->color(ACCENT_BLUE);
        run_sched_btn->labelcolor(FL_WHITE);
        run_sched_btn->callback(run_sched_cb);

        // --- TOP ROW ---
        // Live Gantt Chart Widget
        gantt_widget = new GanttWidget(20, 70, 700, 225);
        
        // Memory Widget
        StyledBox *mem_box = new StyledBox(740, 70, 440, 175, "Memory Widget");
        Fl_Scroll *mem_scroll = new Fl_Scroll(745, 105, 430, 135);
        mem_scroll->box(FL_FLAT_BOX);
        mem_scroll->color(SURFACE_COLOR);
        mem_scroll->type(Fl_Scroll::VERTICAL_ALWAYS);
        
        MemoryBlock *curr_mem = memory_list;
        for (int i = 0; i < 20 && curr_mem != nullptr; i++) {
            int r = i / 5;
            int c = i % 5;
            char buf[32];
            sprintf(buf, "%d KB", curr_mem->size);
            Fl_Box *b = new Fl_Box(mem_scroll->x() + 5 + c*80, mem_scroll->y() + 5 + r*50, 75, 40, strdup(buf));
            b->box(FL_RFLAT_BOX);
            b->color(ACCENT_GREEN);
            b->labelcolor(FL_WHITE);
            b->labelsize(10);
            b->labelfont(FL_HELVETICA_BOLD);
            memory_blocks.push_back(b);
            curr_mem = curr_mem->next;
        }
        mem_scroll->end();

        // --- BOTTOM ROW ---
        // Process Widget
        StyledBox *proc_box = new StyledBox(20, 315, 700, 245, "Process Widget");
        proc_table = new ProcessBrowser(35, 355, 670, 185);
        
        // Resource Widget
        StyledBox *res_box = new StyledBox(740, 265, 210, 160, "Resources");
        res_labels[0] = new Fl_Box(755, 300, 180, 20, "Vehicles: -"); res_labels[0]->labelcolor(TEXT_SECONDARY); res_labels[0]->align(FL_ALIGN_LEFT|FL_ALIGN_INSIDE);
        res_labels[1] = new Fl_Box(755, 325, 180, 20, "Radios: -"); res_labels[1]->labelcolor(TEXT_SECONDARY); res_labels[1]->align(FL_ALIGN_LEFT|FL_ALIGN_INSIDE);
        res_labels[2] = new Fl_Box(755, 350, 180, 20, "Medical Kits: -"); res_labels[2]->labelcolor(TEXT_SECONDARY); res_labels[2]->align(FL_ALIGN_LEFT|FL_ALIGN_INSIDE);
        
        system_state_label = new Fl_Box(755, 385, 180, 25, "System State: SAFE");
        system_state_label->labelfont(FL_HELVETICA_BOLD);
        system_state_label->labelcolor(ACCENT_GREEN);
        system_state_label->align(FL_ALIGN_LEFT|FL_ALIGN_INSIDE);

        // Queue Widgets
        StyledBox *new_q = new StyledBox(960, 265, 220, 145, "Memory Management");
        StyledBox *ready_q = new StyledBox(960, 420, 220, 145, "Process Management");

        Fl_Button *suspend_btn = new Fl_Button(975, 460, 185, 28, "Suspend Process");
        suspend_btn->box(FL_RFLAT_BOX);
        suspend_btn->color(ACCENT_ORANGE);
        suspend_btn->labelcolor(FL_WHITE);
        suspend_btn->callback(suspend_cb);

        Fl_Button *resume_btn = new Fl_Button(975, 495, 185, 28, "Resume Process");
        resume_btn->box(FL_RFLAT_BOX);
        resume_btn->color(ACCENT_GREEN);
        resume_btn->labelcolor(FL_WHITE);
        resume_btn->callback(resume_cb);

        Fl_Button *terminate_btn = new Fl_Button(975, 530, 185, 28, "Terminate Process");
        terminate_btn->box(FL_RFLAT_BOX);
        terminate_btn->color(ACCENT_RED);
        terminate_btn->labelcolor(FL_WHITE);
        terminate_btn->callback(terminate_cb);

        Fl_Button *view_table_btn = new Fl_Button(975, 570, 185, 25, "View Process Table");
        view_table_btn->box(FL_RFLAT_BOX);
        view_table_btn->color(SURFACE_COLOR);
        view_table_btn->labelcolor(TEXT_SECONDARY);
        view_table_btn->callback(view_table_cb);

        // Event Stream
        StyledBox *log_box = new StyledBox(20, 660, 1160, 145, "Persistent Event Stream");
        event_stream = new Fl_Browser(35, 695, 1130, 100);
        event_stream->box(FL_NO_BOX);
        event_stream->color(fl_rgb_color(0x0D, 0x11, 0x17));
        event_stream->textcolor(TEXT_SECONDARY);
        event_stream->textfont(FL_COURIER);
        event_stream->add("System boot sequence completed...");

        // Buttons
        Fl_Button *create_btn = new Fl_Button(580, 320, 130, 30, "+ Create Process");
        create_btn->box(FL_RFLAT_BOX);
        create_btn->color(ACCENT_BLUE);
        create_btn->labelcolor(FL_WHITE);
        create_btn->callback(create_process_cb);

        Fl_Button *assign_btn = new Fl_Button(1005, 295, 130, 30, "Allocate Memory");
        assign_btn->box(FL_RFLAT_BOX);
        assign_btn->color(ACCENT_BLUE);
        assign_btn->labelcolor(FL_WHITE);
        assign_btn->callback(alloc_memory_cb);

        Fl_Button *dealloc_btn = new Fl_Button(1005, 330, 130, 30, "Deallocate");
        dealloc_btn->box(FL_RFLAT_BOX);
        dealloc_btn->color(ACCENT_RED);
        dealloc_btn->labelcolor(FL_WHITE);
        dealloc_btn->callback(dealloc_memory_cb);

        Fl_Button *stats_btn = new Fl_Button(1005, 365, 130, 30, "View Stats");
        stats_btn->box(FL_RFLAT_BOX);
        stats_btn->color(ACCENT_BLUE);
        stats_btn->labelcolor(FL_WHITE);
        stats_btn->callback(stats_btn_cb);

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