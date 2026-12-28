/* BMW Diagnostics core: page model of the BMW list + diagnosis job.
 * main.c connects it to CFW and the tests drive it with a fake transport. The app
 * thread calls bd_rows / bd_select / bd_language; the job never touches the HMI and
 * shares the model under cfw_lock(). */
#ifndef BD_APP_H
#define BD_APP_H
#include "catalog.h"
#include "proto.h"

#define BD_MAX_ECU 48u
#define BD_ROW_MAX 64u
#define BD_ROWS_MAX 32u

/* Transport result: 0 positive, 1 negative (nrc set), 2 timeout, -1 error. */
typedef struct BdTransport {
    int (*open)(void *ctx, int allow_clear);   /* 0 ok, -1 connection, -2 network off, -3 not ready */
    int (*query)(void *ctx, unsigned target, const unsigned char *req, unsigned n,
                 unsigned char *resp, unsigned *rn, unsigned *nrc, unsigned timeout_ms);
    void (*close)(void *ctx);
    void *ctx;
    /* Mark physical sources of valid functional identification replies. */
    int (*discover)(void *ctx, char proto, unsigned char seen[256]);
    /* Optional: detail of the last open, or of a query that failed (empty otherwise). */
    const char *(*status)(void *ctx);
} BdTransport;

typedef struct {
    const BdEcuDef *def;       /* NULL = answered but not in the catalog */
    unsigned addr; char proto;
    int state;                 /* 0 not read, 1 read, 2 read failed */
    unsigned count, total;     /* stored / reported */
    int cut;                   /* the reply did not fit: there may be more than total */
    BdDtc dtc[BD_MAX_DTC];
} BdEcu;

typedef struct BdApp BdApp;
typedef struct {
    BdTransport transport;
    void (*refresh)(void);        /* the rows changed; from the job */
} BdConfig;

BdApp *bd_create(const BdConfig *cfg);   /* reads the catalog; sends nothing to the car */
void bd_language(BdApp *a, int spanish);
int bd_rows(BdApp *a, char rows[][BD_ROW_MAX], int max);
/* Returns 1 when the module should leave (never now: BACK handled by CFW). */
int bd_has_back(BdApp *a);
int bd_select(BdApp *a, int row);
/* Fault memory board (fullscreen): six groups of units. */
enum { BD_G_DRIVE, BD_G_CHASSIS, BD_G_SAFETY, BD_G_BODY, BD_G_COMFORT, BD_G_INFO, BD_GROUPS };
typedef struct { unsigned units, faults, present, unread; int cut; } BdGroupSum;
#define BD_SELECT_BOARD 2   /* bd_select: the row asks for the board */
enum { BD_B_GROUP, BD_B_SCAN, BD_B_CLEAR, BD_B_ALL };
/* Sums per group; returns 1 while a job runs. status: progress or the last message. */
int bd_groups(BdApp *a, BdGroupSum out[BD_GROUPS], unsigned *units, unsigned *faults, char *status, unsigned cap);
/* What the board asks the list for: a group's units, a new diagnosis, Clear all, all units.
   Returns 1 when the list should come to the front. */
int bd_board(BdApp *a, int what, int group);
const char *bd_text(BdApp *a, const char *es, const char *en);
/* Kind of a row of the last bd_rows: 0 text only, 1 does something, 2 back. */
enum { BD_ROW_TEXT, BD_ROW_ACTION, BD_ROW_BACK };
int bd_row_kind(BdApp *a, int row);
void bd_compact(BdApp *a, int on);   /* main page with the units alone (the board's pages) */
/* Test hooks. */
int bd_idle(BdApp *a);
unsigned bd_ecu_count(BdApp *a);
#endif
