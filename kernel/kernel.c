#include <stddef.h>
#include <stdint.h>

#define MULTIBOOT_BOOTLOADER_MAGIC 0x2BADB002u
#define MULTIBOOT_INFO_MEMORY (1u << 0)
#define MULTIBOOT_INFO_FRAMEBUFFER (1u << 12)

struct multiboot_info {
    uint32_t flags;
    uint32_t mem_lower, mem_upper;
    uint32_t boot_device, cmdline;
    uint32_t mods_count, mods_addr;
    uint8_t syms[16];
    uint32_t mmap_length, mmap_addr;
    uint32_t drives_length, drives_addr;
    uint32_t config_table, boot_loader_name, apm_table;
    uint32_t vbe_control_info, vbe_mode_info;
    uint16_t vbe_mode, vbe_interface_seg, vbe_interface_off, vbe_interface_len;
    uint64_t framebuffer_addr;
    uint32_t framebuffer_pitch, framebuffer_width, framebuffer_height;
    uint8_t framebuffer_bpp, framebuffer_type;
    uint8_t color_info[6];
};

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
static void serial_init(void)
{
    outb(0x3F9, 0); outb(0x3FB, 0x80); outb(0x3F8, 3);
    outb(0x3F9, 0); outb(0x3FB, 3); outb(0x3FA, 0xC7); outb(0x3FC, 0x0B);
}
static void serial_write(const char *s)
{
    while (*s) {
        for (uint32_t t = 0; t < 100000u && !(inb(0x3FD) & 0x20u); ++t) {}
        if (inb(0x3FD) & 0x20u) outb(0x3F8, (uint8_t)*s);
        ++s;
    }
}

static volatile uint32_t *fb;
static uint32_t screen_w, screen_h, pitch_pixels;
static uint8_t red_pos, green_pos, blue_pos;

static uint32_t rgb(uint8_t r, uint8_t g, uint8_t b)
{
    return ((uint32_t)r << red_pos) | ((uint32_t)g << green_pos) | ((uint32_t)b << blue_pos);
}
static void pixel(int x, int y, uint32_t color)
{
    if (x < 0 || y < 0 || (uint32_t)x >= screen_w || (uint32_t)y >= screen_h) return;
    fb[(uint32_t)y * pitch_pixels + (uint32_t)x] = color;
}
static void fill_rect(int x, int y, int w, int h, uint32_t color)
{
    if (w <= 0 || h <= 0) return;
    for (int yy = y; yy < y + h; ++yy)
        for (int xx = x; xx < x + w; ++xx) pixel(xx, yy, color);
}
static void rounded_rect(int x, int y, int w, int h, int radius, uint32_t color)
{
    fill_rect(x + radius, y, w - radius * 2, h, color);
    fill_rect(x, y + radius, radius, h - radius * 2, color);
    fill_rect(x + w - radius, y + radius, radius, h - radius * 2, color);
    for (int yy = 0; yy < radius; ++yy) {
        for (int xx = 0; xx < radius; ++xx) {
            int dx = radius - xx, dy = radius - yy;
            if (dx * dx + dy * dy <= radius * radius) {
                pixel(x + xx, y + yy, color);
                pixel(x + w - 1 - xx, y + yy, color);
                pixel(x + xx, y + h - 1 - yy, color);
                pixel(x + w - 1 - xx, y + h - 1 - yy, color);
            }
        }
    }
}
static void circle(int cx, int cy, int radius, uint32_t color)
{
    for (int y = -radius; y <= radius; ++y)
        for (int x = -radius; x <= radius; ++x)
            if (x*x + y*y <= radius*radius) pixel(cx+x, cy+y, color);
}

