#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h> // For pthreads
#include <errno.h>
#include <stdint.h> // For int64_t (long long)

// Global Variables
int64_t global_sum = 0;
pthread_mutex_t lock; // Lock for global_sum

// Structure
typedef struct
{
    int id;
    int start;
    int end;
} ThreadArgs;

// Helper Function for errors
void die(const char *code, const char *msg)
{
    fprintf(stderr, "ERROR: %s: %s\n", code, msg);
    exit(1);
}

// Each thread runs
void *worker(void *arg)
{
    ThreadArgs *data = (ThreadArgs *)arg;
    int64_t local_sum = 0;

    // Sum numbers from start to end
    for (int i = data->start; i <= data->end; i++)
    {
        local_sum += i;
    }

    pthread_mutex_lock(&lock); // Lock
    global_sum += local_sum;
    pthread_mutex_unlock(&lock); // Unlock

    return NULL;
}

int main(int argc, char *argv[])
{
    int num_threads = 0;
    int N = 0;

    // Extract the arguments
    for (int i = 1; i < argc; i++)
    {
        if (strcmp(argv[i], "--threads") == 0 && (i + 1) < argc)
        {
            num_threads = atoi(argv[++i]);
        }
        else if (strcmp(argv[i], "--n") == 0 && (i + 1) < argc)
        {
            N = atoi(argv[++i]);
        }
    }

    if (num_threads < 1 || num_threads > 32)
    {
        die("E_RANGE", "threads must be in 1..32");
    }
    if (N < 1 || N > 1000000)
    {
        die("E_RANGE", "n must be in 1..1000000");
    }

    // Initialize the Mutex
    if (pthread_mutex_init(&lock, NULL) != 0)
    {
        die("E_MUTEX", "init failed");
    }

    // Create Threads
    pthread_t threads[32]; // Array to hold thread IDs
    ThreadArgs args[32];   // Array to hold arguments for each thread

    // Calculate work partition if N=100, T=4. Chunk size = 25.
    int chunk_size = N / num_threads;
    int remainder = N % num_threads;
    int current_start = 1;

    for (int i = 0; i < num_threads; i++)
    {
        args[i].id = i;
        args[i].start = current_start;

        // Distribute the remainder (if 101 items and 4 threads, one gets 26)
        int extra = (i < remainder) ? 1 : 0;
        args[i].end = current_start + chunk_size + extra - 1;

        current_start = args[i].end + 1;

        // Create the thread
        // pthread_create(&id, attributes, function, argument)
        if (pthread_create(&threads[i], NULL, worker, &args[i]) != 0)
        {
            die("E_THREAD", "create failed");
        }
    }

    // Join Threads
    for (int i = 0; i < num_threads; i++)
    {
        pthread_join(threads[i], NULL);
    }

    // Output Result
    printf("OK: SUM %ld\n", (long)global_sum);
    pthread_mutex_destroy(&lock);

    return 0;
}