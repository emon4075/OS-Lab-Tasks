// Declare specific header files
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Function to print standard error and then exit
void print_error(char *code, char *message)
{
    fprintf(stderr, "ERROR: %s: %s\n", code, message);
    exit(1);
}

// Function to Validate that a string is octal and 4 digits from 0000 to 0777
void validate_octal(char *str)
{
    // Check the length
    if (strlen(str) != 4)
    {
        print_error("E_OCTAL", "mode must be 4-digit octal");
    }

    // Check for the leading zero
    if (str[0] != '0')
    {
        print_error("E_RANGE", "mode must range from 0000 to 0777");
    }

    // Check all characters must be digits from '0' to '7'
    for (int i = 0; i < 4; i++)
    {
        if (str[i] < '0' || str[i] > '7')
        {
            print_error("E_OCTAL", "argument contains non-octal digits");
        }
    }
}

// Function to print the symbolic string
void print_symbolic(long mode)
{
    printf("OK: SYMBOLIC ");

    // Iterate through the 3 groups: User (2), Group (1), Other (0)
    for (int i = 2; i >= 0; i--)
    {
        // Extract the octal digit for this group (shift by 6, 3, or 0 bits)
        // 0x7 is binary 111, used to mask out just the last 3 bits
        int digit = (mode >> (i * 3)) & 0x7;

        // Check 4 (Read), 2 (Write), 1 (Execute)
        if (digit & 4)
        {
            printf("r");
        }
        else
        {
            printf("-");
        }
        if (digit & 2)
        {
            printf("w");
        }
        else
        {
            printf("-");
        }
        if (digit & 1)
        {
            printf("x");
        }
        else
        {
            printf("-");
        }
    }
    printf("\n");
}

int main(int argc, char *argv[])
{
    char *mode_str = NULL;
    char *umask_str = "0000"; // Default umask if not provided

    // Extract the arguments
    for (int i = 1; i < argc; i++)
    {
        if (strcmp(argv[i], "--mode") == 0)
        {
            if (i + 1 < argc)
            {
                mode_str = argv[i + 1];
            }
        }
        else if (strcmp(argv[i], "--umask") == 0)
        {
            if (i + 1 < argc)
            {
                umask_str = argv[i + 1];
            }
        }
    }

    // Check for missing required argument
    if (mode_str == NULL)
    {
        print_error("E_USAGE", "missing required --mode argument");
    }

    // Validate the inputs
    validate_octal(mode_str);
    validate_octal(umask_str);

    // Convert strings to long (Base 8) using the 'string to long' function
    long mode = strtol(mode_str, NULL, 8);
    long umask = strtol(umask_str, NULL, 8);

    // Calculate Effective Mode
    // Logic: Apply the NOT-mask, then AND with the mode.
    // Finally, AND with 0777 to ensure no overflow bits
    long effective = (mode & (~umask)) & 0777;

    // Output Results
    // %04lo formats the number as Octal (o), Long (l), padded to 4 digits with zeros
    printf("OK: EFFECTIVE %04lo\n", effective);
    print_symbolic(effective);

    return 0;
}