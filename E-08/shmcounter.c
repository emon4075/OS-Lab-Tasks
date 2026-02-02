#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>     // For O_CREAT, O_RDWR
#include <sys/mman.h>  // For shm_open, mmap
#include <semaphore.h> // For sem_open
#include <sys/wait.h>
#include <errno.h>
#include <stdint.h> // For int64_t

// Function to print errors
void die(const char *code, const char *msg)
{
    fprintf(stderr, "ERROR: %s: %s\n", code, msg);
    exit(1);
}

int main(int argc, char *argv[])
{
    int procs = 0, iters = 0;
    char *name = NULL;

    // Extract the arguments
    for (int i = 1; i < argc; i++)
    {
        if (strcmp(argv[i], "--procs") == 0 && (i + 1) < argc)
        {
            procs = atoi(argv[++i]);
        }
        else if (strcmp(argv[i], "--iters") == 0 && (i + 1) < argc)
        {
            iters = atoi(argv[++i]);
        }
        else if (strcmp(argv[i], "--name") == 0 && (i + 1) < argc)
        {
            name = argv[++i];
        }
    }

    // Validate Inputs per spec
    if (procs < 2 || procs > 16)
    {
        die("E_RANGE", "procs must be in 2..16");
    }
    if (iters < 1 || iters > 100000)
    {
        die("E_RANGE", "iters must be in 1..100000");
    }
    if (!name)
    {
        die("E_USAGE", "missing --name");
    }

    // Construct names
    char shm_name[64];
    char sem_name[64];
    snprintf(shm_name, sizeof(shm_name), "/shm_%s", name);
    snprintf(sem_name, sizeof(sem_name), "/sem_%s", name);

    // Create Shared Memory
    int fd = shm_open(shm_name, O_CREAT | O_RDWR, 0666);
    if (fd == -1)
    {
        die("E_SHM", strerror(errno));
    }

    // Set the size
    if (ftruncate(fd, sizeof(int64_t)) == -1)
    {
        die("E_SHM", strerror(errno));
    }

    // Map it into memory
    int64_t *counter_ptr = mmap(NULL, sizeof(int64_t),
                                PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (counter_ptr == MAP_FAILED)
    {
        die("E_MMAP", strerror(errno));
    }

    // Initialize counter to 0
    *counter_ptr = 0;

    // Create Semaphore
    sem_t *sem = sem_open(sem_name, O_CREAT, 0666, 1);
    if (sem == SEM_FAILED)
    {
        die("E_SEM", strerror(errno));
    }

    // The fork loop
    for (int i = 0; i < procs; i++)
    {
        pid_t pid = fork();
        if (pid < 0)
        {
            die("E_FORK", strerror(errno));
        }
        if (pid == 0)
        {
            // Each child increments 'iters' times
            for (int j = 0; j < iters; j++)
            {
                sem_wait(sem);
                (*counter_ptr)++;
                sem_post(sem);
            }
            exit(0);
        }
    }

    // Parent
    for (int i = 0; i < procs; i++)
    {
        wait(NULL);
    }

    // Read Result & Cleanup 
    printf("OK: FINAL %ld\n", (long)*counter_ptr);

    // Unmap memory
    munmap(counter_ptr, sizeof(int64_t));
    close(fd);

    shm_unlink(shm_name);
    sem_unlink(sem_name);
    sem_close(sem);

    return 0;
}