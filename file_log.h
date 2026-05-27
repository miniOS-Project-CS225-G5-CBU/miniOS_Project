#define RED "\x1b[31m"
#define RST "\x1b[0m"
#define GRN "\x1b[32m"
#define C "\033[1;36m"
#define Y "\033[1;33m"

#ifndef FILE_LOG_H
#define FILE_LOG_H

#include <stdarg.h>

#define LOG_FILE "emergency.log"

typedef void (*error_handler_fn)(const char* msg);

void set_error_handler(error_handler_fn handler);
void error_output(const char* format, ...);
void init_logger();
void log_event(const char* message);
void view_log();
void clear_log();
void dbzSpinnerLoading();

#endif