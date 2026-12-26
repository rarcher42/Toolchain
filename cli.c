#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <stdint.h>
#include <stdbool.h>
#include "cli.h"
#include "sim6502.h"
#include "sim_opcodes.h"
#include "sim_computer.h"
#include "breakpoint.h"

int arrghc;                 // Number of parameters entered
char *arrghv[MAX_PARAMS];   // Parameter pointers
char line[MAX_LEN];         // Input line to parse

cmd_list_t cmd_list[] = {
{"G", "G[O] [Address]", cmd_go},
{"SA", "SA <Address>", cmd_set_address},
{"S", "S[TEP]", cmd_step},
{"L", "L[OAD] [Filename]", cmd_load},
{"BP","BP LIST|ADD|DEL", cmd_breakpoint},
{"Q", "Q[UIT]", cmd_quit}
};

const int ncmds = sizeof(cmd_list) / sizeof(cmd_list_t);
// Uppercase a string and return a pointer to it
static char *uppercase(char *str)
{
    char *p = str;

    while (*p) {
        *p = (char)toupper((unsigned char) *p);
        p++;
    }

    return str;
}

// FIXME: moveme to sim6502.c
void run_one (void)
{
    fetch();
    print_ir();
    print_ir_disasm();
    execute();
    dump_registers();
}

// FIXME: refactor to separate the command processing from the execute portion
bool cmd_go (void)
{
    uint32_t addr;

    addr = cpu.reg.PC;
    if (arrghc > 1) {
        addr = from_hex_str((uint8_t *) arrghv[1], 4);
        printf("ADDR=$%04X\n", addr);
    }
    cpu.reg.PC = addr;
    // disasm(start_address, end_address);
    cpu.meta.running = TRUE;
    while (cpu.meta.running) {
        run_one();
    }
    return true;
}

bool cmd_set_address (void)
{
    uint32_t addr;

    addr = cpu.reg.PC;
    if (arrghc > 1) {
        addr = from_hex_str((uint8_t *) arrghv[1], 4);
        printf("SETTING ADDRESS TO $%04X\n", addr);
    }
    cpu.reg.PC = addr;
    return true;
}

bool cmd_step (void)
{
    run_one();
    return true;
}

bool cmd_load (void)
{
    uint32_t start_address, end_address;
    char next_param[MAX_LEN];

    strncpy(next_param, arrghv[1], MAX_LEN);
    printf("\nAttempting to load %s....", next_param);
    if (load_srec(next_param, &start_address, &end_address) == 0) {
        printf("\nStart address: $%08X", start_address);
        printf("\n  End address: $%08X\n", end_address);
        cpu.reg.PC = start_address;
    }  else {
        printf("\nError loading %s\n", next_param);
    }
    return true;
}

bool cmd_breakpoint(void)
{
    uint32_t address = 0xFFFFFFFF;
    int pi;
    uint8_t access = 0; // Don't assume any mode initially
    char npar;

    if (arrghc > 1) {
        arrghv[1] = uppercase(arrghv[1]);   // Make the second verb uppercase
        if (strncmp(arrghv[1], "LIST", 4) == 0) {
            print_breakpoints();
            return true;
        } else if (strncmp(arrghv[1], "ADD", 3) == 0) {
            if (arrghc < 3) {
                printf("BP ADD address [optional R W X]");
                return true;
            }
            arrghv[2] = uppercase(arrghv[2]);
            address = from_hex_str((uint8_t *) arrghv[2], 4);
            // Parse any permissions
            for (pi = 3; pi < arrghc; pi++) {
                npar = toupper(arrghv[pi][0]);
                /// printf("%d:npar=%c\n", pi, npar);
                if (npar == 'R')
                    access |= BP_RD;
                else if (npar == 'W')
                    access |= BP_WR;
                else if (npar == 'X')
                    access |= BP_EX;
            }
            if (access == 0) {
                access = BP_EX; // If no flags specified, it's a code breakpoint'
            }
            if (add_breakpoint(address, access)) {
                print_breakpoints();
                printf("Breakpoint successfully added\n");
            } else {
                printf("Error setting breakpoint -- try again\n");
            }
            return true;
        } else if (strncmp(arrghv[1], "DEL", 3) == 0) {
            if (arrghc < 3) {
                printf("BP DEL address");
                return true;
            }
            arrghv[2] = uppercase(arrghv[2]);
            address = from_hex_str((uint8_t *) arrghv[2], 4);
            if (delete_breakpoint(address)) {
                print_breakpoints();
                printf("Breakpoint deleted\n");
            } else {
                printf("Error: Breakpoint not found!\n");
            }
            return true;
        }

    } else {
        printf("BP LIST\n");
        printf("BP ADD address R W X\n");
        printf("BP DEL address\n");
    }
    return true;
}

bool cmd_quit (void)
{
    return false;   // Not running any longer
}

static void tokenize_line (char *line)
{
    int si;  // Current string pindex
    int ll;  // length of line

    ll = strlen(line);
    si = 0;  // Start at beginning of string
    arrghc = 0;  //

    while (si < ll) {
        // Skip any leading whitespace
        while ((line[si] == ' ') && (si < ll)) {
            ++si;
        }
        arrghv[arrghc++] = &line[si++];
        // Skip all non-whitespace
        while ((line[si] != ' ') && (si < ll)) {
            ++si;
        }
        if ((si >= ll) || (arrghc >= MAX_PARAMS)) {
            for (si = 0; si < ll; si++) {
                if (line[si] == ' ') {
                    line[si] = (char) 0;
                }
            }
        }
        if (arrghc >= MAX_PARAMS) {
            return;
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

bool run_command (void)
{
    int ci;

    if (arrghc > 0) {
        // p = arrghv[0];
        // for (i = 0; i < strlen(arrghv[0]); i++) {
        //    *p = toupper(*p);   // Uppercase commands for easier match
        //    ++p;
        //}
        arrghv[0] = uppercase(arrghv[0]);
        for (ci = 0; ci < ncmds; ci++) {
            if (strncmp(arrghv[0], cmd_list[ci].cmdstr, strlen(cmd_list[ci].cmdstr)) == 0) {
                // printf("Match found at %d\n", ci);
                return cmd_list[ci].cli_cmd();
            }
        }
        printf("?\n");  // Unrecognized command
        return true;
    }
    return true;
}

bool do_next_command (char *line)
{
    if (get_tokens(line) == 0) {
        return run_command();
    } else {
        printf("\n?\n");
    }
    return true;   // don't abort'
}
