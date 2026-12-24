/* audit.h */
#ifndef AUDIT_H
#define AUDIT_H

int audit_open(const char *path);
void audit_event(const char *event, const char *fmt, ...);
void audit_close(void);

#endif