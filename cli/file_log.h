#ifndef FILE_LOG_H
#define FILE_LOG_H

/* ============================================================
 * TERMINAL COLOR CODES (for console output)
 * ============================================================ */

#define RED "\x1b[31m"      /* Red text */
#define RST "\x1b[0m"       /* Reset to default color */
#define GRN "\x1b[32m"      /* Green text */
#define C "\033[1;36m"      /* Cyan text (bold) */
#define Y "\033[1;33m"      /* Yellow text (bold) */

/* ============================================================
 * CONSTANTS
 * ============================================================ */

#define LOG_FILE "emergency.log"   /* Log file name */

/* ============================================================
 * FUNCTION DECLARATIONS
 * ============================================================ */

/* Initialize the logging system (creates/clears log file) */
void init_logger(void);

/* Write a timestamped message to the log file */
void log_event(char* message);

/* Display all log entries to the console */
void view_log(void);

/* Clear all log entries (re-initialize log file) */
void clear_log(void);

#endif