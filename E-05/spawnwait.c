#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>   // For fork, execvp
#include <sys/wait.h> // For waitpid, WIFEXITED, etc.
#include <errno.h>

// Function to print standard error and exit
void die(const char *code, const char *msg)
{
    fprintf(stderr, "ERROR: %s: %s\n", code, msg);
    exit(1);
}

int main(int argc, char *argv[])
{
    char *cmd = NULL;
    char *args_str = NULL;
    int repeat = 1;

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
        else if (strcmp(argv[i], "--repeat") == 0 && (i + 1) < argc)
        {
            repeat = atoi(argv[++i]);
        }
    }

    if (!cmd)
        die("E_USAGE", "missing --cmd");
    if (repeat < 1)
        die("E_RANGE", "repeat must be >= 1");

    // Prepare Arguments for execvp
    // execvp needs an array of strings: { "program_name", "arg1", "arg2", NULL }
    // We need to split the comma-separated --args string.

    char *exec_args[100];
    int arg_count = 0;

    // First arg is always the command name itself
    exec_args[arg_count++] = cmd;

    if (args_str)
    {
        char *token = strtok(args_str, ",");
        while (token != NULL)
        {
            exec_args[arg_count++] = token;
            token = strtok(NULL, ",");
        }
    }
    // The array MUST end with NULL so execvp knows where to stop
    exec_args[arg_count] = NULL;

    for (int i = 1; i <= repeat; i++)
    {

        // Create the Clone
        pid_t pid = fork();

        if (pid < 0)
        {
            // Fork failed
            die("E_FORK", strerror(errno));
        }

        if (pid == 0)
        {
            // This code only runs in the child.
            // Replace current process image with the new command
            execvp(cmd, exec_args);

            // IF we reach here, execvp failed. The error codes (usually 126 or 127) for exec failure.
            fprintf(stderr, "ERROR: E_EXEC: %s\n", strerror(errno));
            exit(127);
        }
        else
        {
            // This code only runs in the parent.

            // Report Start
            printf("CHILD %d PID %d START\n", i, pid);

            // Wait for Child
            int status;
            if (waitpid(pid, &status, 0) == -1)
            {
                die("E_WAIT", strerror(errno));
            }

            // How Child Died
            if (WIFEXITED(status))
            {
                // Normal exit
                int exit_code = WEXITSTATUS(status);
                printf("CHILD %d PID %d EXIT %d\n", i, pid, exit_code);
            }
            else if (WIFSIGNALED(status))
            {
                // Killed by signal (Segfault, Ctrl+C)
                int sig_num = WTERMSIG(status);
                printf("CHILD %d PID %d SIG %d\n", i, pid, sig_num);
            }
        }
    }
    printf("OK: COMPLETED %d\n", repeat);
    return 0;
}