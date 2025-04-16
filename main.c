#include <stdio.h>
#include <string.h>
#include "pico/stdlib.h"
#include "hardware/gpio.h"
#include "filesystem.h"
#include "custom_fgets.h"
#include "cli.h"

#define LED_PIN 25
#define MAX_COMMAND_LENGTH 100  // Max input length

int main() {
    stdio_init_all();  // Initialize USB serial communication
    gpio_init(LED_PIN);
    gpio_set_dir(LED_PIN, GPIO_OUT);
    
    char command[MAX_COMMAND_LENGTH];

    // Wait for USB connection
    while (!stdio_usb_connected()) {
        sleep_ms(100);
    }

    printf("Pico Flash Storage CLI\n");
    printf("Available commands:\n");
    printf("Create_File <filename>\n");
    printf("Write_File <filename> <data>\n");
    printf("Append_File <filename> <data>\n");
    printf("Read_File <filename> <size>\n");
    printf("Close_File <filename>\n");
    printf("Open_File <filename>\n");
    printf("List_Files\n");
    printf("Seek_File <filename> <offset> <whence>\n");
    printf("Rename_File <old filename> <new filename> \n");
    printf("Clear_File <filename>\n");
    printf("Delete_File <filename>\n");

    while (1) {
        gpio_put(LED_PIN, 1);  // Turn LED on
        sleep_ms(500);
        gpio_put(LED_PIN, 0);  // Turn LED off
        sleep_ms(500);

        // Read user input
        printf("\nEnter Command: ");  // Command prompt
        custom_fgets(command, sizeof(command), stdin);
        command[strcspn(command, "\n")] = '\0';  // Remove newline character

        // Process user command
        execute_command(command);
    }

    return 0;
}
