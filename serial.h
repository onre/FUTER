#pragma once

void ser_init(void);
int ser_getc(void);
void ser_putc(int);
int send_cmd(int);
int ser_read(void *, int);
void print_response(void);
void read_to_print_buffer(void);
void set_timeout(int, int);
int scope_init(void);
void scope_print_identification(void);
int scope_parse_identification(char *);
int save_print_buffer(char *);

#define SER_INPUT_BUFFER 1024
#define SER_PRINT_BUFFER 64*1024

#define SER_READ_TIMEOUT 10000

/* all gucci */
#define CPL_ACK_OK '0'

/* unknown header, wrong instructions, data format or body wrong...
 * ST might give more info
 */
#define CPL_ACK_SYNTAX_ERROR '1'

/* internal processing not possible; data out of range, settings conflict...
 * again, try ST
 */
#define CPL_ACK_EXEC_ERROR '2'

/* new command received before previous has been completed
 */
#define CPL_ACK_SYNC_ERROR '3'

/* framing, parity, overrun or other RS-232 error
 */
#define CPL_ACK_COMM_ERROR '4'

#define CPL_SEPARATOR ','
#define CPL_END '\r'

typedef struct sercmd {
    char command[3];
    char status;
} sercmd;

#define CPL_CMD_AUTOSET 0
#define CPL_CMD_ARM_TRIGGER 1
#define CPL_CMD_CALIBRATE 2
#define CPL_CMD_DEFAULT_SETUP 3
#define CPL_CMD_GO_TO_LOCAL 4
#define CPL_CMD_GO_TO_REMOTE 5
#define CPL_CMD_IDENTIFICATION 6
#define CPL_CMD_LOCAL_LOCKOUT 7
#define CPL_CMD_PROGRAM_COMM 8
#define CPL_CMD_PROGRAM_SETUP 9
#define CPL_CMD_PROGRAM_TEXT 10
#define CPL_CMD_PROGRAM_WAVEFORM 11
#define CPL_CMD_QUERY_MEASUREMENT 12
#define CPL_CMD_QUERY_PRINT 13
#define CPL_CMD_QUERY_SETUP 14
#define CPL_CMD_QUERY_TEXT 15
#define CPL_CMD_QUERY_WAVEFORM 16
#define CPL_CMD_REST_INSTRUMENT 17
#define CPL_CMD_RECALL_SETUP 18
#define CPL_CMD_SAVE_SETUP 19
#define CPL_CMD_STATUS 20
#define CPL_CMD_TRIGGER_ACQUISITION 21

#define CPL_STATUS_UNKNOWN_HEADER (1 << 0)
#define CPL_STATUS_DATA_FORMAT_WRONG (1 << 1)
#define CPL_STATUS_DATA_OUT_OF_RANGE (1 << 2)
#define CPL_STATUS_INVALID_INSTRUCTION (1 << 3)
#define CPL_STATUS_RESERVED (1 << 4)
#define CPL_STATUS_INVALID_NUMBER_OF_PARAMETERS (1 << 5)
#define CPL_STATUS_WRONG_NUMBER_OF_DATABITS (1 << 6)
#define CPL_STATUS_FLASH_ROM_NOT_PRESENT (1 << 7)
#define CPL_STATUS_INVALID_FLASH_SOFTWARE (1 << 8)
#define CPL_STATUS_CONFLICTING_SETTINGS (1 << 9)
#define CPL_STATUS_USER_REQUEST (1 << 10)
#define CPL_STATUS_FLASH_WRITE_ERROR (1 << 11)
#define CPL_STATUS_RESERVED2 (1 << 12)
#define CPL_STATUS_INVALID_PASSWORD (1 << 13)
#define CPL_STATUS_RESERVED3 (1 << 14)
#define CPL_STATUS_NEXT_STATUS_AVAILABLE (1 << 15)

extern char *cmds[];
