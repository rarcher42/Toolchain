#define MEMORY_SIZE    (65536)


#define N_FLAG 0x80
#define V_FLAG 0x40
#define B_FLAG 0x10
#define D_FLAG 0x08
#define I_FLAG 0x04
#define Z_FLAG 0x02
#define C_FLAG 0x01

typedef uint8_t BOOL;
#define FALSE (0)
#define TRUE (!FALSE)
#define NULL_PTR 0xFFFFFFFF

typedef enum {M6502=1, M65C02=2, M65C816=4} cpu_type_t;


// CPU op table stuff
#define MAX_OPSTR_LEN (3)


typedef enum
{
    OP_NONE = 0, OP_A, OP_IMM, OP_ABS, OP_ABS_L, OP_ABS_IND, OP_ABS_IND_L,
    OP_ABS_X, OP_ABS_Y, OP_ABS_X_L, OP_ABS_X_IND, OP_ZP,
    OP_ZP_IND, OP_ZP_IND_L, OP_ZP_X, OP_ZP_Y, OP_ZP_XI,
    OP_ZP_IY, OP_ZP_IY_L, OP_REL, OP_REL_L, OP_SR, OP_SR_IY,
    OP_STK
} address_mode_t;

typedef struct op_tbl
{
    char ops[MAX_OPSTR_LEN+1];    // Hold full opcode plus null
    uint16_t support_flags;      // Flags for unsupported CPU versions, from cpu_type_t enum
    uint8_t size;
    address_mode_t adm;
    void (*do_op)(void);	// Do the opcode!
} op_tbl;


typedef struct
{
    uint8_t A;
    uint8_t B;
    uint8_t X;
    uint8_t Y;
    uint8_t S;
    uint16_t PC;
    uint8_t P;
} cpu_reg_t;

typedef struct cpu_meta
{
    uint8_t oplen;
    address_mode_t adm;     // Handy to keep around
    uint8_t ir[4];
    uint32_t cycles;
    cpu_type_t cpu_type;
    BOOL running;
    uint16_t TEMP;    // Temporary EA info.  Factor me out later?
} cpu_metadata_t;

typedef struct
{
    cpu_reg_t reg;
    cpu_metadata_t meta;
} cpu_context_t;

char *get_mnemonic(uint8_t op);
uint8_t fetch_len(uint8_t op);
uint32_t get_EA(void);
void set_flag(uint8_t flag);
void clr_flag(uint8_t flag);
uint8_t get_flag(uint8_t flag);
uint8_t cpu_read(uint32_t address);
void cpu_write(uint32_t address, uint8_t val);
uint8_t GET_MSIZE(void);
uint8_t GET_XSIZE(void);
extern cpu_context_t cpu;  // For now, just a global variable containing reg and meta fields
extern uint8_t mem[MEMORY_SIZE];
void load_temp8(void);
void load_temp16(void);
void store_temp16(void);
void store_temp8(void);
address_mode_t get_addr_mode(void);
uint32_t from_hex_str(uint8_t *s, uint8_t n);
void print_ir(void);
void fetch(void);
void execute(void);
void print_ir_disasm(void);
void dump_registers(void);
