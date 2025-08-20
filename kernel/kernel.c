#include "../uart/uart0.h"
#include "../uart/uart1.h"
#include "mbox.h"
#include "framebf.h"
#include "utils.h"
#include "game.h"

#define MAX_CMD_SIZE 100
#define ASCII_DELETE 127

void cli()
{
    static char cli_buffer[MAX_CMD_SIZE];
    static int index = 0;

    // Read and send back each char
    char c = uart_getc();

    // Handle backspace
    if ((c == '\b'  || c == ASCII_DELETE) && index > 0){
        index--;
        uart_puts("\b \b");
        cli_buffer[index] = '\0';
    }
    // Put into a buffer until got new line character
    else if (c != '\n'){
        uart_sendc(c);
        cli_buffer[index] = c; // Store into the buffer
        index++;
    } 
    else if (c == '\n'){
        cli_buffer[index] = '\0';

        // uart_puts("\nGot commands: ");
        // uart_puts(cli_buffer); uart_puts("\n");

        // Compare with supported commands and execute
        if (my_strcmp(cli_buffer, "help") == 0) {
            colored_text("yellow",
            "\nList of all available commands, enter number to run the following command:\n"
            "1 - Picture display\n"
            "2 - Play a video\n"
            "3 - Play game\n"
            "4 - About\n");
        } else if (my_strcmp(cli_buffer, "1") == 0) {
            drawPicHandler();
        } else if (my_strcmp(cli_buffer, "2") == 0) {
            runVideo();
        } else if (my_strcmp(cli_buffer, "3") == 0) {
             gameLoop();
            // playgame();
        } else if (my_strcmp(cli_buffer, "4") == 0) {
            about();
        } else {
            uart_puts("\nUnknown command: ");
            uart_puts(cli_buffer); uart_puts("\n");
        }

        // Return to command line
        index = 0;

        // Print the command prompt again
        uart_puts("\nMyOS> ");
    }
}


void main() {
    // set up serial console
    uart_init();
    welcome_message();
    // Initialize frame buffer
    framebf_init();
    // Print the command prompt
    uart_puts("MyOS> ");

    // echo everything back
    while(1) {
    cli();
    }
}
