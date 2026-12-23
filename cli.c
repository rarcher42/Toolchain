#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <stdint.h>
#include <stdbool.h>
#include "cli.h"
#include "sim6502.h"
#include "sim_opcodes.h"
#include "sim_computer.h"

char line[MAX_LEN];
int paramlist[MAX_PARAMS];


static void tokenize_line (char *line)
{
    int si;  // Current string index
    int pi;  // Current parameter index
    int ll;  // length of line

    ll = strlen(line);
    si = 0;  // Start at beginning of string
    pi = 0;  // If there are any parameters (including keyword!), we start at 1 not 0
    // Note: paramlist[0] = < number of received parameters> including the command verb, so must be > 0 for any valid command
    // paramlist[1]... paramlist[n] contain the starting positions of each tokenize_line
    // Note this function will null-terminate each parameter, so each substring starting at paramlist[i] will stand alone
    // and not run into the next substring.

    while (si < ll) {
        // Skip any leading whitespace
        while ((line[si] == ' ') && (si < ll)) {
            ++si;
        }
        paramlist[++pi] = si++;
        if (si > 0) {
            paramlist[si - 1] = 0;
        }
        // printf("Param#=%d", pi);
        // printf("Endspace=%d", si);
        paramlist[0] = pi;  // Remember number of parameters
        // Skip all non-whitespace
        while ((line[si] != ' ') && (si < ll)) {
            ++si;
        }
        if (si >= ll) {
            for (si = 0; si < ll; si++) {
                if (line[si] == ' ') {
                    line[si] = (char) 0;
                }
            }
        }
    }
}

static int get_line (char *line)
{
    printf(">");
    fflush(stdout);

    if (fgets(line, MAX_LEN, stdin) != NULL)
    {
        line[strcspn(line, "\r\n")] = '\0';
        return 0;
    }
    line[0] = (char) 0;
    return -1;
}

int get_tokens (char *line)
{
    if (get_line(line) == 0) {
        tokenize_line(line);
        return 0;
    }
    return -1;
}

bool do_next_command (char *line)
{
    uint32_t start_address, end_address;
    int i;
    char cmd[MAX_LEN];
    char next_param[MAX_LEN];

    if (get_tokens(line) == 0) {
        if (paramlist[0] > 0) {
            strncpy(cmd, &line[paramlist[1]], MAX_LEN);
            for (i = 0; i < strlen(cmd); i++) {
                cmd[i] = toupper(cmd[i]);   // Uppercase commands for easier match
            }
            switch(cmd[0]) {
                case 'L':
                    if (strncmp(cmd, "LOAD", 4) == 0) {
                        strncpy(next_param, &line[paramlist[2]], MAX_LEN);
                        printf("\nAttempting to load %s....", next_param);
                        if (load_srec(next_param, &start_address, &end_address) == 0) {
                            printf("\nStart address: $%08X", start_address);
                            printf("\n  End address: $%08X\n", end_address);
                        } else {
                            printf("\nError loading %s\n", next_param);
                        }
                    }
                    break;
                case 'Q':
                    if (strncmp(cmd, "QUIT", 4) == 0) {
                        return true;    // Abort!
                    }
                    break;

                default:
                    break;
            } // switch
        } else {
            // No command, so just ignore
            printf("\n?\n");
            return false;
        }
    }
    return false;   // don't abort'
}
