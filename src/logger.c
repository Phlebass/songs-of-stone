#include "logger.h"
#include <string.h>

void new_message(struct log_handler *lh, const char *mes)
{
    lh->latest++;
    if (lh->latest >= LOG_MAX_MESSAGES)
        lh->latest = 0;
    strncpy(lh->messages[lh->latest], mes, LOG_MAX_CHARS);
    lh->messages[lh->latest][LOG_MAX_CHARS - 1] = '\0';
}

void get_last_message(char *s, struct log_handler lh)
{
    strncpy(s, lh.messages[lh.latest], LOG_MAX_CHARS);
}

void get_messages(char *s, struct log_handler lh)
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