#define _GNU_SOURCE
#include <fcntl.h>
#include <stdarg.h>
#include <stdio.h>
#include <time.h>
#include <unistd.h>

#include "audit.h"

#define MSG_CAP 512
#define ESC_CAP 1024
#define EVENT_CAP 64
#define LINE_CAP 1280

static int audit_fd = -1;

static void json_escape(char *dst, size_t cap, const char *src)
{
    size_t n = 0;

    for (; *src != '\0' && n + 7 < cap; src++) {
        unsigned char c = (unsigned char)*src;

        switch (c) {
        case '"':
            dst[n++] = '\\';
            dst[n++] = '"';
            break;
        case '\\':
            dst[n++] = '\\';
            dst[n++] = '\\';
            break;
        case '\n':
            dst[n++] = '\\';
            dst[n++] = 'n';
            break;
        case '\t':
            dst[n++] = '\\';
            dst[n++] = 't';
            break;
        default:
            if (c < 0x20)
                n += (size_t)snprintf(dst + n, cap - n, "\\u%04x", c);
            else
                dst[n++] = (char)c;
        }
    }
    dst[n] = '\0';
}

int audit_open(const char *path)
{
    audit_fd = open(path, O_WRONLY | O_CREAT | O_APPEND | O_CLOEXEC, 0644);
    return audit_fd < 0 ? -1 : 0;
}

void audit_event(const char *event, const char *fmt, ...)
{
    char msg[MSG_CAP];
    char esc_msg[ESC_CAP];
    char esc_event[EVENT_CAP];
    char ts[32];
    char line[LINE_CAP];
    struct timespec now;
    struct tm tm;
    va_list ap;
    int len;
    ssize_t w;

    if (audit_fd < 0)
        return;

    va_start(ap, fmt);
    vsnprintf(msg, sizeof msg, fmt, ap);
    va_end(ap);

    clock_gettime(CLOCK_REALTIME, &now);
    gmtime_r(&now.tv_sec, &tm);
    strftime(ts, sizeof ts, "%Y-%m-%dT%H:%M:%S", &tm);

    json_escape(esc_event, sizeof esc_event, event);
    json_escape(esc_msg, sizeof esc_msg, msg);

    len = snprintf(line, sizeof line,
                   "{\"ts\":\"%s.%03ldZ\",\"event\":\"%s\",\"detail\":\"%s\"}\n",
                   ts, now.tv_nsec / 1000000, esc_event, esc_msg);
    if (len <= 0)
        return;

    w = write(audit_fd, line, (size_t)len);
    (void)w;
}

void audit_close(void)
{
    if (audit_fd >= 0) {
        close(audit_fd);
        audit_fd = -1;
    }
}