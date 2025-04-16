#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "filesystem.h"
#include "flash_ops.c"


#define MAX_FILE_CONTENT_SIZE 1024  // Max size for each file

// Global storage for file entries (Metadata)
FileEntry file_table[MAX_FILES];  

// Global storage for actual file contents
char file_contents[MAX_FILES][MAX_FILE_CONTENT_SIZE];

extern FS_FILE* open_files[MAX_FILES];  // Reference to open_files from cli.c


/**
 * Opens a file with the given path and mode.
 * 
 * If the mode is "r" (read), it searches for an existing file.
 * If the mode is "w" (write), it creates a new file if it doesn’t exist.
 *
 * @param path The filename to open.
 * @param mode The mode ("r" = read, "w" = write).
 * @return A pointer to FS_FILE if successful, NULL otherwise.
 */
 FS_FILE* fs_open(const char* path, const char* mode) {
    if (!path || !mode) return NULL;

    // Step 1: Check if the file exists
    for (int i = 0; i < MAX_FILES; i++) {
        if (file_table[i].in_use && strcmp(file_table[i].filename, path) == 0) {
            if (mode[0] == 'c') {
                return NULL; // File already exists
            }

            file_table[i].is_open = true;
            FS_FILE *file = (FS_FILE*) malloc(sizeof(FS_FILE));
            file->entry = &file_table[i];

            // Fix: Always start reading from position 0 in "r" mode
            if (mode[0] == 'r') {
                file->position = 0;
            } else if (mode[0] == 'a') {
                file->position = file_table[i].size; // Append mode starts at end
            } else {
                file->position = 0;
            }

            return file;
        }
    }

    // Step 2: If mode is "c", create a new file ONLY if it doesn't exist
    if (mode[0] == 'c') {
        for (int i = 0; i < MAX_FILES; i++) {
            if (!file_table[i].in_use) {
                strcpy(file_table[i].filename, path);
                file_table[i].size = 0;
                file_table[i].in_use = true;
                file_table[i].is_open = true;

                FS_FILE *file = (FS_FILE*) malloc(sizeof(FS_FILE));
                file->entry = &file_table[i];
                file->position = 0;
                return file;
            }
        }
    }

    return NULL;
}



/**
 * Closes the specified file.
 *
 * @param file A pointer to the file to be closed.
 */
 void fs_close(FS_FILE* file) {
    if (file) {
        printf("\nClosing file: %s\n", file->entry->filename);
        file->entry->is_open = false;  // Mark as closed
        free(file);  // Free the file handle
    }
}

/**
 * Reads data from the specified file into the provided buffer.
 *
 * @param file   A pointer to the file from which to read.
 * @param buffer A pointer to the buffer where the read data will be stored.
 * @param size   The maximum number of bytes to read.
 * @return The number of bytes read, or -1 if an error occurred.
 */
 int fs_read(FS_FILE* file, void* buffer, int size) {
    if (!file || !file->entry || !buffer) return -1;

    int available = file->entry->size - file->position;
    int to_read = (size > available) ? available : size;

    if (to_read <= 0) {
        printf("\nNothing to read (end of file).\n");
        return 0;
    }

    uint32_t offset = FLASH_TARGET_OFFSET + (file->entry - file_table) * FLASH_SECTOR_SIZE + file->position;
    flash_read_safe(offset, (uint8_t*)buffer, to_read);

    file->position += to_read;
    ((char*)buffer)[to_read] = '\0';  // Null-terminate

    printf("\nRead %d bytes from '%s'. New position: %d\n", to_read, file->entry->filename, file->position);
    return to_read;
}
/**
 * Writes data from the provided buffer to the specified file.
 *
 * @param file   A pointer to the file to which to write.
 * @param buffer A pointer to the buffer containing the data to be written.
 * @param size   The number of bytes to write.
 * @return The number of bytes written, or -1 if an error occurred.
 */
 int fs_write(FS_FILE* file, const void* buffer, int size) {

    // Calculate flash offset
    uint32_t offset = FLASH_TARGET_OFFSET + (file->entry - file_table) * FLASH_SECTOR_SIZE;

    printf("\n Writing to file '%s' at position %d\n", file->entry->filename, file->position);

    // Erase before writing
    flash_erase_safe(offset);
    flash_write_safe(offset, (const uint8_t*)buffer, size);

    file->entry->size = size;
    return size;
}


/**
 * Sets the file position indicator for the specified file.
 *
 * @param file   A pointer to the file to seek in.
 * @param offset The number of bytes to offset from the specified position.
 * @param whence The position from which to calculate the offset.
 * @return 0 if successful, or -1 if an error occurred.
 */
/**
 * Moves the file pointer to a specific position.
 *
 * @param file   The file handle.
 * @param offset The byte offset to move.
 * @param whence The reference position (SEEK_SET, SEEK_CUR, SEEK_END).
 * @return 0 if successful, -1 if error.
 */
 int fs_seek(FS_FILE* file, long offset, int whence) {
    if (!file || !file->entry || !file->entry->in_use) {
        printf("\nError: Invalid file.\n");
        return -1;
    }

    long new_position;

    switch (whence) {
        case SEEK_SET:
            new_position = offset;
            break;
        case SEEK_CUR:
            new_position = file->position + offset;
            break;
        case SEEK_END:
            new_position = file->entry->size + offset;
            break;
        default:
            printf("\nError: Invalid whence parameter.\n");
            return -1;
    }

    if (new_position < 0 || new_position > file->entry->size) {
        printf("\nError: Seek position out of bounds. Requested: %ld, File size: %d\n", 
               new_position, file->entry->size);
        return -1;
    }

    file->position = new_position;  // Update file pointer position
    printf("\n Seek successful. New position: %ld\n", file->position);
    return 0;
}



