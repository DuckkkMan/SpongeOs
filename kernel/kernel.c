#include <stddef.h>
#include <stdint.h>
#include "include/terminal.h"

#define VGA_WIDTH 80u
#define VGA_HEIGHT 25u
#define VGA_MEMORY ((volatile uint16_t *)0xB8000)
#define MULTIBOOT_BOOTLOADER_MAGIC 0x2BADB002u
#define MULTIBOOT_INFO_MEMORY (1u << 0)

struct multiboot_info {
    uint32_t flags;
    uint32_t mem_lower;
    uint32_t mem_upper;
};

static size_t row;
static size_t column;
static uint8_t color;

static inline void outb(uint16_t port, uint8_t value)
{
    __asm__ volatile ("outb %0, %1" : : "a"(value), "Nd"(port));
}

static inline uint8_t inb(uint16_t port)
{
    uint8_t value;
    __asm__ volatile ("inb %1, %0" : "=a"(value) : "Nd"(port));
    return value;
}

static void serial_initialize(void)
{
    outb(0x3F9, 0x00);
    outb(0x3FB, 0x80);
    outb(0x3F8, 0x03);
    outb(0x3F9, 0x00);
    outb(0x3FB, 0x03);
    outb(0x3FA, 0xC7);
    outb(0x3FC, 0x0B);
}

static void serial_put_char(char c)
{
    for (uint32_t timeout = 0; timeout < 100000u; timeout++) {
        if ((inb(0x3FD) & 0x20u) != 0u) {
            outb(0x3F8, (uint8_t)c);
            return;
        }
    }
}

static uint8_t make_color(uint8_t foreground, uint8_t background)
{
    return (uint8_t)(foreground | (background << 4));
}

static uint16_t make_entry(char character, uint8_t attribute)
{
    return (uint16_t)character | ((uint16_t)attribute << 8);
}

void terminal_set_color(uint8_t foreground, uint8_t background)
{
    color = make_color(foreground, background);
}

static void update_cursor(void)
{
    uint16_t position = (uint16_t)(row * VGA_WIDTH + column);
    outb(0x3D4, 0x0F);
    outb(0x3D5, (uint8_t)(position & 0xFF));
    outb(0x3D4, 0x0E);
    outb(0x3D5, (uint8_t)(position >> 8));
}

void terminal_clear(void)
{
    for (size_t i = 0; i < VGA_WIDTH * VGA_HEIGHT; i++) {
        VGA_MEMORY[i] = make_entry(' ', color);
    }
    row = 0;
    column = 0;
    update_cursor();
}

void terminal_initialize(void)
{
    serial_initialize();
    terminal_set_color(15, 1);
    terminal_clear();
}

static void scroll_if_needed(void)
{
    if (row < VGA_HEIGHT) return;
    for (size_t y = 1; y < VGA_HEIGHT; y++) {
        for (size_t x = 0; x < VGA_WIDTH; x++) {
            VGA_MEMORY[(y - 1) * VGA_WIDTH + x] = VGA_MEMORY[y * VGA_WIDTH + x];
        }
    }
    for (size_t x = 0; x < VGA_WIDTH; x++) {
        VGA_MEMORY[(VGA_HEIGHT - 1) * VGA_WIDTH + x] = make_entry(' ', color);
    }
    row = VGA_HEIGHT - 1;
}

static void terminal_put_char(char character)
{
    serial_put_char(character);
    if (character == '\n') {
        column = 0;
        row++;
    } else if (character == '\r') {
        column = 0;
    } else if (character == '\b') {
        if (column > 0) column--;
        VGA_MEMORY[row * VGA_WIDTH + column] = make_entry(' ', color);
    } else {
        VGA_MEMORY[row * VGA_WIDTH + column] = make_entry(character, color);
        column++;
        if (column >= VGA_WIDTH) {
            column = 0;
            row++;
        }
    }
    scroll_if_needed();
    update_cursor();
}

void terminal_write(const char *text)
{
    if (text == NULL) return;
    for (size_t i = 0; text[i] != '\0'; i++) terminal_put_char(text[i]);
}

void terminal_write_line(const char *text)
{
    terminal_write(text);
    terminal_put_char('\n');
}

static void print_memory(uint32_t magic, uint32_t info_address)
{
    if (magic != MULTIBOOT_BOOTLOADER_MAGIC || info_address == 0u) {
        terminal_write_line("Boot information unavailable.");
        return;
    }
    const struct multiboot_info *info = (const struct multiboot_info *)info_address;
    if ((info->flags & MULTIBOOT_INFO_MEMORY) == 0u) {
        terminal_write_line("Memory map summary unavailable.");
        return;
    }
    terminal_write("Conventional memory: ");
    /* Keep early boot output simple; report the Multiboot value in KiB. */
    uint32_t lower = info->mem_lower;
    char digits[11];
    size_t count = 0;
    do { digits[count++] = (char)('0' + (lower % 10u)); lower /= 10u; } while (lower != 0u && count < sizeof(digits));
    while (count > 0u) terminal_put_char(digits[--count]);
    terminal_write_line(" KiB");
    terminal_write("Extended memory: ");
    uint32_t upper = info->mem_upper;
    count = 0;
    do { digits[count++] = (char)('0' + (upper % 10u)); upper /= 10u; } while (upper != 0u && count < sizeof(digits));
    while (count > 0u) terminal_put_char(digits[--count]);
    terminal_write_line(" KiB");
}

void kernel_main(uint32_t magic, uint32_t info_address)
{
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
    terminal_write_line("Kernel: 32-bit x86 / Multiboot");
    terminal_write_line("");
    terminal_set_color(10, 1);
    terminal_write_line("[ OK ] Kernel entry point reached");
    terminal_write_line("[ OK ] VGA text terminal initialized");
    terminal_write_line("[ OK ] Serial debug output initialized");
    terminal_write_line("");
    terminal_set_color(7, 1);
    print_memory(magic, info_address);
    terminal_write_line("");
    terminal_write_line("This is an early development build.");
    terminal_write_line("Graphics, keyboard and desktop are future milestones.");
    terminal_write_line("You can safely power off this virtual machine.");
    for (;;) __asm__ volatile ("hlt");
}
