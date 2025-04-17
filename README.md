# Worksheet 1 Part 2 - Filesystems

## 📑 Table of Contents

- [Overview](#overview)
- [Getting Started](#getting-started)
- [Essentials](#essentials)
- [Initialising Project Environment](#initialising-project-environment)
  - [Cloning the Pico SDK](#cloning-the-pico-sdk)
  - [Cloning and Building the Project](#cloning-and-building-the-project)
- [Running the Project](#running-the-project)
- [File Structure](#file-structure)
- [Project Elements](#project-elements)
- [Implementation Details](#implementation-details)
  - [filesystem.h](#filesystemh)
  - [filesystem.c](#filesystemc)
  - [cli.c](#clic)
  - [main.c](#mainc)
- [Output](#output)


## Overview
This project focuses on implementing a simple filesystem for the Raspberry Pi Pico's onboard flash memory, where each flash block is treated as an independent file. The filesystem supports essential operations such as opening, reading, writing, seeking, and closing files, among many others, all while ensuring data integrity and safe access to flash memory. A command-line interface is also provided, allowing users to interact with the filesystem directly through terminal commands.

## Getting Started
To get a copy of the project up and running on your local machine, follow these instructions.

## Essentials
* Raspberry Pi Pico SDK installed and configured
* CMake 
* Make 
* USB connection to the Pico (For uploading .uf2 file)
* A serial terminal program to interact with the Pico’s CLI (e.g Tera Term)

## Initialising Project Environment
### Cloning the pico SDK
~~~bash
git clone -b master https://github.com/raspberrypi/pico-sdk.git
cd pico-sdk
git submodule update --init
~~~
Then set the environment variable so CMake can find it:
~~~bash
export PICO_SDK_PATH=/path/to/pico-sdk
~~~
Replace /path/to/pico-sdk with the actual path where you cloned it.

### Cloning and building the project
Clone the repository:
~~~bash
    git clone https://gitlab.uwe.ac.uk/q2-alhendi/cap_fs.git
~~~

To build and compile this project follow these steps:
~~~bash
    cd cap_fs # Navigate into project directory
    mkdir build  # Create a build directory     
    cd build # navigate into build directory
    cmake .. # Generate build files 
    make # Compile project
~~~
### Running the Project
To run the project, follow these steps in order:
1. Hold the BOOTSEL button on the Raspberry Pi Pico and connect it to your computer via USB.
2. Open the build folder where the compiled .uf2 file is located.
3. Drag and drop the .uf2 file into the Pico's folder (which appears automatically).
4. Open Tera Term, select Serial, and choose the connected Pico device.
5. Use the terminal to enter the filesystem commands.

### File Structure
**Hierarchical representation**
```bash
├── cap_fs/
    ├── CMakeLists.txt 
    ├── pico_sdk_import.cmake   
    ├── main.c  
    ├── filesystem.c
    ├── filesystem.h       
    ├── cli.c   
    ├── cli.h      
    ├── custom_fgets.c   
    ├── custom_fgets.h  
    ├── flash_ops.c        
    └── flash_ops.h          
```
## Project Elements
* Simple filesystem where each flash memory block represents an individual file
* Numerous filesystem operations
* Command-line interface support
* Bounds Checking
* Handling interrupts safely
* Error handling where appropriate

## Implementation details
**filesystem.h**:

This is the header file for **filesystem.c** file.

**Snippet 1**:
~~~c
#define MAX_FILES 10 
#define FILE_CONTENT_SIZE 1024
~~~
`MAX_FILES` defines the maximum number of files that the filesystem can support which is 10.

`FILES_CONTENT_SIZE` sets the maximum size of a file's content to 1024 bytes (1 KB).

**Snippet 2**:
~~~c
typedef struct {
    char filename[256]; 
    uint32_t size; 
    bool in_use;
    bool is_open;
} FileEntry;
~~~
Ths `FileEntry` structure defines the metadata associated with each file in the filesystem. It includes the file's name, its current size in bytes, a flag indicating whether the slot is actively used, and another flag to track whether the file is currently open. This structure is used to populate the file table, allowing the system to manage up to `MAX_FILES` at a time, with each entry representing a unique file's status and basic information

**Snippet 3**:
~~~c
extern FileEntry file_table[MAX_FILES]; 
extern char file_contents[MAX_FILES][FILE_CONTENT_SIZE];
~~~
The `file_table` array holds metadata for each file, with one `FileEntry` per file, allowing the system to manage up to `MAX_FILES` at the same time.

`file_contents` array stores the actual content of each file in a fixed-size buffer, with each row representing a separate file's data and limited to `FILE_CONTENT_SIZE` bytes.

**Snippet 4**:
~~~c
typedef struct {
    FileEntry *entry; 
    uint32_t position; 
} FS_FILE;
~~~
This snippet demonstrates the `FS_FILE` structure which represents an open file handle in the filesystem, allowing operations to be performed on a specific file. It contains a pointer to the corresponding `FileEntry` in the file table, which provides access to the file’s metadata, and a position field that tracks the current read/write location within the file content.

**Snippet 5**:
~~~c
FS_FILE* fs_open(const char* path, const char* mode);
void fs_close(FS_FILE* file);
void fs_list_files();
void fs_wipe();
int fs_read(FS_FILE* file, void* buffer, int size);
int fs_write(FS_FILE* file, const void* buffer, int size);
int fs_seek(FS_FILE* file, long offset, int whence);
int fs_delete(const char* path);
int fs_append(FS_FILE* file, const void* buffer, int size);
int fs_clear(FS_FILE* file);
int fs_help();
int fs_rename(const char* old_path, const char* new_path);
~~~
This is the declaration of all functions available.

**filesystem.c**:

This file is where all functions are implemented.

**Snippet 1**:
~~~c
 FS_FILE* fs_open(const char* path, const char* mode) {
    if (!path || !mode) return NULL;

    for (int i = 0; i < MAX_FILES; i++) {
        if (file_table[i].in_use && strcmp(file_table[i].filename, path) == 0) {
            if (mode[0] == 'c') {
                return NULL;
            }

            file_table[i].is_open = true;
            FS_FILE *file = (FS_FILE*) malloc(sizeof(FS_FILE));
            file->entry = &file_table[i];

            if (mode[0] == 'r') {
                file->position = 0;
            } else if (mode[0] == 'a') {
                file->position = file_table[i].size; 
            } else {
                file->position = 0;
            }

            return file;
        }
    }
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
~~~
The snippet demonstartes the `fs_open` function that is responsible for opening an existing file or creating a new one, depending on the specified mode. It begins by checking whether a file with the given path already exists in the `file_table`. If the file is found and the mode is 'c' (create), the function returns NULL to prevent overwriting an existing file. Otherwise, it sets the file as open and allocates a new `FS_FILE` structure, pointing to the file's metadata and setting the initial position. In 'r' (read) mode, the position is reset to the start of the file; in 'a' (append) mode, the position is set to the end of the file for writing new data. If the file does not already exist and the mode is 'c', a file is created if there is available slot.

**Snippet 2**:
~~~c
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
    ((char*)buffer)[to_read] = '\0';  

    printf("\nRead %d bytes from '%s'. New position: %d\n", to_read, file->entry->filename, file->position);
    return to_read;
}
~~~
`fs_read` function handles reading data from an open file. It begins by validating the input parameters, if the file handle, file entry, or buffer is NULL, it returns -1 to indicate an error.
If there’s nothing left to read (i.e., the end of the file has been reached), the function prints a message and returns 0. Otherwise, it calls `flash_read_safe` from **flash_ops.c** to read data from flash into the provided buffer. The file’s internal position pointer is updated. Finally, it prints a status message and returns the number of bytes successfully read.

**Snippet 3**:
~~~c
 int fs_write(FS_FILE* file, const void* buffer, int size) {

    uint32_t offset = FLASH_TARGET_OFFSET + (file->entry - file_table) * FLASH_SECTOR_SIZE;

    printf("\n Writing to file '%s' at position %d\n", file->entry->filename, file->position);

    flash_erase_safe(offset);
    flash_write_safe(offset, (const uint8_t*)buffer, size);

    file->entry->size = size;
    return size;
}
~~~
This snippet shows how the `fs_write` function works. The function writes data from a given buffer to the file's corresponding flash memory block. . A status message is printed to show which file is being written to and at what position. Before writing, it calls `flash_erase_safe` to clear the sector, then writes the data to flash using `flash_write_safe`(from flash_ops.c).  Finally, it updates the file's size field in its metadata and returns the number of bytes written.

**Snippet 4**:
~~~c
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
    file->position = new_position;  
    printf("\n Seek successful. New position: %ld\n", file->position);
    return 0;
}
~~~
Another function is the `fs_seek`, which changes the current position within an open file, allowing future read or write operations to start from a specific location. The switch statement defines 3 ways in seeking the file: `SEEK_SET` Sets the position relative to the beginning of the file, `SEEK_CUR` Moves the position relative to the current position, and `SEEK_END` moves the position relative to the end of the file. If the position is out of bounds an error message is displayed.

**Snippet 5**:
~~~c
 void fs_close(FS_FILE* file) {
    if (file) {
        printf("\nClosing file: %s\n", file->entry->filename);
        file->entry->is_open = false; 
        free(file);  
    }
}
~~~
`fs_close` is responsible for closing the file by marking `is_open` flag as false.

**Snippet 6**:
~~~c
 void fs_list_files() {
    printf("\nStored Files:\n");
    int found = 0;

    for (int i = 0; i < MAX_FILES; i++) {
        if (file_table[i].in_use) { 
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
~~~
Listing the files is the job of the `fs_list_files` function. This function loops through the allocated files and displays all files stored along with the size and condition (closed or open). If no file is found a message is displayed.

**Snippet 7**:
~~~c 
int fs_delete(const char* path) {
    for (int i = 0; i < MAX_FILES; i++) {
        if (file_table[i].in_use && strcmp(file_table[i].filename, path) == 0) {
            file_table[i].in_use = false;
            file_table[i].size = 0;
            memset(file_contents[i], 0, 1024);  
            printf("\nFile '%s' deleted successfully.\n", path);
            return 0;
        }
    }
    return -1;  
}
~~~
The `fs_delete` function removes the file completely by looping through `file_table` and clearing it using `memset`.

**Snippet 8**:
~~~c
void fs_wipe(){
    printf("\nWiping all files from the filesystem...\n");

    for (int i = 0; i < MAX_FILES; i++) {
        file_table[i].in_use = false;  
        file_table[i].size = 0;
        file_table[i].is_open = false;
        memset(file_table[i].filename, 0, sizeof(file_table[i].filename)); // Clear name
        memset(file_contents[i], 0, sizeof(file_contents[i]));  
        open_files[i] = NULL;  
    }

    printf("\nAll files have been wiped successfully!\n");
}
~~~
This `fs_wipe` function is similar to `fs_delete`, however, instead of deleting a single file it deletes all the files stored.

**Snippet 9**:
~~~c
int fs_append(FS_FILE* file, const void* buffer, int size) {
    if (!file || !file->entry || !buffer || size <= 0) {
        printf("\nError: Invalid parameters for append.\n");
        return -1;
    }

    int new_size = file->entry->size + size;
    if (new_size > MAX_FILE_CONTENT_SIZE) { 
        printf("\nError: Cannot append. File size limit exceeded.\n");
        return -1;
    }

    char temp_buffer[MAX_FILE_CONTENT_SIZE];
    memset(temp_buffer, 0, MAX_FILE_CONTENT_SIZE);

    uint32_t base_offset = FLASH_TARGET_OFFSET + (file->entry - file_table) * FLASH_SECTOR_SIZE;
    if (file->entry->size > 0) {
        flash_read_safe(base_offset, (uint8_t*)temp_buffer, file->entry->size);
    }

    memcpy(temp_buffer + file->entry->size, buffer, size);

    flash_erase_safe(base_offset);
    flash_write_safe(base_offset, (uint8_t*)temp_buffer, new_size);

    memcpy(file_contents[file->entry - file_table], temp_buffer, new_size);

    file->entry->size = new_size;
    file->position = new_size;  

    printf("\n📝 Appended to file '%s'. New size: %d bytes\n", file->entry->filename, new_size);
    return size;
}
~~~
The above snippet how the `fs_append` function works. It allows users to add new content to the end of an existing file without overwriting its current data. It starts by validating that the file handle and input data are valid and that the resulting file size will not exceed the defined limit `MAX_FILE_CONTENT_SIZE`. If the check fails, the function exits with an error. It then prepares a temporary buffer large enough to hold both the existing content and the new data. If the file already contains data, it reads it from flash memory into the temporary buffer. The new data is appended to this buffer, after which the corresponding flash sector is erased and the updated content is written back using `flash_write_safe` which is called from **flash_ops.c** and a confirmation message is printed.

**Snippet 10**:
~~~c
int fs_clear(FS_FILE* file) {
    uint32_t offset = FLASH_TARGET_OFFSET + (file->entry - file_table) * FLASH_SECTOR_SIZE;
    flash_erase_safe(offset);

    file->entry->size = 0;  
    file->position = 0;      

    memset(file_contents[file->entry - file_table], 0, FILE_CONTENT_SIZE);

    printf("\nFile '%s' has been cleared. Content erased, but file remains.\n", file->entry->filename);
    return 0;
}
~~~
This `fs_clear` function works by erasing the contents of the file but keeping it stored, unlike `fs_delete` which removes the whole file from storage. It does the clearing using `flash_erase_safe` which is called froom **flash_ops.c**, then printing a confirmation message.

**Snippet 11**:
~~~c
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
~~~
`fs_help` basically prints all available commands so the user can refer to it if any guidance is needed on what commands are available and the correct formatting.

**Snippet 12**:
~~~c
int fs_rename(const char* old_path, const char* new_path) {
    if (!old_path || !new_path) return -1;

    for (int i = 0; i < MAX_FILES; i++) {
        if (file_table[i].in_use && strcmp(file_table[i].filename, old_path) == 0) {
            for (int j = 0; j < MAX_FILES; j++) {
                if (file_table[j].in_use && strcmp(file_table[j].filename, new_path) == 0) {
                    printf("\nError: '%s' already exists.\n", new_path);
                    return -1;
                }
            }
            strncpy(file_table[i].filename, new_path, sizeof(file_table[i].filename) - 1);
            file_table[i].filename[sizeof(file_table[i].filename) - 1] = '\0';
            printf("\nFile renamed from '%s' to '%s'.\n", old_path, new_path);
            return 0;
        }
    }
    printf("\nError: File '%s' not found.\n", old_path);
    return -1;
}
~~~
Finally, the last function implemented in **filesystem.c** is `fs_rename`. It allows a file to have it name changed within the filesystem. It first validates the input strings and searches for an active file that matches the `old_path`. If found, it checks whether a file with the `new_path` already exists to avoid filename collisions. If no conflict exists, it updates the filename field of the matched file entry using `strncpy`, making sure the new name is safely null-terminated. A success message is printed showing the change. If the old file is not found or the new name is already taken, the function prints an appropriate error message.

**cli.c**:

This file is responsible for handling user input which is captured by `custom_fgets` and executes the corresponding flash memory command. It parses the input, identifies the command, and triggers the appropriate function. The `execute_command function` handles all possible commands entered by the user via the terminal. Each command is matched using string comparison `strncmp` and its arguments are extracted using functions like `sscanf` or `strtok`.

**Snippet from cli.c**:
~~~c
void execute_command(const char *command) {
    char filename[256], data[256];
    int size, offset, whence;
    FS_FILE *file;

    if (strncmp(command, "Create_File", 11) == 0) {
        sscanf(command, "Create_File %s", filename);

        file = fs_open(filename, "c");  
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
~~~
This section of the `execute_command` function handles the creation of a new file. When the command starts with `Create_File`, it extracts the filename using `sscanf` and attempts to create a new file by calling `fs_open` in "c" (create) mode. If the file is successfully created, it stores the returned file handle in the `open_files` array for later access and confirms the creation with a message. If the file already exists, an error message is displayed instead.

All other commands are handled similarly within the `execute_command` function, each with its own parsing logic and associated filesystem operation. The function also includes comprehensive error handling to cover various edge cases such as attempting to operate on a non-existent or closed file, trying to close a file that’s already closed,entering an invalid or unsupported command, and more. These safeguards ensure that the system responds predictably and helps prevent unintended behavior during command execution. These will be demonstrated in the testing/output section below.

**main.c**:

**Snippet**:
~~~c
int main() {
    stdio_init_all(); 
    gpio_init(LED_PIN);
    gpio_set_dir(LED_PIN, GPIO_OUT);
    
    char command[MAX_COMMAND_LENGTH];

    while (!stdio_usb_connected()) {
        sleep_ms(100);
    }
~~~

This file intialises the system and runs an infinite CLI loop which prompts for commands and reads input via **custom_fgets** and delegates to `execute_command`. `stdio_init_all` sets up USB serial communication and `stdio_usb_connected` waits for a terminal connection.

### Output
The image below shows the successful execution of the functions `fs_open`, `fs_write`, `fs_read`, `fs_seek`, and `fs_append`. It also demonstartes how an error is displayed when choosing a wrong `whence` in `fs_seek`.

![alt text](image-1.png)

The image below shows the sucessful execution of the functions `fs_rename`, `fs_delete` and `fs_list_files`. Correct error handling is also shown when trying to write to a deleted/non-existent file. 

![alt text](image-4.png)

The output below demonstrates the successful execution of the `fs_clear` function.

![alt text](image-5.png)

The image below confirms the success of the functions `fs_close` and `fs_wipe`.

![alt text](image-6.png)

The image below shows the successful execution of the command `Open_File` which triggers the function `fs_open`, it also shows how a running any operation on a closed file would not work, it needs to be open.

![alt text](image-7.png)

The image below shows the success of the `fs_help` function.

![alt text](image-8.png)

The image below shows the successful handling of closing a file that is already closed, and opening a file that is already open.

![alt text](image-10.png)

The output below demonstrates successful error handling when attempting to rename a file to a name that already exists, as well as when trying to rename a file that does not exist at all.

![alt text](image-11.png)

The image below shows the successful error handling when listing files while there are not any.

![alt text](image-12.png)
















