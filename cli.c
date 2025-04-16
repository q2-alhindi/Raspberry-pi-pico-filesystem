#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "filesystem.h"

#define MAX_INPUT_SIZE 256  // Max size of command input
#define MAX_BUFFER_SIZE 1024  // Define buffer size for file reads

extern FileEntry file_table[MAX_FILES];  
extern char file_contents[MAX_FILES][FILE_CONTENT_SIZE];  

// File handle storage (to keep track of open files)
FS_FILE* open_files[MAX_FILES] = {NULL};  

// Function to execute user commands
void execute_command(const char *command) {
    char filename[256], data[256];
    int size, offset, whence;
    FS_FILE *file;

    // Create_File <filename>
    if (strncmp(command, "Create_File", 11) == 0) {
        sscanf(command, "Create_File %s", filename);

        file = fs_open(filename, "c");  // "c" for create mode
        if (file) {
            int file_index = file->entry - file_table;
            if (file_index >= 0 && file_index < MAX_FILES) {
                open_files[file_index] = file;
            }
            printf("\nFile '%s' created successfully.\n", filename);
        } else {
            printf("\nError: The file '%s' already exists.\n", filename);
        }
    }

    // Open_File <filename>
    else if (strncmp(command, "Open_File", 9) == 0) {
        sscanf(command, "Open_File %s", filename);

        // Check if the file is already open
        for (int i = 0; i < MAX_FILES; i++) {
            if (open_files[i] && strcmp(open_files[i]->entry->filename, filename) == 0) {
                printf("\nError: File '%s' is already open.\n", filename);
                return;
            }
        }

        file = fs_open(filename, "r");  // Open in read mode
        if (file) {
            int file_index = file->entry - file_table;
            if (file_index >= 0 && file_index < MAX_FILES) {
                open_files[file_index] = file;
            }
            printf("\nFile '%s' opened successfully.\n", filename);
        } else {
            printf("\nError: File '%s' does not exist.\n", filename);
        }
    }

    // Close_File <filename>
    else if (strncmp(command, "Close_File", 10) == 0) {

        // First, check if the file even exists
    int file_exists = 0;
    for (int i = 0; i < MAX_FILES; i++) {
        if (file_table[i].in_use && strcmp(file_table[i].filename, filename) == 0) {
            file_exists = 1;  // File is found
            break;
        }
    }

    if (file_exists == 0) {
        printf("\nError: File '%s' does not exist.\n", filename);
        return;
    }
        sscanf(command, "Close_File %s", filename);
        for (int i = 0; i < MAX_FILES; i++) {
            if (open_files[i] && strcmp(open_files[i]->entry->filename, filename) == 0) {
                fs_close(open_files[i]);
                open_files[i] = NULL;
                printf("\nFile '%s' closed successfully.\n", filename);
                return;
            }
        }
        printf("\nError: File '%s' is already closed.\n", filename);
    }


    // Read_File <filename> <size>
    else if (strncmp(command, "Read_File", 9) == 0) {
        sscanf(command, "Read_File %s %d", filename, &size);
    
        // Step 1: Check if the file exists
        FS_FILE* file = NULL;
        int exists = 0;
        for (int i = 0; i < MAX_FILES; i++) {
            if (file_table[i].in_use && strcmp(file_table[i].filename, filename) == 0) {
                exists = 1;  
                break;
            }
        }
    
        if (exists == 0) {
            printf("\nError: File '%s' does not exist.\n", filename);
            return;
        }
    
        // Step 2: Check if the file is open
        for (int i = 0; i < MAX_FILES; i++) {
            if (open_files[i] && strcmp(open_files[i]->entry->filename, filename) == 0) {
                file = open_files[i];  
                break;
            }
        }
    
        if (!file) {
            printf("\nError: File '%s' is not open. Open it before reading.\n", filename);
            return;
        }
    
        // Step 3: Read from the file
        char buffer[MAX_BUFFER_SIZE];
        int bytes_read = fs_read(file, buffer, size);

        printf("%s", bytes_read);
    
        // Fix: Only print if we actually read data
        if (file->entry->size>0) {
            buffer[bytes_read] = '\0';  // Null-terminate the string
            printf("\nRead from '%s': %s\n", filename, buffer);
        }
    }
    


    // Write_File <filename> <data>
    else if (strncmp(command, "Write_File", 10) == 0) {
        sscanf(command, "Write_File %s %[^\n]", filename, data);

        FS_FILE* file = NULL;
    int exists = 0;
    for (int i = 0; i < MAX_FILES; i++) {
        if (file_table[i].in_use && strcmp(file_table[i].filename, filename) == 0) {
            exists = 1;  // File exists
            break;
        }
    }

    if (exists == 0) {
        printf("\nError: File '%s' does not exist.\n", filename);
        return ;
    }
        // Only write to an already open file
        file = NULL;
        for (int i = 0; i < MAX_FILES; i++) {
            if (open_files[i] && strcmp(open_files[i]->entry->filename, filename) == 0) {
                file = open_files[i];
                break;
            }
        }

        if (file) {
            fs_write(file, data, strlen(data));
            printf("\nData written to '%s'.\n", filename);
        } else {
            printf("\nError: File '%s' is not open. Open it before writing.\n", filename);
        }
    }

    // Seek_File <filename> <offset> <whence>
    else if (strncmp(command, "Seek_File", 9) == 0) {
        sscanf(command, "Seek_File %s %d %d", filename, &offset, &whence);
    
        // Step 1: Check if the file exists
        int file_exists = 0;
        for (int i = 0; i < MAX_FILES; i++) {
            if (file_table[i].in_use && strcmp(file_table[i].filename, filename) == 0) {
                file_exists = 1;
                break;
            }
        }
    
        if (file_exists == 0) {
            printf("\nError: File '%s' does not exist.\n", filename);
            return;
        }
    
        // Step 2: Use an already open file if possible
        file = NULL;
        for (int i = 0; i < MAX_FILES; i++) {
            if (open_files[i] && strcmp(open_files[i]->entry->filename, filename) == 0) {
                file = open_files[i];
                break;
            }
        }
    
        if (file == NULL) {
            printf("\nError: File '%s' is not open. Open it before seeking.\n", filename);
            return;
        }
    
        // Step 3: Perform the seek operation
        if (fs_seek(file, offset, whence) == 0) {
            printf("\nSeek operation successful on '%s'.\n", filename);
        } else {
            printf("\nError: Seek failed on '%s'.\n", filename);
        }
    }
    

    // Delete_File <filename>
    else if (strncmp(command, "Delete_File", 11) == 0) {
        sscanf(command, "Delete_File %s", filename);
    
        for (int i = 0; i < MAX_FILES; i++) {
            if (file_table[i].in_use && strcmp(file_table[i].filename, filename) == 0) {
                fs_delete(filename);  //  Call fs_delete correctly
                return;  //  Stop after deleting to avoid printing "File not found"
            }
        }
    
        printf("\nError: File '%s' not found.\n", filename);
    }
    // Append_File <filename> <data>
    else if (strncmp(command, "Append_File", 11) == 0) {
        sscanf(command, "Append_File %s %[^\n]", filename, data);

        // Step 1: Check if the file exists
        int file_exists = 0;
        for (int i = 0; i < MAX_FILES; i++) {
            if (file_table[i].in_use && strcmp(file_table[i].filename, filename) == 0) {
                file_exists = 1;
                break;
            }
        }
    
        if (file_exists == 0) {
            printf("\nError: File '%s' does not exist.\n", filename);
            return;
        }
        
        // Step 2: Check if the file is open
        file = NULL;
        for (int i = 0; i < MAX_FILES; i++) {
            if (open_files[i] && strcmp(open_files[i]->entry->filename, filename) == 0) {
                file = open_files[i];
                break;
            }
        }
    
        if (file == NULL) {
            printf("\nError: File '%s' is not open. Open it before Appending.\n", filename);
            return;
        }

        if (fs_append(file, data, strlen(data)) > 0) {
            printf("\nData appended to '%s'.\n", filename);
        } else {
            printf("\nError: Could not append to '%s'.\n", filename);
        }
    } 
    else if (strncmp(command, "Clear_File", 10) == 0) {
        sscanf(command, "Clear_File %s", filename);
    
        // Step 1: Check if the file exists
        int file_exists = 0;
        for (int i = 0; i < MAX_FILES; i++) {
            if (file_table[i].in_use && strcmp(file_table[i].filename, filename) == 0) {
                file_exists = 1;
                break;
            }
        }
    
        if (file_exists == 0) {
            printf("\nError: File '%s' does not exist.\n", filename);
            return;
        }
    
        // Step 2: Check if the file is open
        file = NULL;
        for (int i = 0; i < MAX_FILES; i++) {
            if (open_files[i] && strcmp(open_files[i]->entry->filename, filename) == 0) {
                file = open_files[i];
                break;
            }
        }
    
        if (file == NULL) {
            printf("\nError: File '%s' is not open. Open it before seeking.\n", filename);
            return;
        }
    
        // ✅ Step 3: Call the `fs_clear` function
        if (fs_clear(file) == 0) {
            printf("\nFile '%s' cleared successfully.\n", filename);
        } else {
            printf("\nError: Failed to clear file '%s'.\n", filename);
        }
    }
    
    else if (strncmp(command, "List_Files", 10) == 0) {
        fs_list_files();
    }
    else if(strncmp(command, "Wipe_Files", 10) == 0){
        fs_wipe();
    }
    else if(strncmp(command, "Help", 4) == 0){
        fs_help();
    }
    else if (strncmp(command, "Rename_File", 11) == 0) {
        char old_name[256], new_name[256];
        sscanf(command, "Rename_File %s %s", old_name, new_name);
        fs_rename(old_name, new_name);
    }    
    else {
        printf("\nUnknown command");
    }
}
