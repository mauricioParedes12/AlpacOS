#include <alpacos/drivers.h>
#include <alpacos/interrupts.h>
#include <alpacos/io.h>

#define PS2_DATA 0x60u
#define PS2_STATUS 0x64u
#define WAIT_LIMIT 100000u
static bool enabled;
static uint8_t device_id, packet[4];
static unsigned packet_index;
static input_stats_t stats;

static bool write_port(uint16_t port, uint8_t value)
{
    for (unsigned i = 0u; i < WAIT_LIMIT; ++i) {
        if ((inb(PS2_STATUS) & 2u) == 0u) { outb(port, value); return true; }
        cpu_relax();
    }
    return false;
}

static bool read_byte(bool auxiliary, uint8_t *value)
{
    for (unsigned i = 0u; i < WAIT_LIMIT; ++i) {
        uint8_t status = inb(PS2_STATUS);
        if ((status & 1u) != 0u) {
            uint8_t byte = inb(PS2_DATA);
            if ((status & 0xC0u) != 0u) return false;
            if (((status & 0x20u) != 0u) == auxiliary) { *value = byte; return true; }
        }
        cpu_relax();
    }
    return false;
}

static bool write_config(uint8_t config)
{
    return write_port(PS2_STATUS, 0x60u) && write_port(PS2_DATA, config);
}

static bool mouse_command(uint8_t command)
{
    /* 0xFE pide reenviar. Todos los intentos y esperas tienen limite. */
    for (unsigned retry = 0u; retry < 3u; ++retry) {
        uint8_t reply;
        if (!write_port(PS2_STATUS, 0xD4u) || !write_port(PS2_DATA, command) ||
            !read_byte(true, &reply)) return false;
        if (reply == 0xFAu) return true;
        if (reply != 0xFEu) return false;
    }
    return false;
}

bool mouse_init(void)
{
    /* Inicializacion durante el boot, antes de habilitar interrupciones.
       Inhibir el teclado evita confundir sus scancodes con respuestas del
       controlador. Se vuelve a habilitar tambien si no hay raton con rueda. */
    enabled = false;
    packet_index = 0u;
    stats = (input_stats_t){0};
    bool have_config = false;
    uint8_t config = 0u;
    if (!write_port(PS2_STATUS, 0xADu)) return false;
    for (unsigned i = 0u; i < 256u && (inb(PS2_STATUS) & 1u) != 0u; ++i) (void)inb(PS2_DATA);
    if (!write_port(PS2_STATUS, 0x20u) || !read_byte(false, &config)) goto failed;
    have_config = true;
    if (!write_port(PS2_STATUS, 0xA8u)) goto failed;
    if (!mouse_command(0xF5u) || !mouse_command(0xF6u)) goto failed;
    /* IntelliMouse: 200,100,80 muestras/s habilita paquetes de cuatro bytes. */
    const uint8_t rates[] = {200u, 100u, 80u};
    for (unsigned i = 0u; i < sizeof(rates); ++i)
        if (!mouse_command(0xF3u) || !mouse_command(rates[i])) goto failed;
    if (!mouse_command(0xF2u) || !read_byte(true, &device_id) ||
        (device_id != 3u && device_id != 4u)) goto failed;
    /* IRQ12 activa; reloj AUX habilitado. Mantener la configuracion IRQ1. */
    if (!write_config((uint8_t)((config | 2u) & (uint8_t)~0x20u)) ||
        !mouse_command(0xF4u) || !write_port(PS2_STATUS, 0xAEu)) goto failed;
    enabled = true;
    irq_register_handler(12u, ps2_input_interrupt);
    return true;

failed:
    if (have_config) (void)write_config((uint8_t)(config & (uint8_t)~2u));
    (void)write_port(PS2_STATUS, 0xA7u);
    (void)write_port(PS2_STATUS, 0xAEu);
    return false;
}

void mouse_receive(uint8_t byte, bool invalid)
{
    if (!enabled) return;
    if (invalid) { packet_index = 0u; ++stats.dropped; return; }
    if (packet_index == 0u && (byte & 8u) == 0u) { ++stats.dropped; return; }
    packet[packet_index++] = byte;
    if (packet_index != sizeof(packet)) return;
    packet_index = 0u;
    ++stats.received;
    /* Desbordamientos X/Y no cambian el byte de rueda. Ignorar movimiento
       y botones: el dispositivo solo navega el historial, no edita la linea. */
    int wheel;
    if (device_id == 3u) wheel = (int)(int8_t)packet[3];
    else {
        if ((packet[3] & 0xC0u) != 0u) return; /* Rueda horizontal extendida. */
        wheel = (int)(packet[3] & 0x0Fu);
        if ((wheel & 8) != 0) wheel -= 16;
    }
    if (wheel != 0) vga_scrollback(-wheel * 3);
}

void mouse_get_stats(input_stats_t *out)
{
    uint32_t flags = interrupts_save();
    if (out != 0) *out = stats;
    interrupts_restore(flags);
}
