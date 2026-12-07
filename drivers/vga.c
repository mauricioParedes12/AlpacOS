#include <alpacos/drivers.h>
#include <alpacos/interrupts.h>
#include <alpacos/io.h>

#define VGA_WIDTH 80u
#define VGA_HEIGHT 25u
#define HISTORY_LINES 1024u
static volatile uint16_t *const buffer = (volatile uint16_t *)0xB8000;
/* La pantalla activa sigue recibiendo salida mientras se consulta el pasado.
   El historial conserva celdas completas, incluidos sus colores. */
static uint16_t screen[VGA_HEIGHT][VGA_WIDTH];
static uint16_t history[HISTORY_LINES][VGA_WIDTH];
static unsigned history_head, history_count, view_offset;
static unsigned row, col;
static uint8_t color = 0x07;
static uint8_t cursor_start;

static uint16_t cell(char c)
{
    return (uint16_t)(uint8_t)c | (uint16_t)((uint16_t)color << 8);
}

static void update_cursor(void)
{
    /* No mostrar un cursor de escritura sobre una linea historica. */
    outb(0x3D4, 0x0A);
    outb(0x3D5, (uint8_t)(cursor_start | (view_offset != 0u ? 0x20u : 0u)));
    if (view_offset != 0u) return;
    uint16_t pos = (uint16_t)(row * VGA_WIDTH + col);
    outb(0x3D4, 0x0F);
    outb(0x3D5, (uint8_t)pos);
    outb(0x3D4, 0x0E);
    outb(0x3D5, (uint8_t)(pos >> 8));
}

static void redraw(void)
{
    unsigned first = history_count - view_offset;
    for (unsigned y = 0u; y < VGA_HEIGHT; ++y) {
        unsigned line = first + y;
        const uint16_t *source = line < history_count ?
            history[(history_head + line) % HISTORY_LINES] : screen[line - history_count];
        for (unsigned x = 0u; x < VGA_WIDTH; ++x) buffer[y * VGA_WIDTH + x] = source[x];
    }
    update_cursor();
}

static void put_cell(unsigned y, unsigned x, uint16_t value)
{
    screen[y][x] = value;
    /* Una parte de la pantalla activa puede seguir visible en el historial. */
    if (y + view_offset < VGA_HEIGHT) buffer[(y + view_offset) * VGA_WIDTH + x] = value;
}

static void scroll(void)
{
    if (row < VGA_HEIGHT) return;
    unsigned slot = (history_head + history_count) % HISTORY_LINES;
    for (unsigned x = 0u; x < VGA_WIDTH; ++x) history[slot][x] = screen[0][x];
    if (history_count < HISTORY_LINES) ++history_count;
    else history_head = (history_head + 1u) % HISTORY_LINES;
    /* Mantener anclada la lectura si otro hilo imprime. Al agotarse el
       anillo, solo se pierde la linea mas antigua, no el contenido reciente. */
    if (view_offset != 0u && view_offset < history_count) ++view_offset;
    for (unsigned y = 0u; y + 1u < VGA_HEIGHT; ++y)
        for (unsigned x = 0u; x < VGA_WIDTH; ++x) screen[y][x] = screen[y + 1u][x];
    for (unsigned x = 0u; x < VGA_WIDTH; ++x) screen[VGA_HEIGHT - 1u][x] = cell(' ');
    row = VGA_HEIGHT - 1u;
    redraw();
}

void vga_init(void)
{
    color = 0x07;
    outb(0x3D4, 0x0A);
    cursor_start = (uint8_t)(inb(0x3D5) & 0x1Fu);
    vga_clear();
}

void vga_clear(void)
{
    history_head = history_count = view_offset = 0u;
    for (unsigned y = 0u; y < VGA_HEIGHT; ++y)
        for (unsigned x = 0u; x < VGA_WIDTH; ++x) screen[y][x] = cell(' ');
    row = col = 0u;
    redraw();
}

void vga_set_color(uint8_t new_color) { color = new_color; }

void vga_scrollback(int lines)
{
    uint32_t flags = interrupts_save();
    if (lines > 0) {
        unsigned amount = (unsigned)lines;
        unsigned remaining = history_count - view_offset;
        view_offset += amount > remaining ? remaining : amount;
    } else {
        unsigned amount = 0u - (unsigned)lines;
        view_offset -= amount > view_offset ? view_offset : amount;
    }
    redraw();
    interrupts_restore(flags);
}

void vga_follow_output(void)
{
    uint32_t flags = interrupts_save();
    if (view_offset != 0u) {
        view_offset = 0u;
        redraw();
    }
    interrupts_restore(flags);
}

void vga_putc(char c)
{
    if (c == '\n') {
        col = 0u;
        ++row;
    } else if (c == '\r') {
        col = 0u;
    } else if (c == '\b') {
        if (col > 0u) --col;
        else if (row > 0u) { --row; col = VGA_WIDTH - 1u; }
        put_cell(row, col, cell(' '));
    } else {
        put_cell(row, col, cell(c));
        if (++col == VGA_WIDTH) { col = 0u; ++row; }
    }
    scroll();
    update_cursor();
}
