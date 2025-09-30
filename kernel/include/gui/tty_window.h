#pragma once

struct window;
struct tty;

void tty_window_init(struct tty* tty);
struct window* tty_window_get(void);
