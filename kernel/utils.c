#include "font.h"
#include "framebf.h"
#include "utils.h"
#include "video.h"
#include "picture.h"
#include "..\uart\uart0.h"

/* Functions to display text on the screen */
// Note: zoom = 0 will not display the character
void drawChar(unsigned char ch, int x, int y, unsigned int attr, int zoom)
{
    unsigned char *glyph = (unsigned char *)&font + (ch < FONT_NUMGLYPHS ? ch : 0) * FONT_BPG;

    for (int i = 1; i <= (FONT_HEIGHT * zoom); i++)
    {
        for (int j = 0; j < (FONT_WIDTH * zoom); j++)
        {
            unsigned char mask = 1 << (j / zoom);
            if (*glyph & mask)
            { // only draw pixels belong to the character glyph
                drawPixelARGB32(x + j, y + i, attr);
            }
        }
        glyph += (i % zoom) ? 0 : FONT_BPL;
    }
}

void drawString(int x, int y, char *str, unsigned int attr, int zoom)
{
    while (*str)
    {
        if (*str == '\r')
        {
            x = 0;
        }
        else if (*str == '\n')
        {
            x = 0;
            y += (FONT_HEIGHT * zoom);
        }
        else
        {
            drawChar(*str, x, y, attr, zoom);
            x += (FONT_WIDTH * zoom);
        }
        str++;
    }
}

/* Functions to delay, set/wait timer */

void wait_msec(unsigned int msVal)
{
    register unsigned long f, t, r, expiredTime;

    // Get the current counter frequency (Hz)
    asm volatile("mrs %0, cntfrq_el0" : "=r"(f));

    // Read the current counter value
    asm volatile("mrs %0, cntpct_el0" : "=r"(t));

    // Calculate expire value for counter
    /* Note: both expiredTime and counter value t are 64 bits,
    thus, it will still be correct when the counter is overflow */
    expiredTime = t + (f / 1000) * msVal;

    do
    {
        asm volatile("mrs %0, cntpct_el0" : "=r"(r));
    } while (r < expiredTime);
}

void set_wait_timer(int set, unsigned int msVal)
{
    static unsigned long expiredTime = 0; // declare static to keep value
    register unsigned long r, f, t;

    if (set)
    { /* SET TIMER */
        // Get the current counter frequency (Hz)
        asm volatile("mrs %0, cntfrq_el0" : "=r"(f));

        // Read the current counter
        asm volatile("mrs %0, cntpct_el0" : "=r"(t));

        // Calculate expired time:
        expiredTime = t + (f / 1000) * msVal;
    }
    else
    { /* WAIT FOR TIMER TO EXPIRE */
        do
        {
            asm volatile("mrs %0, cntpct_el0" : "=r"(r));
        } while (r < expiredTime);
    }
}

void welcome_message()
{
    colored_text("green",
        "ooooooooooo ooooooooooo ooooooooooo ooooooooooo   ooooooo         o88    ooooooo     ooooooo   \n"
        " 888    88   888    88   888    88  88  888  88 o88     888     o8888   888    88o o888  o888o \n"
        " 888ooo8     888ooo8     888ooo8        888           o888    o88 888    888oo8888 888  8  888 \n"
        " 888    oo   888    oo   888    oo      888        o888   o o888oo888oo       888  888o8  o888 \n"
        "o888ooo8888 o888ooo8888 o888ooo8888    o888o    o8888oooo88      o888o     o888      88ooo88   \n"
        "                                                                                               \n"
        "oooooooooo       o      oooooooooo  ooooooooooo      ooooooo    oooooooo8                      \n"
        " 888    888     888      888    888  888    88     o888   888o 888                             \n"
        " 888oooo88     8  88     888oooo88   888ooo8       888     888  888oooooo                      \n"
        " 888    888   8oooo88    888  88o    888    oo     888o   o888         888                     \n"
        "o888ooo888  o88o  o888o o888o  88o8 o888ooo8888      88ooo88   o88oooo888                      \n"
        "                                                                                               \n"
    );
    colored_text("cyan",
    "      Developed by Group 5                                                                     \n"
    "      Group member: Dinh Xuan Minh   - S3891847                                                \n"
    "                    Nguyen Man Dat   - S3877932                                                \n"  
    "                    Le Tran Nhat Nam - S3911298                                                \n"
    "                    Pham Thang Long  - S3877715                                                \n\n"
    );
}

void drawPicture(const unsigned long *picture, int width, int height, int x, int y)
{
    for (int i = 0; i < height; i++)
    {
        for (int j = 0; j < width; j++)
        {
            unsigned int pixel = picture[i * width + j];

            // Convert the RGB888 pixel to ARGB32
            unsigned int argbPixel = (0xFF << 24) | pixel;

            drawPixelARGB32(x + j, y + i, argbPixel);
        }
    }
}

