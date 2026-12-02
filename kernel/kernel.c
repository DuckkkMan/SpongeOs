#include <stddef.h>
#include <stdint.h>
#include "include/terminal.h"
#define VGA_WIDTH 80
#define VGA_HEIGHT 25
#define VGA_MEMORY ((volatile uint16_t *)0xB8000)
static size_t row, column;
static uint8_t color;
static uint8_t make_color(uint8_t fg, uint8_t bg) { return (uint8_t)(fg | (bg << 4)); }
static uint16_t entry(char c, uint8_t attr) { return (uint16_t)c | ((uint16_t)attr << 8); }
void terminal_set_color(uint8_t fg, uint8_t bg) { color = make_color(fg, bg); }
void terminal_clear(void) {
    for (size_t y = 0; y < VGA_HEIGHT; y++) for (size_t x = 0; x < VGA_WIDTH; x++) VGA_MEMORY[y * VGA_WIDTH + x] = entry(' ', color);
    row = 0; column = 0;
}
void terminal_initialize(void) { terminal_set_color(15, 1); terminal_clear(); }
static void put_char(char c) {
    if (c == '\n') { column = 0; row++; }
    else if (c == '\r') { column = 0; }
    else { VGA_MEMORY[row * VGA_WIDTH + column] = entry(c, color); if (++column >= VGA_WIDTH) { column = 0; row++; } }
    if (row >= VGA_HEIGHT) terminal_clear();
}
void terminal_write(const char *s) { if (!s) return; for (size_t i = 0; s[i]; i++) put_char(s[i]); }
void terminal_write_line(const char *s) { terminal_write(s); put_char('\n'); }
void kernel_main(void) {
    terminal_initialize();
    terminal_set_color(14, 1);
    terminal_write_line("  ____                         ____  _____");
    terminal_write_line(" / ___| _ __   ___  _ __   __ _/ ___|| ____|");
    terminal_write_line(" \\___ \\| '_ \\ / _ \\| '_ \\ / _` \\___ \\|  _|");
    terminal_write_line("  ___) | |_) | (_) | | | | (_| |___) | |___");
    terminal_write_line(" |____/| .__/ \\___/|_| |_|\\__,_|____/|_____| ");
    terminal_write_line("       |_|");
    terminal_write_line("");
    terminal_set_color(15, 1);
    terminal_write_line("SpongeOS - experimental operating system");
    terminal_write_line("Boot successful. Welcome!");
    terminal_write_line("");
    terminal_set_color(10, 1);
    terminal_write_line("[ OK ] Kernel entry point reached");
    terminal_write_line("[ .. ] Graphics, keyboard and desktop are next milestones");
    terminal_write_line("");
    terminal_set_color(7, 1);
    terminal_write_line("This is an early development build.");
    terminal_write_line("You can safely power off this virtual machine.");
    for (;;) __asm__ volatile ("hlt");
}
