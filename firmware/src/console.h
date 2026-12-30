#pragma once
void console_init(void);
void console_task(void);     // core 0, call often, never waits
void console_printf(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
