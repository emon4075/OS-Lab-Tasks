#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>   // For opendir, readdir, closedir
#include <sys/stat.h> // For lstat, struct stat, S_ISDIR, etc.
#include <errno.h>

// Struct to hold data in memory for sorting
typedef struct
{
    char name[256]; // Max filename length in Linux is usually 255
    long size;
    char type; // 'F', 'D', 'L', or 'O'
} FileEntry;

// Function to print standard error and then exit
void die(const char *code, const char *msg)
{
    fprintf(stderr, "ERROR: %s: %s\n", code, msg);
    exit(1);
}

// Compare by Name (Alphabetical)
int compare_name(const void *a, const void *b)
{
    const FileEntry *fa = (const FileEntry *)a;
    const FileEntry *fb = (const FileEntry *)b;
    return strcmp(fa->name, fb->name);
}

// Compare by Size (Ascending), tie-break with Name
int compare_size(const void *a, const void *b)
{
    const FileEntry *fa = (const FileEntry *)a;
    const FileEntry *fb = (const FileEntry *)b;

    if (fa->size < fb->size)
    {
        return -1;
    }
    if (fa->size > fb->size)
    {
        return 1;
    }
    return strcmp(fa->name, fb->name); // Tie-breaker
}

int main(int argc, char *argv[])
{
    char *path = NULL;
    int sort_by_size = 0; // 0 = Name (Default), 1 = Size

    // Extract arguments
    for (int i = 1; i < argc; i++)
    {
        if (strcmp(argv[i], "--path") == 0 && (i + 1) < argc)
        {
            path = argv[++i];
        }
        else if (strcmp(argv[i], "--sort") == 0 && (i + 1) < argc)
        {
            if (strcmp(argv[i + 1], "size") == 0)
            {
                sort_by_size = 1;
            }
            else if (strcmp(argv[i + 1], "name") == 0)
            {
                sort_by_size = 0;
            }
            i++;
        }
    }

    if (!path)
    {
        die("E_USAGE", "missing --path");
    }

    // Open Directory
    DIR *d = opendir(path);
    if (!d)
    {
        if (errno == ENOTDIR)
        {
            die("E_NOTDIR", "path is not a directory");
        }
        die("E_OPEN_DIR", strerror(errno));
    }

    // Read Entries into Memory
    int capacity = 100;
    int count = 0;
    FileEntry *entries = malloc(sizeof(FileEntry) * capacity); // Dynamic memory allocation using malloc

    struct dirent *dir;
    while ((dir = readdir(d)) != NULL)
    {
        // Skip "." and ".."
        if (strcmp(dir->d_name, ".") == 0 || strcmp(dir->d_name, "..") == 0)
        {
            continue;
        }

        // Resize if full
        if (count >= capacity)
        {
            capacity *= 2;
            entries = realloc(entries, sizeof(FileEntry) * capacity);
        }

        // Copy Name
        strncpy(entries[count].name, dir->d_name, 255);
        entries[count].name[255] = '\0'; // Safety null-terminator

        // Get Metadata (lstat)
        // Need full path: "folder/file.txt"
        char full_path[1024];
        snprintf(full_path, sizeof(full_path), "%s/%s", path, dir->d_name);

        struct stat sb;
        if (lstat(full_path, &sb) == -1)
        {
            // If we can't stat it, we usually skip or die. Lab says exit on error.
            die("E_STAT", strerror(errno));
        }

        entries[count].size = sb.st_size;

        // Determine Type
        if (S_ISREG(sb.st_mode))
        {
            entries[count].type = 'F'; // Regular File
        }
        else if (S_ISDIR(sb.st_mode))
        {
            entries[count].type = 'D'; // Directory
        }
        else if (S_ISLNK(sb.st_mode))
        {
            entries[count].type = 'L'; // Symbolic Link
        }
        else
        {
            entries[count].type = 'O'; // Other (Socket, Pipe, etc)
        }
        count++;
    }
    closedir(d);

    // Sort the Entries
    if (sort_by_size)
    {
        qsort(entries, count, sizeof(FileEntry), compare_size);
    }
    else
    {
        qsort(entries, count, sizeof(FileEntry), compare_name);
    }

    // Print Output and Calculate Summary
    int total_f = 0, total_d = 0, total_l = 0, total_o = 0;

    for (int i = 0; i < count; i++)
    {
        // Output Format: ENTRY <type> <size> <name>
        printf("ENTRY %c %ld %s\n",
               entries[i].type,
               entries[i].size,
               entries[i].name);

        // Update Summary Counts
        if (entries[i].type == 'F')
        {
            total_f++;
        }
        else if (entries[i].type == 'D')
        {
            total_d++;
        }
        else if (entries[i].type == 'L')
        {
            total_l++;
        }
        else
        {
            total_o++;
        }
    }

    // Summary Line
    printf("OK: TOTAL %d FILES %d DIRS %d LINKS %d OTHER %d\n",
           count, total_f, total_d, total_l, total_o);

    free(entries);
    return 0;
}