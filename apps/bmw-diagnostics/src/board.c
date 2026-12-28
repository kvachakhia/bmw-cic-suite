/* Fault memory board. Six tiles (drivetrain, chassis, safety, body, comfort, infotainment) with the
 * faults of their units and how many are present now, and three buttons: read again, clear all faults,
 * all units. iDrive turns move the focus, a press opens the group in the BMW list. */
#include "board.h"
#include <stdio.h>
#include <string.h>
#include "lvgl/lvgl.h"
#include "fonts/n57_font_14.c"
#include "fonts/n57_font_20.c"
#include "fonts/n57_font_28.c"
#include "fonts/n57_font_40.c"

#define BG 0x03060a
#define PANEL 0x0c121a
#define EDGE 0x1e2a38
#define SELECT 0x14243a
#define HOT 0xff6b1a
#define TEXT 0xf1f4f8
#define MUTED 0x8797ab
#define AMBER 0xf5a623
#define GOOD 0x5fb37a
#define M_LIGHT 0x81c4ff
#define M_DARK 0x16588e
#define M_RED 0xe7222e
#define ITEMS (BD_GROUPS + 3)
#define ROWS_SHOWN 7

static struct {
    lv_obj_t *screen, *item[ITEMS], *bar[ITEMS], *count[BD_GROUPS], *state[BD_GROUPS], *dot[BD_GROUPS], *summary, *status, *read;
    int focus, width, height;
    BdGroupSum sum[BD_GROUPS];
    unsigned units, faults;
    int busy, drawn, stale;
    const char *title;          /* the title in the language the board was drawn in */
    /* The pages behind a tile (units of a group, faults of a unit, a fault, Clear all) in the same look. */
    int mode;                   /* 0 tiles, 1 pages */
    lv_obj_t *pages, *ptitle, *pinfo, *prow[ROWS_SHOWN], *plabel[ROWS_SHOWN], *pbar[ROWS_SHOWN];
    char rows[BD_ROWS_MAX][BD_ROW_MAX], heading[96];
    int nrows, pfocus, pfirst, kinds[BD_ROWS_MAX];
    const char *present;
    char status_text[96];
} b;

static const char *const names[BD_GROUPS][2] = {
    {"Motor y cambio", "Drivetrain"}, {"Chasis", "Chassis"}, {"Seguridad", "Safety"},
    {"Carroceria", "Body"}, {"Confort", "Comfort"}, {"Infotenimiento", "Infotainment"}};
static const char *const notes[BD_GROUPS][2] = {
    {"Motor, cambio", "Engine, transmission"}, {"DSC, direccion, frenos", "DSC, steering, brakes"},
    {"Airbag, asistentes", "Airbag, assistants"}, {"Luces, puertas, acceso", "Lights, doors, access"},
    {"Climatizacion, asientos", "Climate, seats"}, {"Cuadro, navegacion, audio", "Cluster, navigation, audio"}};

