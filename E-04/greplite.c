#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

// Function to print standard error and then exit
void die(const char *code, const char *msg)
{
    fprintf(stderr, "ERROR: %s: %s\n", code, msg);
    exit(1);
}

// Function to remove the trailing newline character from a string
void strip_newline(char *line)
{
    size_t len = strlen(line);
    if (len > 0 && line[len - 1] == '\n')
    {
        line[len - 1] = '\0';
    }
}

int main(int argc, char *argv[])
{
    char *pattern = NULL;
    char *files_str = NULL;

    // Extract the arguments
    for (int i = 1; i < argc; i++)
    {
        if (strcmp(argv[i], "--pattern") == 0 && (i + 1) < argc)
        {
            pattern = argv[++i];
        }
        else if (strcmp(argv[i], "--files") == 0 && (i + 1) < argc)
        {
            files_str = argv[++i];
        }
    }

    // Validation
    if (!pattern)
    {
        die("E_USAGE", "missing --pattern");
    }
    if (!files_str)
    {
        die("E_USAGE", "missing --files");
    }

    // Reject empty patterns
    if (strlen(pattern) == 0)
    {
        die("E_EMPTY_PATTERN", "pattern must be non-empty");
    }

    // Process File List
    // The input is "file1.txt,file2.txt". We need to split this string.
    // strtok modifies the string, so we work on a copy.
    char *files_copy = strdup(files_str);
    if (!files_copy)
    {
        die("E_MEM", "strdup failed");
    }

    int total_matches = 0;
    int files_processed = 0;

    // strtok gets the first token (filename) before the comma
    char *filename = strtok(files_copy, ",");

    // Loop through each file in the list
    while (filename != NULL)
    {
        // Skip empty tokens (e.g., "a.txt,,b.txt")
        if (strlen(filename) == 0)
        {
            filename = strtok(NULL, ",");
            continue;
        }

        files_processed++;

        FILE *fp = fopen(filename, "r");
        if (!fp)
        {
            die("E_OPEN", strerror(errno));
        }

        char buffer[2048]; // Buffer to hold one line of text
        int line_no = 0;

        // Read Line-by-Line
        // fgets reads until it hits a newline or buffer is full
        while (fgets(buffer, sizeof(buffer), fp))
        {
            line_no++;

            // Pattern Search
            // strstr returns a pointer if 'pattern' is found in 'buffer', else NULL.
            // This performs a "literal substring" match.
            if (strstr(buffer, pattern) != NULL)
            {
                // Prepare line for printing (remove \n)
                strip_newline(buffer);

                // Output: MATCH <file>:<line_no>:<line>
                printf("MATCH %s:%d:%s\n", filename, line_no, buffer);
                total_matches++;
            }
        }

        if (ferror(fp))
        {
            die("E_READ", "error reading file");
        }

        fclose(fp);

        // Get the next filename from the list
        filename = strtok(NULL, ",");
    }

    free(files_copy);

    // Final Summary Output
    // "OK: MATCHES <k> FILES <n>" [cite: 179]
    printf("OK: MATCHES %d FILES %d\n", total_matches, files_processed);

    return 0;
}