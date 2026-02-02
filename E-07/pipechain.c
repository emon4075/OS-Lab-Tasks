#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <errno.h>

// Function to handle errors
void die(const char *code, const char *msg)
{
    fprintf(stderr, "ERROR: %s: %s\n", code, msg);
    exit(1);
}

// Function to extract comma-separated arguments into an exec-ready array
void parse_args(char *binary, char *arg_str, char **exec_args)
{
    int count = 0;
    exec_args[count++] = binary;

    if (arg_str)
    {
        char *token = strtok(arg_str, ",");
        while (token)
        {
            exec_args[count++] = token;
            token = strtok(NULL, ",");
        }
    }
    exec_args[count] = NULL;
}

int main(int argc, char *argv[])
{
    // Stage
    struct
    {
        char *bin;
        char *args;
        char *name;
        pid_t pid;
    } stages[3];

    stages[0].name = "producer";
    stages[1].name = "filter";
    stages[2].name = "consumer";
    stages[0].bin = stages[0].args = stages[1].bin = stages[1].args = stages[2].bin = stages[2].args = NULL; // Intialize with NULL

    // Extract the arguments
    for (int i = 1; i < argc; i++)
    {
        if (strcmp(argv[i], "--producer") == 0 && (i + 1) < argc)
        {
            stages[0].bin = argv[++i];
        }
        else if (strcmp(argv[i], "--producer-args") == 0 && (i + 1) < argc)
        {
            stages[0].args = argv[++i];
        }
        else if (strcmp(argv[i], "--filter") == 0 && (i + 1) < argc)
        {
            stages[1].bin = argv[++i];
        }
        else if (strcmp(argv[i], "--filter-args") == 0 && (i + 1) < argc)
        {
            stages[1].args = argv[++i];
        }
        else if (strcmp(argv[i], "--consumer") == 0 && (i + 1) < argc)
        {
            stages[2].bin = argv[++i];
        }
        else if (strcmp(argv[i], "--consumer-args") == 0 && (i + 1) < argc)
        {
            stages[2].args = argv[++i];
        }
    }

    if (!stages[0].bin || !stages[1].bin || !stages[2].bin)
    {
        die("E_USAGE", "missing --producer, --filter, or --consumer");
    }

    // Create Pipes
    int p1[2], p2[2];
    if (pipe(p1) < 0 || pipe(p2) < 0)
    {
        die("E_PIPE", strerror(errno));
    }

    // Fork Processes (0=Producer, 1=Filter, 2=Consumer)
    for (int i = 0; i < 3; i++)
    {
        stages[i].pid = fork();

        if (stages[i].pid < 0)
        {
            die("E_FORK", strerror(errno));
        }
        if (stages[i].pid == 0)
        {
            // Child Process
            int null_fd = open("/dev/null", O_WRONLY);
            dup2(null_fd, STDERR_FILENO);

            if (i == 0)
            {
                dup2(p1[1], STDOUT_FILENO);

                close(p1[0]);
                close(p2[0]);
                close(p2[1]);
            }
            else if (i == 1)
            {
                dup2(p1[0], STDIN_FILENO);
                dup2(p2[1], STDOUT_FILENO);

                close(p1[1]);
                close(p2[0]);
            }
            else
            {
                dup2(p2[0], STDIN_FILENO);
                dup2(null_fd, STDOUT_FILENO);

                close(p1[0]);
                close(p1[1]);
                close(p2[1]);
            }
            close(null_fd);

            // Prepare Arguments and Execute
            char *exec_args[100];
            parse_args(stages[i].bin, stages[i].args, exec_args);
            execvp(stages[i].bin, exec_args);

            exit(100);
        }
    }

    // The parent must close all pipe ends
    close(p1[0]);
    close(p1[1]);
    close(p2[0]);
    close(p2[1]);

    // Wait for Children
    int failed = 0;

    // We wait for children in order: Producer, Filter, Consumer
    for (int i = 0; i < 3; i++)
    {
        int status;
        waitpid(stages[i].pid, &status, 0);

        if (failed)
        {
            continue;
        } // If one already failed, just clean up the rest silently

        if (WIFEXITED(status))
        {
            int code = WEXITSTATUS(status);
            if (code != 0)
            {
                // ERROR: E_STAGE: stage <name> exit <code>
                fprintf(stderr, "ERROR: E_STAGE: stage %s exit %d\n", stages[i].name, code);
                failed = 1;
            }
        }
        else if (WIFSIGNALED(status))
        {
            int sig = WTERMSIG(status);
            fprintf(stderr, "ERROR: E_STAGE: stage %s sig %d\n", stages[i].name, sig);
            failed = 1;
        }
    }

    if (!failed)
    {
        printf("OK: PIPELINE SUCCESS\n");
    }

    return 0;
}