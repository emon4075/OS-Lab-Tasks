#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h> // For open, close, read, write
#include <fcntl.h>  // For O_RDONLY, O_CREAT, etc.
#include <errno.h>  // For checking error causes
#include <stdint.h> // For uint32_t

#define DEFAULT_BUF_SIZE 4096

// Function to print standard error and then exit
void print_error(const char *code, const char *msg)
{
    fprintf(stderr, "ERROR: %s: %s\n", code, msg);
    exit(1);
}

// Standard CRC32 table-less implementation for simplicity
// It is a hashing like algorithm to verify the src and dst file is identical by matching the same hash
uint32_t crc32_update(uint32_t crc, const unsigned char *buf, size_t len)
{
    crc = ~crc;
    for (size_t i = 0; i < len; i++)
    {
        crc ^= buf[i];
        for (int j = 0; j < 8; j++)
        {
            crc = (crc >> 1) ^ (0xEDB88320 & -(crc & 1));
        }
    }
    return ~crc;
}

int main(int argc, char *argv[])
{
    char *src_path = NULL;
    char *dst_path = NULL;
    int buf_size = DEFAULT_BUF_SIZE;
    int force_flag = 0;

    // Extract the arguments
    for (int i = 1; i < argc; i++)
    {
        if (strcmp(argv[i], "--src") == 0 && (i + 1) < argc)
        {
            src_path = argv[++i];
        }
        else if (strcmp(argv[i], "--dst") == 0 && (i + 1) < argc)
        {
            dst_path = argv[++i];
        }
        else if (strcmp(argv[i], "--buf") == 0 && (i + 1) < argc)
        {
            buf_size = atoi(argv[++i]);
        }
        else if (strcmp(argv[i], "--force") == 0)
        {
            force_flag = 1;
        }
    }

    // Validation
    if (!src_path || !dst_path)
    {
        print_error("E_USAGE", "missing --src or --dst");
    }
    if (buf_size < 1 || buf_size > 1048576) // 1 Byte to 1 Mega-Byte
    {
        print_error("E_RANGE", "buffer size out of range");
    }

    // Open Source File
    int src_fd;
    if (strcmp(src_path, "-") == 0)
    {
        src_fd = STDIN_FILENO; // Read from standard input (0)
    }
    else
    {
        // O_RDONLY: Open for reading only
        src_fd = open(src_path, O_RDONLY);
        if (src_fd < 0)
        {
            print_error("E_OPEN_SRC", strerror(errno));
        }
    }

    // Open Destination File
    int flags = O_WRONLY | O_CREAT; // Write only, create if missing

    if (force_flag)
    {
        flags |= O_TRUNC; // If force, truncate (wipe) the file
    }
    else
    {
        flags |= O_EXCL; // If NOT force, fail if file exists
    }

    // 0666 means read/write for everyone
    int dst_fd = open(dst_path, flags, 0666);
    if (dst_fd < 0)
    {
        if (errno == EEXIST)
        {
            print_error("E_EXISTS", "destination already exists (use --force)");
        }
        print_error("E_OPEN_DST", strerror(errno));
    }

    // The Copy Loop
    // Allocate the buffer dynamically using malloc
    unsigned char *buffer = malloc(buf_size);
    if (!buffer)
    {
        print_error("E_MEM", "malloc failed");
    }

    ssize_t bytes_read;
    uint32_t crc = 0;
    long total_bytes = 0;

    // Loop until read returns 0 (End of File)
    while ((bytes_read = read(src_fd, buffer, buf_size)) > 0)
    {
        // Update Stats
        crc = crc32_update(crc, buffer, bytes_read);
        total_bytes += bytes_read;

        // Write Handling (Handle Partial Writes)
        char *ptr = (char *)buffer;
        ssize_t remaining = bytes_read;

        while (remaining > 0)
        {
            ssize_t bytes_written = write(dst_fd, ptr, remaining);

            if (bytes_written < 0)
            {
                print_error("E_WRITE", strerror(errno));
            }
            remaining -= bytes_written;
            ptr += bytes_written;
        }
    }

    if (bytes_read < 0)
    {
        print_error("E_READ", strerror(errno));
    }

    // Cleanups
    free(buffer);
    close(src_fd);
    if (close(dst_fd) < 0)
    {
        print_error("E_CLOSE", strerror(errno));
    }

    printf("OK: COPIED %ld BYTES\n", total_bytes);
    printf("OK: CRC32 %08x\n", crc); // %08x prints 8-digit hex

    return 0;
}