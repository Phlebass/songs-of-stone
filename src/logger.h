#ifndef LOGGER_H
#define LOGGER_H

#define LOG_MAX_MESSAGES 10
#define LOG_MAX_CHARS 50

struct log_handler {
    int latest;
    char messages[LOG_MAX_MESSAGES][LOG_MAX_CHARS];
};

struct log_handler *new_logger();
void new_message(struct log_handler *lh, const char *mes);
void get_last_message(char *s, struct log_handler);
void get_messages(char *s, struct log_handler);

#endif