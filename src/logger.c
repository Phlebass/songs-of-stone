#include "logger.h"
#include <string.h>

static struct log_handler lh = {0, {{0}}};
#define SHOW_LOG_RESET 6
static int show_log_counter = SHOW_LOG_RESET;

void reset_logger()
{
    lh.latest = 0;
    for (int i = 0; i < LOG_MAX_MESSAGES; i++) {
        strcpy(lh.messages[i], "");
    }
}

void new_message(const char *mes)
{
    show_log_counter = SHOW_LOG_RESET;
    lh.latest++;
    if (lh.latest >= LOG_MAX_MESSAGES)
        lh.latest = 0;
    strncpy(lh.messages[lh.latest], mes, LOG_MAX_CHARS);
    lh.messages[lh.latest][LOG_MAX_CHARS - 1] = '\0';
}

void get_last_message(char *s)
{
    strncpy(s, lh.messages[lh.latest], LOG_MAX_CHARS);
}

int get_show_log_counter() { return show_log_counter; }
void decrement_show_log_counter()
{
    if (show_log_counter > 0)
        show_log_counter--;
}

void get_messages(char *s)
{
    char buffer[LOG_MAX_CHARS * LOG_MAX_MESSAGES] = {};
    for (int i = lh.latest; i >= 0; i--) {
        if (lh.messages[i][0] == '\0')
            continue;
        strncat(buffer, lh.messages[i], LOG_MAX_CHARS);
        strncat(buffer, "\n", 2);
    }
    for (int i = LOG_MAX_MESSAGES - 1; i > lh.latest; i--) {
        if (lh.messages[i][0] == '\0')
            continue;
        strncat(buffer, lh.messages[i], LOG_MAX_CHARS);
        strncat(buffer, "\n", 2);
    }
    strncpy(s, buffer, LOG_MAX_CHARS * LOG_MAX_MESSAGES);
}