static lv_obj_t *text(lv_obj_t *p, const char *s, int x, int y, int w, const lv_font_t *f, unsigned c)
{
    lv_obj_t *o = lv_label_create(p);
    lv_label_set_text(o, s); lv_obj_set_pos(o, x, y); lv_obj_set_width(o, w);
    lv_label_set_long_mode(o, LV_LABEL_LONG_DOT);
    lv_obj_set_style_text_font(o, f, 0); lv_obj_set_style_text_color(o, lv_color_hex(c), 0);
    return o;
}
static lv_obj_t *box(lv_obj_t *p, int x, int y, int w, int h, unsigned c)
{
    lv_obj_t *o = lv_obj_create(p);
    lv_obj_remove_style_all(o); lv_obj_set_pos(o, x, y); lv_obj_set_size(o, w, h);
    lv_obj_set_style_bg_color(o, lv_color_hex(c), 0); lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
    lv_obj_clear_flag(o, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
    return o;
}
static void set(lv_obj_t *o, const char *s, unsigned c)
{
    lv_color_t col = lv_color_hex(c);
    if (strcmp(lv_label_get_text(o), s)) lv_label_set_text(o, s);
    if (lv_obj_get_style_text_color(o, 0).full != col.full) lv_obj_set_style_text_color(o, col, 0);
}
static void focus_paint(void)
{
    int i;
    for (i = 0; i < ITEMS; i++) {
        lv_color_t c = lv_color_hex(i == b.focus ? SELECT : PANEL);
        if (lv_obj_get_style_bg_color(b.item[i], 0).full != c.full) lv_obj_set_style_bg_color(b.item[i], c, 0);
        if (i == b.focus) lv_obj_clear_flag(b.bar[i], LV_OBJ_FLAG_HIDDEN); else lv_obj_add_flag(b.bar[i], LV_OBJ_FLAG_HIDDEN);
    }
}

/* Arrows the fonts do not have: plain ones. */
static void plain(char *dst, unsigned cap, const char *src)
{
    unsigned n = 0;
    while (*src && n + 1 < cap) {
        if (!strncmp(src, "\xe2\x97\x82", 3) || !strncmp(src, "\xe2\x80\xb9", 3)) { dst[n++] = '<'; src += 3; }
        else if (!strncmp(src, "\xe2\x96\xb8", 3) || !strncmp(src, "\xe2\x80\xba", 3)) { dst[n++] = '>'; src += 3; }
        else dst[n++] = *src++;
    }
    dst[n] = 0;
}
static void pages_build(BdApp *a)
{
    int i, m = 24, top = 70, rh, w = b.width;
    (void)a;
    b.pages = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(b.pages, lv_color_hex(BG), 0); lv_obj_set_style_bg_opa(b.pages, LV_OPA_COVER, 0);
    lv_obj_clear_flag(b.pages, LV_OBJ_FLAG_SCROLLABLE);
    b.ptitle = text(b.pages, "", m, 14, w * 2 / 3, &n57_font_28, TEXT);
    box(b.pages, m, 52, 60, 3, M_LIGHT); box(b.pages, m + 62, 52, 24, 3, M_DARK); box(b.pages, m + 88, 52, 24, 3, M_RED);
    b.pinfo = text(b.pages, "", w * 2 / 3, 22, w / 3 - m, &n57_font_14, MUTED);
    lv_obj_set_style_text_align(b.pinfo, LV_TEXT_ALIGN_RIGHT, 0);
    rh = (b.height - top - m - (ROWS_SHOWN - 1) * 6) / ROWS_SHOWN;
    for (i = 0; i < ROWS_SHOWN; i++) {
        lv_obj_t *r = b.prow[i] = box(b.pages, m, top + i * (rh + 6), w - 2 * m, rh, PANEL);
        lv_obj_set_style_radius(r, 4, 0);
        lv_obj_set_style_border_color(r, lv_color_hex(EDGE), 0); lv_obj_set_style_border_width(r, 1, 0);
        b.plabel[i] = text(r, "", 18, (rh - 26) / 2, w - 2 * m - 36, &n57_font_20, TEXT);
        b.pbar[i] = box(r, 0, rh - 4, w - 2 * m, 4, HOT);
    }
}
/* Rows of the page the list would show, with the focus kept in view. */
static void pages_paint(BdApp *a, int fetch)
{
    int i, n;
    char t[BD_ROW_MAX + 8];
    if (fetch) {
        char rows[BD_ROWS_MAX][BD_ROW_MAX];
        int same;
        bd_compact(a, 1);                     /* the BMW list may have shown the full page meanwhile */
        n = bd_rows(a, rows, BD_ROWS_MAX);
        same = n == b.nrows && !memcmp(rows, b.rows, sizeof rows[0] * (unsigned)n);
        if (same && fetch == 1) return;
        memcpy(b.rows, rows, sizeof rows[0] * (unsigned)n); b.nrows = n;
        for (i = 0; i < n; i++) b.kinds[i] = bd_row_kind(a, i);
        if (fetch == 2) { for (i = 0; i < n && b.kinds[i] != BD_ROW_ACTION; i++); b.pfocus = i < n ? i : 0; b.pfirst = 0; }
    }
    /* the Back row is the BACK key here: not drawn */
    {   int first = b.nrows && b.kinds[0] == BD_ROW_BACK ? 1 : 0, shown = b.nrows - first, k;
        if (b.pfocus < first) b.pfocus = first;
        if (b.pfocus >= b.nrows) b.pfocus = b.nrows - 1;
        if (b.pfocus < b.pfirst + first) b.pfirst = b.pfocus - first;
        if (b.pfocus >= b.pfirst + first + ROWS_SHOWN) b.pfirst = b.pfocus - first - ROWS_SHOWN + 1;
        if (b.pfirst < 0) b.pfirst = 0;
        for (k = 0; k < ROWS_SHOWN; k++) {
            int r = first + b.pfirst + k;
            if (k >= shown - b.pfirst || r >= b.nrows) { lv_obj_add_flag(b.prow[k], LV_OBJ_FLAG_HIDDEN); continue; }
            lv_obj_clear_flag(b.prow[k], LV_OBJ_FLAG_HIDDEN);
            plain(t, sizeof t, b.rows[r]);
            set(b.plabel[k], t, b.kinds[r] == BD_ROW_TEXT ? MUTED : ((t[0] == '(' && t[1] != '0' && t[1] != '?') || strstr(t, b.present) ? AMBER : TEXT)); /* units with faults, present faults */
            lv_obj_set_style_bg_color(b.prow[k], lv_color_hex(r == b.pfocus ? SELECT : (b.kinds[r] == BD_ROW_TEXT ? BG : PANEL)), 0);
            lv_obj_set_style_border_width(b.prow[k], b.kinds[r] == BD_ROW_TEXT ? 0 : 1, 0);
            if (r == b.pfocus) lv_obj_clear_flag(b.pbar[k], LV_OBJ_FLAG_HIDDEN); else lv_obj_add_flag(b.pbar[k], LV_OBJ_FLAG_HIDDEN);
        }
        if (shown > ROWS_SHOWN) snprintf(t, sizeof t, "%d / %d", b.pfocus - first + 1, shown); else t[0] = 0;
        set(b.pinfo, t, MUTED);
    }
    set(b.ptitle, b.heading, TEXT);
}
static void pages_show(BdApp *a, const char *heading)
{
    if (!b.pages) return;
    if (heading) snprintf(b.heading, sizeof b.heading, "%s", heading);
    bd_compact(a, 1);
    b.present = bd_text(a, "Presente", "Present");
    b.mode = 1; b.pfocus = 0; b.pfirst = 0;
    pages_paint(a, 2);
    lv_scr_load(b.pages);
}
static void tiles_show(BdApp *a)
{
    bd_compact(a, 0);
    b.mode = 0;
    lv_scr_load(b.screen);
}

int bd_board_open(BdApp *a, int width, int height)
{
    int i, m = 24, top = 62, gap = 12, by, bh = 50, tw, th, x, y;
    if (width < 640 || height < 400) return -1;
    memset(&b, 0, sizeof b);
    b.width = width; b.height = height; b.focus = BD_GROUPS;        /* Read faults first */
    b.screen = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(b.screen, lv_color_hex(BG), 0); lv_obj_set_style_bg_opa(b.screen, LV_OPA_COVER, 0);
    lv_obj_clear_flag(b.screen, LV_OBJ_FLAG_SCROLLABLE);
    b.title = bd_text(a, "Memoria de averias", "Fault memory");
    text(b.screen, b.title, m, 14, width / 2, &n57_font_28, TEXT);
    box(b.screen, m, 52, 60, 3, M_LIGHT); box(b.screen, m + 62, 52, 24, 3, M_DARK); box(b.screen, m + 88, 52, 24, 3, M_RED);
    b.summary = text(b.screen, "", width / 2, 12, width / 2 - m, &n57_font_20, MUTED);
    lv_obj_set_style_text_align(b.summary, LV_TEXT_ALIGN_RIGHT, 0);
    by = height - m - bh;
    tw = (width - 2 * m - 2 * gap) / 3; th = (by - gap - top - gap) / 2;
    for (i = 0; i < BD_GROUPS; i++) {
        lv_obj_t *t;
        x = m + (i % 3) * (tw + gap); y = top + (i / 3) * (th + gap);
        t = b.item[i] = box(b.screen, x, y, tw, th, PANEL);
        lv_obj_set_style_border_color(t, lv_color_hex(EDGE), 0); lv_obj_set_style_border_width(t, 1, 0);
        lv_obj_set_style_radius(t, 4, 0);
        text(t, bd_text(a, names[i][0], names[i][1]), 16, 12, tw - 110, &n57_font_28, TEXT);
        text(t, bd_text(a, notes[i][0], notes[i][1]), 16, 12 + 36, tw - 110, &n57_font_14, MUTED);
        b.count[i] = text(t, "", tw - 100, 8, 84, &n57_font_40, MUTED);
        lv_obj_set_style_text_align(b.count[i], LV_TEXT_ALIGN_RIGHT, 0);
        b.dot[i] = box(t, 16, th - 30, 10, 10, MUTED); lv_obj_set_style_radius(b.dot[i], 5, 0);
        b.state[i] = text(t, "", 34, th - 36, tw - 50, &n57_font_14, MUTED);
        b.bar[i] = box(t, 0, th - 4, tw, 4, HOT);
    }
    tw = (width - 2 * m - 2 * gap) / 3;
    for (i = 0; i < 3; i++) {
        static const char *const es[] = {"Leer averias", "Borrar todas las averias", "Ver todas las unidades"};
        static const char *const en[] = {"Read faults", "Clear all faults", "Look for all units"};
        lv_obj_t *t = b.item[BD_GROUPS + i] = box(b.screen, m + i * (tw + gap), by, tw, bh, PANEL);
        lv_obj_t *l;
        lv_obj_set_style_border_color(t, lv_color_hex(EDGE), 0); lv_obj_set_style_border_width(t, 1, 0);
        lv_obj_set_style_radius(t, 4, 0);
        l = text(t, bd_text(a, es[i], en[i]), 8, 14, tw - 16, &n57_font_20, i == 1 ? AMBER : TEXT);
        lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
        if (!i) b.read = l;
        b.bar[BD_GROUPS + i] = box(t, 0, bh - 4, tw, 4, HOT);
    }
    b.status = text(b.screen, "", m + 140, 38, width - 2 * m - 140, &n57_font_14, AMBER);
    lv_obj_set_style_text_align(b.status, LV_TEXT_ALIGN_RIGHT, 0);
    focus_paint();
    pages_build(a);
    lv_scr_load(b.screen);
    b.drawn = 0;
    bd_board_update(a);
    return 0;
}

void bd_board_update(BdApp *a)
{
    BdGroupSum sum[BD_GROUPS];
    unsigned units, faults;
    char status[96], t[96];
    int i, busy;
    if (!b.screen) return;
    if (b.mode) { pages_paint(a, 1); return; }
    busy = bd_groups(a, sum, &units, &faults, status, sizeof status);
    if (b.drawn && busy == b.busy && units == b.units && faults == b.faults && !memcmp(sum, b.sum, sizeof sum) &&
        !strcmp(status, b.status_text)) return;
    b.drawn = 1; b.busy = busy; b.units = units; b.faults = faults; memcpy(b.sum, sum, sizeof sum);
    snprintf(b.status_text, sizeof b.status_text, "%s", status);
    if (units) snprintf(t, sizeof t, bd_text(a, "%u averias  \xc2\xb7  %u unidades", "%u faults  \xc2\xb7  %u units"), faults, units);
    else t[0] = 0;
    set(b.summary, t, MUTED);
    set(b.status, status, busy ? AMBER : MUTED);
    set(b.read, busy ? bd_text(a, "Leyendo...", "Reading...") : units ? bd_text(a, "Leer de nuevo", "Read again")
                                                                     : bd_text(a, "Leer averias", "Read faults"), TEXT);
    for (i = 0; i < BD_GROUPS; i++) {
        const BdGroupSum *g = &sum[i];
        unsigned c;
        if (!g->units) { set(b.count[i], "", MUTED); set(b.state[i], units ? bd_text(a, "Sin unidades", "No units") :
                                                               bd_text(a, "Sin leer", "Not read"), MUTED); c = EDGE; }
        else if (g->faults) {
            snprintf(t, sizeof t, "%u%s", g->faults, g->cut ? "+" : "");
            set(b.count[i], t, TEXT);
            if (g->present) snprintf(t, sizeof t, bd_text(a, "%u presentes ahora", "%u present now"), g->present);
            else snprintf(t, sizeof t, "%s", bd_text(a, "Solo almacenadas", "Stored only"));
            set(b.state[i], t, g->present ? AMBER : MUTED);
            c = g->present ? AMBER : MUTED;
        } else if (g->unread == g->units) {
            set(b.count[i], "?", MUTED); set(b.state[i], bd_text(a, "Sin leer", "Not read"), MUTED); c = MUTED;
        } else {
            set(b.count[i], "0", MUTED); set(b.state[i], bd_text(a, "Sin averias", "No faults"), GOOD); c = GOOD;
        }
        {lv_color_t col = lv_color_hex(c);
         if (lv_obj_get_style_bg_color(b.dot[i], 0).full != col.full) lv_obj_set_style_bg_color(b.dot[i], col, 0);}
    }
}

static int pages_key(BdApp *a, unsigned key)
{
    int first = b.nrows && b.kinds[0] == BD_ROW_BACK ? 1 : 0, r;
    switch (key) {
    case CICFW_KEY_CW: case CICFW_KEY_DOWN: case CICFW_KEY_RIGHT:
        if (b.pfocus + 1 < b.nrows) b.pfocus++;
        break;
    case CICFW_KEY_CCW: case CICFW_KEY_UP: case CICFW_KEY_LEFT:
        if (b.pfocus > first) b.pfocus--;
        break;
    case CICFW_KEY_PUSH:
        if (b.pfocus >= b.nrows || b.kinds[b.pfocus] == BD_ROW_TEXT) return BD_BOARD_NONE;
        snprintf(b.heading, sizeof b.heading, "%s", b.rows[b.pfocus]);
        {   char h[96]; const char *p = b.heading;
            if (*p == '(') { const char *q = strstr(p, ") "); if (q) p = q + 2; }    /* "(3) DME ..." */
            plain(h, sizeof h, p); snprintf(b.heading, sizeof b.heading, "%s", h); }
        r = bd_select(a, b.pfocus);
        if (r == BD_SELECT_BOARD) { tiles_show(a); bd_board_update(a); return BD_BOARD_NONE; }
        pages_paint(a, 2);
        return BD_BOARD_NONE;
    case CICFW_KEY_BACK:
        if (first) { bd_select(a, 0); b.pfocus = 0; b.pfirst = 0; pages_paint(a, 2); return BD_BOARD_NONE; }
        if (bd_has_back(a)) { bd_select(a, 0); pages_paint(a, 2); return BD_BOARD_NONE; } /* Cancel */
        tiles_show(a); bd_board_update(a);
        return BD_BOARD_NONE;
    default: return BD_BOARD_NONE;
    }
    pages_paint(a, 0);
    return BD_BOARD_NONE;
}

int bd_board_key(BdApp *a, unsigned key, unsigned pressed)
{
    if (!pressed || !b.screen) return BD_BOARD_NONE;
    if (b.mode) return pages_key(a, key);
    switch (key) {
    case CICFW_KEY_CW: case CICFW_KEY_RIGHT: b.focus = (b.focus + 1) % ITEMS; break;
    case CICFW_KEY_CCW: case CICFW_KEY_LEFT: b.focus = (b.focus + ITEMS - 1) % ITEMS; break;
    case CICFW_KEY_DOWN: b.focus = b.focus < 3 ? b.focus + 3 : (b.focus < BD_GROUPS ? BD_GROUPS + b.focus % 3 : b.focus); break;
    case CICFW_KEY_UP: b.focus = b.focus >= BD_GROUPS ? 3 + (b.focus - BD_GROUPS) : (b.focus >= 3 ? b.focus - 3 : b.focus); break;
    case CICFW_KEY_PUSH:
        if (b.focus < BD_GROUPS) {
            char h[96];
            snprintf(h, sizeof h, "%s \xc2\xb7 %s", b.title, bd_text(a, names[b.focus][0], names[b.focus][1]));
            if (bd_board(a, BD_B_GROUP, b.focus)) pages_show(a, h);
            return BD_BOARD_NONE;
        }
        if (b.focus == BD_GROUPS) { bd_board(a, BD_B_SCAN, 0); bd_board_update(a); return BD_BOARD_NONE; }
        if (b.focus == BD_GROUPS + 1) {
            if (bd_board(a, BD_B_CLEAR, 0)) pages_show(a, bd_text(a, "Borrar todas las averias", "Clear all faults"));
            return BD_BOARD_NONE;
        }
        if (bd_board(a, BD_B_ALL, 0)) pages_show(a, bd_text(a, "Todas las unidades", "All units"));
        return BD_BOARD_NONE;
    case CICFW_KEY_BACK: return BD_BOARD_LIST;
    default: return BD_BOARD_NONE;
    }
    focus_paint();
    return BD_BOARD_NONE;
}

void bd_board_language(BdApp *a, int shown)
{
    lv_obj_t *old = b.screen, *oldp = b.pages;
    int focus = b.focus;
    if (!old) return;
    if (bd_text(a, "Memoria de averias", "Fault memory") != b.title) b.stale = 1;
    if (!b.stale || !shown) return;                 /* drawn again when it comes to the front */
    if (bd_board_open(a, b.width, b.height)) return;
    b.focus = focus; focus_paint();
    lv_obj_del(old); if (oldp) lv_obj_del(oldp);
}
