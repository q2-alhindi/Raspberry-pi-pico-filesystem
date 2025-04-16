#ifndef FILESYSTEM_H
#define FILESYSTEM_H

#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>

#define MAX_FILES 10  // Maximum number of files in the filesystem
#define FILE_CONTENT_SIZE 1024

// File entry structure
typedef struct {
    char filename[256]; 
    uint32_t size; 
    bool in_use;
    bool is_open; // Track if the file is currently open
} FileEntry;


extern FileEntry file_table[MAX_FILES];  // Declare file_table for use in other files
extern char file_contents[MAX_FILES][FILE_CONTENT_SIZE];

// File handle structure
typedef struct {
    FileEntry *entry;   // Pointer to the file entry in the file system
    uint32_t position;  // Current position in the file
} FS_FILE;

//Declaring functions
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

#endif // FILESYSTEM_H