#ifndef LOGGER_H
#define LOGGER_H

#define LOG_MAX_MESSAGES 10
#define LOG_MAX_CHARS 70

struct log_handler {
    int latest;
    char messages[LOG_MAX_MESSAGES][LOG_MAX_CHARS];
};

void reset_logger();

// there is one global logger
void new_message(const char *mes);
void get_last_message(char *s);
// messages are copyed in the s string
void get_messages(char *s);
int get_show_log_counter();
void decrement_show_log_counter();

#endif