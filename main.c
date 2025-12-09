#include "tile_sprite.h"

#define CLEAR_COLOUR COLOUR(255, 0, 0)

#define VGA_MODE_REGISTER_ADDRESS 0x400000

#define VGA_PIXEL_BUFFER_BASE_ADDRESS 0x200000

typedef enum
{
    VGA_32_BIT_160x120_MODE = 0x1,
    VGA_32_BIT_320x240_MODE = 0x2,
    VGA_32_BIT_640x480_MODE = 0x4,
} Vga_Mode;

#define VGA_160x120_PIXEL_COUNT (160 * 120)
#define VGA_320x240_PIXEL_COUNT (320 * 240)
#define VGA_640x480_PIXEL_COUNT (640 * 480)

int pixel_buffer_count = 0;
int width = 0;
int height = 0;

void set_vga_mode(Vga_Mode mode)
{
    volatile uint32_t *vga_mode = (volatile uint32_t *)VGA_MODE_REGISTER_ADDRESS;
    *vga_mode = mode;
    switch (mode)
    {
    case VGA_32_BIT_160x120_MODE:
        pixel_buffer_count = VGA_160x120_PIXEL_COUNT;
        width = 160;
        height = 120;
        break;
    case VGA_32_BIT_320x240_MODE:
        pixel_buffer_count = VGA_320x240_PIXEL_COUNT;
        width = 320;
        height = 240;
        break;
    case VGA_32_BIT_640x480_MODE:
        pixel_buffer_count = VGA_640x480_PIXEL_COUNT;
        width = 640;
        height = 480;
        break;
    default:
        break;
    }
}

void clear_screen()
{
    volatile uint32_t *vga_buffer = (volatile uint32_t *)VGA_PIXEL_BUFFER_BASE_ADDRESS;
    for (int i = 0; i < pixel_buffer_count; i++)
    {
        *vga_buffer = CLEAR_COLOUR;
        vga_buffer++;
    }
}

void set_pixel(int x, int y, uint32_t colour)
{
    if (x < 0 || x >= width || y < 0 || y >= height)
        return;
    volatile uint32_t *vga_buffer = (volatile uint32_t *)VGA_PIXEL_BUFFER_BASE_ADDRESS;
    vga_buffer[(y * width) + x] = colour;
}

void draw_line(int pt1x, int pt1y, int pt2x, int pt2y, uint32_t colour)
{
    int x0 = pt1x, y0 = pt1y;
    int x1 = pt2x, y1 = pt2y;
    int dx = x1 - x0;
    if (dx < 0)
        dx = -dx;
    int sx = (pt1x < pt2x) ? 1 : -1;

    int dy = y1 - y0;
    if (dy < 0)
        dy = -dy;
    int sy = (pt1y < pt2y) ? 1 : -1;

    int err = (dx > dy ? dx : -dy) / 2;
    int e2;

    while (1)
    {
        set_pixel(x0, y0, colour);

        if (x0 == x1 && y0 == y1)
            break;

        e2 = err;
        if (e2 > -dx)
        {
            err -= dy;
            x0 += sx;
        }
        if (e2 < dy)
        {
            err += dx;
            y0 += sy;
        }
    }
}

void draw_rectangle(int x, int y, int w, int h, uint32_t colour)
{
    if (w <= 0 || h <= 0)
        return;
    // top
    draw_line(x, y, x + w - 1, y, colour);
    // bottom
    draw_line(x, y + h - 1, x + w - 1, y + h - 1, colour);
    // left
    draw_line(x, y, x, y + h - 1, colour);
    // right
    draw_line(x + w - 1, y, x + w - 1, y + h - 1, colour);
}

