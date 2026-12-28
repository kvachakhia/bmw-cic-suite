/* Isolated CFW app: the BMW list and the diagnosis job. */
#include <cicfw/app.h>
#include <string.h>
#include "transport.h"
#include "board.h"

static uint32_t g_left_ms, g_open_ms;   /* the board was left with BACK; last automatic opening */

static BdApp *g_app;
static volatile int g_changed;                     /* set by the job */
static char g_rows[BD_ROWS_MAX][BD_ROW_MAX];       /* the ones on the screen */
static int g_count;

typedef char same_row_size[BD_ROW_MAX == CICFW_ROW_MAX && BD_ROWS_MAX == CICFW_ROWS_MAX ? 1 : -1];

static void changed(void) { g_changed = 1; }

static void show(int always)
{
    static char now[BD_ROWS_MAX][BD_ROW_MAX];
    const char *row[BD_ROWS_MAX];
    int i, n;
    g_changed = 0;
    memset(now, 0, sizeof now);
    n = bd_rows(g_app, now, (int)BD_ROWS_MAX);
    if (!always && n == g_count && !memcmp(now, g_rows, sizeof now)) return;
    memcpy(g_rows, now, sizeof now);
    g_count = n;
    for (i = 0; i < n; i++) row[i] = g_rows[i];
    cfw_hmi_own_back(bd_has_back(g_app));
    cfw_hmi_rows(row, (unsigned)n);
}

static int start(void)
{
    BdConfig cfg;
    memset(&cfg, 0, sizeof cfg);
    bd_car_transport(&cfg.transport);
    cfg.refresh = changed;
    g_app = bd_create(&cfg);
    if (!g_app) return -1;
    show(1);
    g_open_ms = cfw_time_ms(); cfw_hmi_fullscreen(1);    /* Fault memory opens on the board */
    return 0;
}

static int g_board;
static void tick(uint32_t elapsed)
{
    (void)elapsed;
    if (g_changed) show(0);
    if (g_board) bd_board_update(g_app);
}

static void select_row(int row)
{
    if (bd_select(g_app, row) == BD_SELECT_BOARD) cfw_hmi_fullscreen(1);
    bd_board_language(g_app, 0);   /* the Language row may have changed it */
    show(0);
}

/* ---- the board, full screen ---- */
static int open_board(CicFwUi *unused, int width, int height) { (void)unused; return bd_board_open(g_app, width, height); }
static void visible(int on) { g_board = on; if (on) { bd_board_language(g_app, 1); bd_board_update(g_app); } }
static int key(const CicFwKeyEventV1 *k)
{
    if (bd_board_key(g_app, k->key, k->pressed) == BD_BOARD_LIST) { g_left_ms = cfw_time_ms(); bd_compact(g_app, 0); cfw_hmi_fullscreen(0); show(1); }
    return 1;
}

/* The entry opened again (CFW tells the list has the focus): the board comes first, as at the start.
   Not when the board itself was just left with BACK, and not again and again if it cannot open. */
static void hmi(uint32_t id)
{
    uint32_t now = cfw_time_ms();
    if (id != CFW_HMI_LIST) return;
    bd_compact(g_app, 0); show(1);
    if ((uint32_t)(now - g_left_ms) > 2000u && (uint32_t)(now - g_open_ms) > 3000u) { g_open_ms = now; cfw_hmi_fullscreen(1); }
}

static void language(uint32_t id)
{
    bd_language(g_app, id == 4u);
    bd_board_language(g_app, g_board);
    show(0);
}

static const CfwApp app = {
    .abi = CFW_APP_ABI, .struct_size = sizeof(CfwApp), .flags = CFW_APP_OWN_UI, .contract = CICFW_UI_CONTRACT,
    .start = start, .tick = tick, .select = select_row, .hmi = hmi, .language = language,
    .open = open_board, .visible = visible, .key = key,
};

const CfwApp *cfw_app_query(void) { return &app; }
