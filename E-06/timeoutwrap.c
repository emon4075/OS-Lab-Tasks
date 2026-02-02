#define _POSIX_C_SOURCE 200809L
#include <signal.h> // For sigaction, kill, SIGALRM, SIGKILL
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>   // For fork, execvp, alarm
#include <sys/wait.h> // For waitpid
#include <errno.h>

// Global flag to track if the alarm went off
volatile sig_atomic_t timed_out = 0;

// This function runs auto when the OS sends SIGALRM
void handle_alarm(int sig)
{
    timed_out = 1; // Just set the flag and return
}

// Function to handle error messages
void die(const char *code, const char *msg)
{
    fprintf(stderr, "ERROR: %s: %s\n", code, msg);
    exit(1);
}

int main(int argc, char *argv[])
{
    char *cmd = NULL;
    char *args_str = NULL;
    int seconds = 0;

    // Extract the arguments
    for (int i = 1; i < argc; i++)
    {
        if (strcmp(argv[i], "--cmd") == 0 && (i + 1) < argc)
        {
            cmd = argv[++i];
        }
        else if (strcmp(argv[i], "--args") == 0 && (i + 1) < argc)
        {
            args_str = argv[++i];
        }
        else if (strcmp(argv[i], "--seconds") == 0 && (i + 1) < argc)
        {
            seconds = atoi(argv[++i]);
        }
    }

    if (!cmd)
    {
        die("E_USAGE", "missing --cmd");
    }
    if (seconds < 1 || seconds > 60)
    {
        die("E_RANGE", "seconds must be 1..60");
    }

    // Extract the exec arguments
    char *exec_args[100];
    int arg_count = 0;
    exec_args[arg_count++] = cmd;

    if (args_str)
    {
        char *token = strtok(args_str, ",");
        while (token)
        {
            exec_args[arg_count++] = token;
            token = strtok(NULL, ",");
        }
    }
    exec_args[arg_count] = NULL;

    // If SIGALRM happens, run handle_alarm()
    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = handle_alarm;

    sigaction(SIGALRM, &sa, NULL);

    // Fork and Run
    pid_t pid = fork();

    if (pid < 0)
    {
        die("E_FORK", strerror(errno));
    }

    if (pid == 0)
    {
        // Run the command
        execvp(cmd, exec_args);
        // If execvp fails, then exit
        exit(127);
    }

    // Set the timer
    alarm(seconds);

    // Wait for the child
    int status;
    pid_t w = waitpid(pid, &status, 0);

    // C. Check results
    if (w == -1 && errno == EINTR)
    {
        // Check if it was time-out and alarm
        if (timed_out)
        {
            kill(pid, SIGKILL);    
            waitpid(pid, &status, 0);
            printf("OK: TIMEOUT KILLED\n");
            return 0;
        }
    }

    // Disable alarm
    alarm(0);

    if (WIFEXITED(status))
    {
        printf("OK: EXIT %d\n", WEXITSTATUS(status));
    }
    else if (WIFSIGNALED(status))
    {
        printf("OK: SIG %d\n", WTERMSIG(status));
    }

    return 0;
}