void draw_rectangle_fill(int x, int y, int w, int h, uint32_t colour)
{
    if (w <= 0 || h <= 0)
        return;
    int x0 = x;
    int x1 = x + w - 1;
    int y0 = y;
    int y1 = y + h - 1;

    for (int yy = y0; yy <= y1; yy++)
    {
        if (yy < 0 || yy >= height)
            continue;
        for (int xx = x0; xx <= x1; xx++)
        {
            if (xx < 0 || xx >= width)
                continue;
            set_pixel(xx, yy, colour);
        }
    }
}

#define JTAG_UART_CONTROL_REGISTER 0x400008
#define JTAG_UART_DATA_REGISTER 0x400004

typedef enum
{
    JTAG_UART_CONTROL_READ_INTERRUPT_ENABLE = 1,
    JTAG_UART_CONTROL_WRITE_INTERRUPT_ENABLE = (1 << 1),
    JTAG_UART_CONTROL_READ_INTERRUPT_PENDING = (1 << 2),
    JTAG_UART_CONTROL_WRITE_INTERRUPT_PENDING = (1 << 3),
    JTAG_UART_CONTROL_ACTIVITY = (1 << 4),
} JTAG_CONTROL_REGISTER_FLAGS;

#define JTAG_UART_CONTROL_AVAILABLE_WRITE_SPACE(word) (((uint32_t)word >> 16) & 0xFFFFu)

void putc(char c)
{
    volatile uint32_t *control_register = (volatile uint32_t *)JTAG_UART_CONTROL_REGISTER;
    volatile uint32_t *data_register = (volatile uint32_t *)JTAG_UART_DATA_REGISTER;

    if (JTAG_UART_CONTROL_AVAILABLE_WRITE_SPACE(*control_register))
    {
        *data_register = c;
    }
}

void puts_(char *string, int len)
{
    volatile uint32_t *control_register = (volatile uint32_t *)JTAG_UART_CONTROL_REGISTER;
    volatile uint32_t *data_register = (volatile uint32_t *)JTAG_UART_DATA_REGISTER;

    if (JTAG_UART_CONTROL_AVAILABLE_WRITE_SPACE(*control_register) >= len)
    {
        for (int i = 0; i < len; i++)
        {
            *data_register = (char)string[i];
        }
    }
}

#define puts(s) puts_(s, sizeof(s))

const uint8_t tileMap[15][20] = {
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0},
    {0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0},
    {0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0},
    {0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0},
    {0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0},
    {0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0},
    {0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0},
    {0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0},
    {0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0},
    {0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0},
    {0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0},
    {0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0},
    {0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
};

typedef struct {const uint8_t (*indexList) [16];}tile;

const tile tiles[] = {
 {brick_tile},
 {sky_tile},
};

void draw_player(int tileX, int tileY)
{
    for (int y = 0; y < 16; y++)
    {
        int screenY = tileY * 16 + y;
        for (int x = 0; x < 16; x++)
        {
            uint8_t index = player_model[y][x];
            if (index != 255)
                set_pixel((tileX * 16) + x, screenY, colourPalette[index]);
        }
    }
}

void draw_tile(int tileX, int tileY, int tileIndex){
    for (int y = 0; y < 16; y++)
    {
        int screenY = tileY * 16 + y;
        for (int x = 0; x < 16; x++)
        {
            uint8_t index = tiles[tileIndex].indexList[y][x];
            if (index != 255){
                set_pixel((tileX * 16) + x, screenY, colourPalette[index]);
            }else{
                set_pixel((tileX * 16) + x, screenY, COLOUR(255,255,255));
            }
        }
    }
}

// lets try to make a tile grid game we will assume 320x240 mode
// assuming 16x16 tile size this means 20 tiles by 15 tiles
void main()
{
    set_vga_mode(VGA_32_BIT_320x240_MODE);
    puts("Loading Please Wait...\n");
    
    for (int x = 0; x < 20; x++)
    {
        for (int y = 0; y < 15; y++)
        {
            draw_tile(x, y, tileMap[y][x]);
        }
    }

    puts("finished drawing map, drawing in player...\n");
    draw_player(10, 7);
}