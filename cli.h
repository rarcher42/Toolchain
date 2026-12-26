#define MAX_LEN (256)
#define MAX_PARAMS (32) // Actually one less; first parameter holds number of parameters found

typedef struct cmd_list
{
    char *cmdstr;
    char *helpstr;
    bool (*cli_cmd)(void);	// Do the command
} cmd_list_t;

extern int paramlist[MAX_PARAMS];
extern char line[MAX_LEN];
int get_tokens (char *line);
bool do_next_command(char *line);
bool cmd_go(void);
bool cmd_set_address(void);
bool cmd_step(void);
bool cmd_load(void);
bool cmd_quit(void);
bool cmd_breakpoint(void);

