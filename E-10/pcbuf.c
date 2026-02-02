#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <semaphore.h>
#include <errno.h>

// Shared Resources
typedef struct
{
    int *buffer;
    int capacity;
    int in;
    int out;

    int total_items;
    int produced_count;
    int consumed_count;

    sem_t sem_empty;
    sem_t sem_full;
    pthread_mutex_t mutex; // Protects the indexes/counts
} SharedData;

SharedData shared;

// Function to handle errors
void die(const char *code, const char *msg)
{
    fprintf(stderr, "ERROR: %s: %s\n", code, msg);
    exit(1);
}

// Producer
void *producer(void *arg)
{
    while (1)
    {
        // Wait for an empty slot
        sem_wait(&shared.sem_empty);

        // Lock the belt
        pthread_mutex_lock(&shared.mutex);

        // EXIT CHECK
        if (shared.produced_count >= shared.total_items)
        {
            pthread_mutex_unlock(&shared.mutex);
            sem_post(&shared.sem_empty); 
            break;
        }

        int item = shared.produced_count + 1;
        shared.buffer[shared.in] = item;
        shared.in = (shared.in + 1) % shared.capacity;
        shared.produced_count++;

        if (shared.produced_count == shared.total_items)
        {
            sem_post(&shared.sem_empty);
        }

        // Unlock
        pthread_mutex_unlock(&shared.mutex);

        // Signal that a new plate is ready
        sem_post(&shared.sem_full);
    }
    return NULL;
}

// Consumer
void *consumer(void *arg)
{
    long long *my_sum = malloc(sizeof(long long));
    *my_sum = 0;

    while (1)
    {
        // Wait for a full plate
        sem_wait(&shared.sem_full);

        // Lock the belt
        pthread_mutex_lock(&shared.mutex);

        // EXIT CHECK
        if (shared.consumed_count >= shared.total_items)
        {
            pthread_mutex_unlock(&shared.mutex);
            sem_post(&shared.sem_full);
            break;
        }

        // WORK
        int item = shared.buffer[shared.out];
        shared.out = (shared.out + 1) % shared.capacity;
        shared.consumed_count++;
        
        if (shared.consumed_count == shared.total_items)
        {
            sem_post(&shared.sem_full);
        }

        // Unlock
        pthread_mutex_unlock(&shared.mutex);

        // Signal that a slot is now empty
        sem_post(&shared.sem_empty);

        // Process the item (Local work)
        *my_sum += item;
    }
    return my_sum;
}

int main(int argc, char *argv[])
{
    int buf_size = 0, producers = 0, consumers = 0, items = 0;

    // Extract the arguments
    for (int i = 1; i < argc; i++)
    {
        if (strcmp(argv[i], "--buf") == 0)
        {
            buf_size = atoi(argv[++i]);
        }
        else if (strcmp(argv[i], "--producers") == 0)
        {
            producers = atoi(argv[++i]);
        }
        else if (strcmp(argv[i], "--consumers") == 0)
        {
            consumers = atoi(argv[++i]);
        }
        else if (strcmp(argv[i], "--items") == 0)
        {
            items = atoi(argv[++i]);
        }
    }

    if (buf_size < 1 || buf_size > 1024)
    {
        die("E_RANGE", "buf must be in 1..1024");
    }
    if (producers < 1 || consumers < 1 || items < 1)
    {
        die("E_RANGE", "invalid counts");
    }

    shared.buffer = malloc(sizeof(int) * buf_size);
    shared.capacity = buf_size;
    shared.total_items = items;
    shared.produced_count = 0;
    shared.consumed_count = 0;
    shared.in = 0;
    shared.out = 0;

    pthread_mutex_init(&shared.mutex, NULL);
    sem_init(&shared.sem_empty, 0, buf_size);
    sem_init(&shared.sem_full, 0, 0);

    // Spawn Threads
    pthread_t p_threads[16], c_threads[16];

    for (int i = 0; i < producers; i++)
    {
        pthread_create(&p_threads[i], NULL, producer, NULL);
    }
    for (int i = 0; i < consumers; i++)
    {
        pthread_create(&c_threads[i], NULL, consumer, NULL);
    }
    // Join Producers
    for (int i = 0; i < producers; i++)
    {
        pthread_join(p_threads[i], NULL);
    }

    // Join Consumers and Aggregate Sums
    long long total_sum = 0;
    for (int i = 0; i < consumers; i++)
    {
        void *ret;
        pthread_join(c_threads[i], &ret);
        total_sum += *(long long *)ret;
        free(ret);
    }

    // Sanity Check
    if (shared.consumed_count != items)
    {
        die("E_INVARIANT", "consumed count mismatch");
    }

    printf("OK: PRODUCED %d\n", shared.produced_count);
    printf("OK: CONSUMED %d\n", shared.consumed_count);
    printf("OK: SUM %lld\n", total_sum);

    free(shared.buffer);
    sem_destroy(&shared.sem_empty);
    sem_destroy(&shared.sem_full);
    pthread_mutex_destroy(&shared.mutex);

    return 0;
}