/**
 * Lists all files stored in the filesystem.
 */
 void fs_list_files() {
    printf("\nStored Files:\n");
    int found = 0;

    for (int i = 0; i < MAX_FILES; i++) {
        if (file_table[i].in_use) {  // Check if file exists
            printf("- %s (Size: %u bytes) %s\n", 
                file_table[i].filename, 
                file_table[i].size, 
                file_table[i].is_open ? "[OPEN]" : "[CLOSED]"
            );
            found = 1;
        }
    }

    if (!found) {
        printf("No files found.\n");
    }
}


int fs_delete(const char* path) {
    for (int i = 0; i < MAX_FILES; i++) {
        if (file_table[i].in_use && strcmp(file_table[i].filename, path) == 0) {
            file_table[i].in_use = false;
            file_table[i].size = 0;
            memset(file_contents[i], 0, 1024);  // Clear data
            printf("\nFile '%s' deleted successfully.\n", path);
            return 0;
        }
    }
    return -1;  // File not found
}

void fs_wipe(){
    printf("\nWiping all files from the filesystem...\n");

    for (int i = 0; i < MAX_FILES; i++) {
        file_table[i].in_use = false;  // Mark file as deleted
        file_table[i].size = 0;
        file_table[i].is_open = false;
        memset(file_table[i].filename, 0, sizeof(file_table[i].filename)); // Clear name
        memset(file_contents[i], 0, sizeof(file_contents[i]));  // Clear file content
        open_files[i] = NULL;  // Remove open file references
    }

    printf("\nAll files have been wiped successfully!\n");
}
int fs_append(FS_FILE* file, const void* buffer, int size) {
    if (!file || !file->entry || !buffer || size <= 0) {
        printf("\nError: Invalid parameters for append.\n");
        return -1;
    }

    // Check size limit
    int new_size = file->entry->size + size;
    if (new_size > MAX_FILE_CONTENT_SIZE) {  // Use consistent macro
        printf("\nError: Cannot append. File size limit exceeded.\n");
        return -1;
    }

    // Temporary buffer for existing + new data
    char temp_buffer[MAX_FILE_CONTENT_SIZE];
    memset(temp_buffer, 0, MAX_FILE_CONTENT_SIZE);

    // Step 1: Read existing content from flash
    uint32_t base_offset = FLASH_TARGET_OFFSET + (file->entry - file_table) * FLASH_SECTOR_SIZE;
    if (file->entry->size > 0) {
        flash_read_safe(base_offset, (uint8_t*)temp_buffer, file->entry->size);
    }

    // Step 2: Append new data to the buffer
    memcpy(temp_buffer + file->entry->size, buffer, size);

    // Step 3: Erase and write the full content back to flash
    flash_erase_safe(base_offset);
    flash_write_safe(base_offset, (uint8_t*)temp_buffer, new_size);

    // Step 4: Update RAM content (if used by fs_read)
    memcpy(file_contents[file->entry - file_table], temp_buffer, new_size);

    // Step 5: Update file metadata
    file->entry->size = new_size;
    file->position = new_size;  // Move position to end after append

    printf("\n📝 Appended to file '%s'. New size: %d bytes\n", file->entry->filename, new_size);
    return size;
}

int fs_clear(FS_FILE* file) {
    // Step 1: Erase the file content in flash memory
    uint32_t offset = FLASH_TARGET_OFFSET + (file->entry - file_table) * FLASH_SECTOR_SIZE;
    flash_erase_safe(offset);  // Erase the content in flash

    // Step 2: Reset the file metadata
    file->entry->size = 0;   // Reset file size
    file->position = 0;       // Move file pointer to start

    // Step 3: Clear RAM content (if applicable)
    memset(file_contents[file->entry - file_table], 0, FILE_CONTENT_SIZE);

    printf("\nFile '%s' has been cleared. Content erased, but file remains.\n", file->entry->filename);
    return 0;
}

int fs_help() {
    printf("\nAvailable commands:\n");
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
    return 0;
}

int fs_rename(const char* old_path, const char* new_path) {
    if (!old_path || !new_path) return -1;

    for (int i = 0; i < MAX_FILES; i++) {
        if (file_table[i].in_use && strcmp(file_table[i].filename, old_path) == 0) {
            // Check if new_path already exists
            for (int j = 0; j < MAX_FILES; j++) {
                if (file_table[j].in_use && strcmp(file_table[j].filename, new_path) == 0) {
                    printf("\nError: '%s' already exists.\n", new_path);
                    return -1;
                }
            }
            // Rename by updating filename
            strncpy(file_table[i].filename, new_path, sizeof(file_table[i].filename) - 1);
            file_table[i].filename[sizeof(file_table[i].filename) - 1] = '\0'; // Ensure null-terminated
            printf("\nFile renamed from '%s' to '%s'.\n", old_path, new_path);
            return 0;
        }
    }
    printf("\nError: File '%s' not found.\n", old_path);
    return -1;
}
    