/* Compact 5x7 bitmap font: A-Z, 0-9 and basic punctuation. */
static const uint8_t font[43][7] = {
 {14,17,17,31,17,17,17},{30,17,17,30,17,17,30},{14,17,16,16,16,17,14},
 {30,17,17,17,17,17,30},{31,16,16,30,16,16,31},{31,16,16,30,16,16,16},
 {14,17,16,23,17,17,15},{17,17,17,31,17,17,17},{14,4,4,4,4,4,14},
 {7,2,2,2,18,18,12},{17,18,20,24,20,18,17},{16,16,16,16,16,16,31},
 {17,27,21,21,17,17,17},{17,25,21,19,17,17,17},{14,17,17,17,17,17,14},
 {30,17,17,30,16,16,16},{14,17,17,17,21,18,13},{30,17,17,30,20,18,17},
 {15,16,16,14,1,1,30},{31,4,4,4,4,4,4},{17,17,17,17,17,17,14},
 {17,17,17,17,17,10,4},{17,17,17,21,21,21,10},{17,17,10,4,10,17,17},
 {17,17,10,4,4,4,4},{31,1,2,4,8,16,31},
 {14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{14,17,1,2,4,8,31},
 {30,1,1,14,1,1,30},{2,6,10,18,31,2,2},{31,16,16,30,1,1,30},
 {14,16,16,30,17,17,14},{31,1,2,4,8,8,8},{14,17,17,14,17,17,14},
 {14,17,17,15,1,1,14},
 {0,0,0,0,0,0,0},{4,4,4,4,4,0,4},{0,0,0,0,0,12,12},
 {0,0,0,31,0,0,0},{0,0,0,0,0,4,8},{0,0,14,1,6,0,4},
 {0,0,0,0,0,0,0}
};
static int glyph_index(char c)
{
    if (c >= 'a' && c <= 'z') c = (char)(c - 'a' + 'A');
    if (c >= 'A' && c <= 'Z') return c - 'A';
    if (c >= '0' && c <= '9') return 26 + c - '0';
    if (c == ' ') return 36;
    if (c == ':') return 37;
    if (c == '.') return 38;
    if (c == '-') return 39;
    if (c == '?') return 40;
    if (c == '/') return 41;
    return 42;
}
static void draw_char(int x, int y, char c, uint32_t color, int scale)
{
    const uint8_t *g = font[glyph_index(c)];
    for (int row = 0; row < 7; ++row)
        for (int col = 0; col < 5; ++col)
            if (g[row] & (1u << (4-col)))
                fill_rect(x + col*scale, y + row*scale, scale, scale, color);
}
static void draw_text(int x, int y, const char *s, uint32_t color, int scale)
{
    while (*s) { draw_char(x, y, *s++, color, scale); x += 6 * scale; }
}
static void draw_icon(int x, int y, int size, int kind, uint32_t base)
{
    rounded_rect(x, y, size, size, 10, base);
    uint32_t white = rgb(245,247,255);
    if (kind == 0) { /* Finder-like face */
        rounded_rect(x+9,y+8,size-18,size-16,7,white);
        fill_rect(x+size/2-1,y+13,2,size-26,base);
        circle(x+size/2-7,y+size/2-3,2,base);
        circle(x+size/2+7,y+size/2-3,2,base);
    } else if (kind == 1) { /* settings gear */
        circle(x+size/2,y+size/2, size/4, white);
        circle(x+size/2,y+size/2, size/10, base);
    } else if (kind == 2) { /* terminal */
        draw_text(x+9,y+size/2-5,">_",white,2);
    } else if (kind == 3) { /* app grid */
        for(int yy=0;yy<2;yy++) for(int xx=0;xx<2;xx++)
            rounded_rect(x+12+xx*14,y+12+yy*14,10,10,3,white);
    } else { /* browser compass */
        circle(x+size/2,y+size/2,size/3,white);
        circle(x+size/2,y+size/2,size/4,base);
        fill_rect(x+size/2-2,y+size/2-11,4,22,white);
    }
}
static void desktop_draw(void)
{
    const uint32_t white=rgb(245,247,252), muted=rgb(176,187,207);
    const uint32_t panel=rgb(30,39,59), panel2=rgb(42,53,76);
    const uint32_t blue=rgb(20,105,220), cyan=rgb(65,180,225);
    /* Deep blue-gray desktop; no wallpaper required. */
    for (uint32_t y=0; y<screen_h; ++y) {
        uint8_t shade=(uint8_t)(25u + (y*22u)/(screen_h ? screen_h : 1u));
        uint32_t c=rgb((uint8_t)(shade-8u),(uint8_t)(shade+7u),(uint8_t)(shade+28u));
        for(uint32_t x=0;x<screen_w;++x) pixel((int)x,(int)y,c);
    }
    /* Menu bar */
    fill_rect(0,0,(int)screen_w,34,rgb(18,25,40));
    draw_text(18,11,"SPONGEOS",white,1);
    draw_text(112,11,"FILE",muted,1);
    draw_text(154,11,"EDIT",muted,1);
    draw_text(196,11,"VIEW",muted,1);
    draw_text(240,11,"WINDOW",muted,1);
    draw_text((int)screen_w-190,11,"WIFI  SOUND  10:24",white,1);

    /* Desktop window */
    int ww=(int)screen_w*58/100, wh=(int)screen_h*55/100;
    if(ww<440) ww=440; if(wh<300) wh=300;
    int wx=((int)screen_w-ww)/2, wy=((int)screen_h-wh)/2-10;
    rounded_rect(wx+4,wy+7,ww,wh,12,rgb(13,18,29));
    rounded_rect(wx,wy,ww,wh,12,rgb(235,239,247));
    rounded_rect(wx,wy,ww,42,12,rgb(221,227,238));
    fill_rect(wx,wy+28,ww,14,rgb(221,227,238));
    circle(wx+20,wy+21,6,rgb(255,95,87));
    circle(wx+40,wy+21,6,rgb(255,190,55));
    circle(wx+60,wy+21,6,rgb(45,200,90));
    draw_text(wx+ww/2-30,wy+17,"WELCOME",rgb(64,75,94),1);
    fill_rect(wx,wy+42,ww,wh-42,rgb(247,249,253));
    draw_text(wx+34,wy+82,"WELCOME TO SPONGEOS",rgb(40,54,78),2);
    draw_text(wx+34,wy+124,"YOUR DESKTOP IS RUNNING.",rgb(87,101,125),1);
    draw_text(wx+34,wy+158,"THIS IS THE FIRST GRAPHICAL PREVIEW.",rgb(87,101,125),1);
    rounded_rect(wx+34,wy+205,170,38,9,blue);
    draw_text(wx+58,wy+220,"GET STARTED",white,1);
    draw_text(wx+34,wy+wh-28,"SYSTEM VERSION 0.2 - EARLY BUILD",rgb(120,132,153),1);

    /* Dock */
    int dock_w=330, dock_h=76, dock_x=((int)screen_w-dock_w)/2, dock_y=(int)screen_h-dock_h-18;
    rounded_rect(dock_x,dock_y,dock_w,dock_h,18,rgb(32,43,64));
    draw_icon(dock_x+16,dock_y+13,50,0,rgb(70,150,235));
    draw_icon(dock_x+78,dock_y+13,50,1,rgb(105,112,130));
    draw_icon(dock_x+140,dock_y+13,50,2,rgb(38,42,53));
    draw_icon(dock_x+202,dock_y+13,50,3,rgb(135,91,210));
    draw_icon(dock_x+264,dock_y+13,50,4,rgb(35,155,130));
    /* Simple pointer */
    int mx=(int)screen_w/2+ww/2-35, my=wy+wh/2+35;
    for(int i=0;i<15;i++) for(int j=0;j<=i/2;j++)
        pixel(mx+j,my+i,white);
    for(int i=0;i<14;i++) pixel(mx+1+i/2,my+i,rgb(24,30,43));
}
static void boot_text_fallback(void)
{
    volatile uint16_t *vga=(volatile uint16_t *)0xB8000;
    const char *s="SpongeOS: framebuffer unavailable. Check GRUB graphics mode.";
    for(uint32_t i=0;s[i] && i<80;i++) vga[i]=(uint16_t)(0x1F00u | (uint8_t)s[i]);
}
void kernel_main(uint32_t magic, uint32_t info_address)
{
    serial_init();
    serial_write("SpongeOS: kernel entry reached.\r\n");
    serial_write("Boot successful. Welcome!\r\n");
    if (magic != MULTIBOOT_BOOTLOADER_MAGIC || info_address == 0) {
        boot_text_fallback();
        for(;;) __asm__ volatile("hlt");
    }
    const struct multiboot_info *info=(const struct multiboot_info *)info_address;
    if ((info->flags & MULTIBOOT_INFO_FRAMEBUFFER)==0 ||
        info->framebuffer_addr==0 || info->framebuffer_bpp!=32 ||
        info->framebuffer_type!=1 || info->framebuffer_width<640 ||
        info->framebuffer_height<480) {
        serial_write("Framebuffer unavailable or unsupported.\r\n");
        boot_text_fallback();
        for(;;) __asm__ volatile("hlt");
    }
    fb=(volatile uint32_t *)(uintptr_t)info->framebuffer_addr;
    screen_w=info->framebuffer_width;
    screen_h=info->framebuffer_height;
    pitch_pixels=info->framebuffer_pitch/4u;
    red_pos=info->color_info[0];
    green_pos=info->color_info[2];
    blue_pos=info->color_info[4];
    serial_write("SpongeOS graphical desktop initialized.\r\n");
    desktop_draw();
    serial_write("Desktop rendered. Input drivers and window manager are next milestones.\r\n");
    for(;;) __asm__ volatile("hlt");
}
