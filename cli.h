#define MAX_LEN (256)
#define MAX_PARAMS (32) // Actually one less; first parameter holds number of parameters found
extern int paramlist[MAX_PARAMS];
extern char line[MAX_LEN];
int get_tokens (char *line);
bool do_next_command(char *line);