void drawPicHandler() {
    uart_puts("\nScrolling mode: On\nPress W or S to scroll up or down.\nPress ENTER key to exit.\n");
    int scroll_y = 0;
    clearScreen();
    drawPicture(picture_1536x2048px, 1536,2048,0,scroll_y);
    drawString(50,scroll_y, "Task 1", 0x00FF0000, 2);
    while (1) {
        char c = uart_getc();
        if (c == 'w') {
            if (scroll_y < 0) {
            scroll_y += 10;  // Scroll up by 10 pixel
            drawPicture(picture_1536x2048px, 1536,2048,0,scroll_y);
            drawString(50,scroll_y, "Task 1", 0x00FF0000, 2);
              // Add a small delay
            }
        } else if (c == 's') {
            if (scroll_y - 768 > -2048) {  // avoid scrolling too far. 768: offset | 2048: picture height  
            scroll_y -= 10;  // Scroll down by 10 pixel
            drawPicture(picture_1536x2048px, 1536,2048,0,scroll_y);
            drawString(50,scroll_y, "Task 1", 0x00FF0000, 2);
            }
        } else if (c == '\n') {
            clearScreen();
            break;
        }
        wait_msec(16);
    }
}

void runVideo()
{
    uart_puts("\nRunning looped video. Press ENTER key to stop.\n");
    while (1)
    {
        for (int i = 0; i < 74; i++)
        {
            // Draw the current frame
            drawPicture(epd_bitmap_allArray[i], 640, 360, 0, 0);
            wait_msec(100); // Delay 100ms
            // Check if the Enter key was pressed
            int c = getUart();
            if (c != -1 && c == '\n')
            {
                clearScreen();
                uart_puts("Video stopped.\n");
                return;
            }
        }
    }
}

void about()
{
    int y = 600;  // Start from the bottom of the screen
    while (y > -768) {  // Stop when the text has moved off the top of the screen
        clearScreen();  // Clear the screen to erase the previous frame
        drawString(50, y + 40, "EEET2490 Embedded Systems: Operating Systems & Interfacing", 0x00FF72DE, 2);
        drawString(300, y + 80, "Group Assignment - Semester 1, 2024", 0x00FF72DE, 2);
        drawString(470, y + 120, "About Us", 0x00FF72DE, 2);
        drawString(470, y + 160, "Group 5", 0x00FF72DE, 2);
        drawLine(300, y + 200, 800, y + 200, 0x0000FF00);

        drawString(300, y + 220, "Dinh Xuan Minh   - S3891847", 0xFF00FFFF, 2);
        drawString(300, y + 260, "Nguyen Man Dat   - S3877932", 0xFF00FFFF, 2);
        drawString(300, y + 300, "Le Tran Nhat Nam - S3911298", 0xFF00FFFF, 2);
        drawString(300, y + 340, "Pham Thang Long  - S3877715", 0xFF00FFFF, 2);

        drawString(350, y + 400, "Picture and video", 0x00cdc48d, 2); // picture and video
        drawString(300, y + 440, "Pham Thang Long", 0xFF00FFFF, 2);
        drawString(300, y + 480, "Le Tran Nhat Nam", 0xFF00FFFF, 2);

        drawString(350, y + 540, "Game development", 0x00cdc48d, 2); // game developments
        drawString(300, y + 580, "Dinh Xuan Minh", 0xFF00FFFF, 2);
        drawString(300, y + 620, "Nguyen Man Dat", 0xFF00FFFF, 2);

        drawString(200, y + 660, "Thank you for playing our game! UwU UwU", 0xFF00FFFF, 2);
        y -= 3;  // Move the text up by 1 pixel
        wait_msec(40);  // Wait a bit before the next frame
    }
    clearScreen();
}


char *color_to_ansi_code(char *color, int is_bg) {
        if (my_strcmp(color, "black") == 0)
            return is_bg ? "40" : "30";
        if (my_strcmp(color, "red") == 0)
            return is_bg ? "41" : "31";
        if (my_strcmp(color, "green") == 0)
            return is_bg ? "42" : "32";
        if (my_strcmp(color, "yellow") == 0)
            return is_bg ? "43" : "33";
        if (my_strcmp(color, "blue") == 0)
            return is_bg ? "44" : "34";
        if (my_strcmp(color, "purple") == 0)
            return is_bg ? "45" : "35";
        if (my_strcmp(color, "cyan") == 0)
            return is_bg ? "46" : "36";
        if (my_strcmp(color, "white") == 0)
            return is_bg ? "47" : "37";
        return "0"; // Default to "reset" if unknown
}

void colored_text(char *color, char *text) {
    char *color_code = color_to_ansi_code(color, 0); // 0 for foreground color
    uart_puts("\033["); // Start of ANSI escape code
    uart_puts(color_code);
    uart_puts("m"); // End of ANSI escape code
    uart_puts(text); // Print the text
    uart_puts("\033[0m"); // Reset to default color
}

void playGame() {
    drawString(50, 50, "Press ENTER to start the game", 0x00FF0000, 2);
    
}