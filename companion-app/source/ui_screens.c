#include "hen_detect.h"
#include "shell_feed.h"
// ui_screens.c -- Home / Set up / Customization, transcribed from home.html, setup.html and...
// More: docs/code-comments.md (companion-app/source/ui_screens.c:1)

#include "ui_screens.h"
#include "app_version.h"
#include "app_update.h"
#include "ui_widgets.h"
#include "ui_icons.h"
#include "led_frame.h"
#include "help_qr.h"
#include "presets.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

// Value formatting Every settings card is now built directly from kMenuItems (settings.c) rather than...
// More: docs/code-comments.md (companion-app/source/ui_screens.c:20)

static const char *kCornerLabels[4] = { "Bottom left", "Bottom right", "Top left", "Top right" };
static const char *kDirLabels[2]    = { "Clockwise", "Counterclockwise" };
static const char *kOrderLabels[6]  = { "RGB", "RBG", "GRB", "GBR", "BRG", "BGR" };
// The plugin stores gamma as a preset index; the blueprint shows the
// value it stands for, to two decimals.
static const float kGammaPresets[8] = { 1.0f, 1.4f, 1.8f, 2.0f, 2.2f, 2.4f, 2.6f, 2.8f };

typedef struct { char s[24][40]; int n; } ValueBuf;

static const char *vnum(ValueBuf *vb, long v)
{
    if (vb->n >= 24) return "";
    char *d = vb->s[vb->n++];
    snprintf(d, 40, "%ld", v);
    return d;
}

// Same contiguous-run assumption settings.c's own comment documents: every MENU_SCREEN_SETUP item...
// More: docs/code-comments.md (companion-app/source/ui_screens.c:58)
void ui_screen_item_range(MenuScreen screen, int *outStart, int *outCount)
{
    int start = -1, count = 0;
    for (int i = 0; i < kMenuItemCount; i++) {
        if (kMenuItems[i].screen == screen) {
            if (start < 0) start = i;
            count++;
        }
    }
    *outStart = (start < 0) ? 0 : start;
    *outCount = count;
}

static UiIconId icon_for_key(const char *key)
{
    if (!strcmp(key, "wled_host") || !strcmp(key, "wled_port"))        return ICON_WIFI;
    if (!strcmp(key, "update_frequency_hz"))                            return ICON_CLOCK;
    if (!strncmp(key, "led_count_", 10))                                 return ICON_LED_STRIP;
    if (!strcmp(key, "led_offset") || !strcmp(key, "led_direction"))    return ICON_LOOP;
    if (!strcmp(key, "led_start_corner"))                                return ICON_CORNER;
    if (!strcmp(key, "color_order"))                                     return ICON_GLOBE;
    if (!strcmp(key, "config_reload_check_seconds"))                    return ICON_REFRESH;
    if (!strcmp(key, "enabled"))                                        return ICON_ACTIVITY;   // [shell] enabled
    if (!strcmp(key, "shell_autoload"))                                 return ICON_LOOP;
    if (!strcmp(key, "shell_run_now"))                                  return ICON_ACTIVITY;
    if (!strcmp(key, "scan_depth"))                                      return ICON_FRAME;
    if (!strcmp(key, "auto_letterbox_enabled"))                          return ICON_FRAME;
    if (!strcmp(key, "auto_letterbox_threshold"))                        return ICON_MOON;
    if (!strcmp(key, "auto_letterbox_stability_frames") ||
        !strcmp(key, "auto_letterbox_check_interval_frames"))            return ICON_REFRESH;
    if (!strcmp(key, "brightness"))                                      return ICON_SUN;
    if (!strcmp(key, "saturation"))                                      return ICON_DROPLET;
    if (!strcmp(key, "gamma"))                                           return ICON_GAMMA;
    if (!strcmp(key, "black_level"))                                     return ICON_MOON;
    if (!strcmp(key, "white_level"))                                     return ICON_SUN_FILLED;
    if (!strcmp(key, "contrast"))                                        return ICON_SPLIT;
    if (!strcmp(key, "preset"))                                          return ICON_LEVELS;
    if (!strcmp(key, "preset_reset"))                                    return ICON_REFRESH;
    if (!strcmp(key, "smoothing_enabled"))                               return ICON_WAVES;
    if (!strcmp(key, "smoothing_preset"))                                return ICON_WAVES;
    if (!strcmp(key, "settling_time_ms"))                                return ICON_CLOCK;
    if (!strcmp(key, "dark_threshold"))                                  return ICON_MOON;
    if (!strcmp(key, "brightness_r"))                                    return ICON_SLIDER_R;
    if (!strcmp(key, "brightness_g"))                                    return ICON_SLIDER_G;
    if (!strcmp(key, "brightness_b"))                                    return ICON_SLIDER_B;
    if (!strcmp(key, "gamma_r") || !strcmp(key, "gamma_g") || !strcmp(key, "gamma_b")) return ICON_RING;
    return ICON_NONE;
}

static UiColor label_color_for_key(const char *key)
{
    if (!strcmp(key, "brightness_r") || !strcmp(key, "gamma_r")) return COL_CHAN_RED;
    if (!strcmp(key, "brightness_g") || !strcmp(key, "gamma_g")) return COL_CHAN_GREEN;
    if (!strcmp(key, "brightness_b") || !strcmp(key, "gamma_b")) return COL_CHAN_BLUE;
    UiColor none = { 0, 0, 0, 0 };
    return none;
}

// The two enum fields the blueprint draws as icon pills, rather than plain text inputs -- Colour order...
// More: docs/code-comments.md (companion-app/source/ui_screens.c:119)
static bool is_pill_enum(const char *key)
{
    return !strcmp(key, "led_start_corner") || !strcmp(key, "led_direction") || !strcmp(key, "preset");
}

// Fields the blueprint gives a fixed column width instead of letting
// them grow with the row -- everything else uses flex: 1 1 240px.
static bool fixed_width_for_key(const char *key, float *outBasis)
{
    if (!strcmp(key, "led_offset"))                 { *outBasis = 240.0f; return true; }
    if (!strcmp(key, "smoothing_enabled"))           { *outBasis = 240.0f; return true; }
    if (!strcmp(key, "auto_letterbox_enabled"))      { *outBasis = 240.0f; return true; }
    if (!strcmp(key, "config_reload_check_seconds")) { *outBasis = 300.0f; return true; }
    if (!strcmp(key, "enabled") || !strcmp(key, "shell_autoload")) { *outBasis = 300.0f; return true; }
    return false;
}

// Formats item's current value from cfg as display text.
// More: docs/code-comments.md (companion-app/source/ui_screens.c:140)
static const char *format_value(const MenuItem *item, const AmbientConfig *cfg, ValueBuf *vb)
{
    if (item->type == FIELD_BOOL) return NULL;
    if (item->type == FIELD_STRING) return (const char *)cfg + item->offset;

    int32_t v = settings_get_i32(cfg, item);
    if (item->type == FIELD_ENUM) {
        if (!strcmp(item->key, "led_start_corner")) return kCornerLabels[v & 3];
        if (!strcmp(item->key, "led_direction"))     return kDirLabels[v & 1];
        if (!strcmp(item->key, "color_order"))       return kOrderLabels[v % 6];
        if (!strcmp(item->key, "smoothing_preset"))  return kSmoothingPresetNames[smoothing_preset_index(cfg)];
        if (!strcmp(item->key, "preset"))            return kPresetNames[preset_active() % PRESET_COUNT];
        return (v >= 0 && v < item->enumCount) ? item->enumNames[v] : "?";
    }
    if (!strcmp(item->key, "gamma")) {
        static char gammaStr[16];
        snprintf(gammaStr, sizeof(gammaStr), "%.2f", kGammaPresets[v >= 0 && v < 8 ? v : 0]);
        return gammaStr;
    }
    if (item->unit != UNIT_RAW) {
        // Percent-style units: show the friendly value, never the raw
        // stored number (255 -> "100%"). Stored value is untouched.
        if (vb->n >= 24) return "";
        char *d = vb->s[vb->n++];
        settings_format_display(item, settings_to_display(item, v), d, 40);
        return d;
    }
    return vnum(vb, v);
}

// Per-group visual identity (accent colour, card-title icon) and how that group's fields wrap into...
// More: docs/code-comments.md (companion-app/source/ui_screens.c:173)
typedef struct {
    const char *group;
    UiIconId icon;
    int rowSizes[3];
    int rowCount;
    float row2MarginTop;        // applied between row 0 and row 1 (RGB balance's 22px gap)
    bool injectTotalAfterRow0;  // LED strip layout's "Physical strip total" line
} GroupLayout;

static const GroupLayout kGroupLayouts[] = {
    { "Preset",              ICON_LEVELS,      {2},    1, 0.0f,  false },
    { "WLED connection",     ICON_WIFI,        {3},    1, 0.0f,  false },
    { "LED strip layout",    ICON_LED_STRIP,   {4,4},  2, 0.0f,  true  },
    { "Shell feed",          ICON_ACTIVITY,    {3},    1, 0.0f,  false },
    { "Notifications",       ICON_ACTIVITY,    {1},    1, 0.0f,  false },
    { "Live reload",         ICON_REFRESH,     {1},    1, 0.0f,  false },
    { "Screen sampling",     ICON_FRAME,       {1},    1, 0.0f,  false },
    { "Auto letterbox",      ICON_FRAME,       {2},    1, 0.0f,  false },
    { "Colour",               ICON_LEVELS,      {6},    1, 0.0f,  false },
    { "Motion and darkness", ICON_WAVES,       {4},    1, 0.0f,  false },
    { "RGB balance",          ICON_SLIDERS_RGB, {3,3},  2, 22.0f, false },
};
#define GROUP_LAYOUT_COUNT ((int)(sizeof(kGroupLayouts) / sizeof(kGroupLayouts[0])))

static const GroupLayout *layout_for_group(const char *group)
{
    for (int i = 0; i < GROUP_LAYOUT_COUNT; i++)
        if (!strcmp(kGroupLayouts[i].group, group)) return &kGroupLayouts[i];
    return NULL;
}

// Card accent colours -- COL_* tokens are a UI-layer concept, so kept
// as a lookup here rather than folded into kGroupLayouts above.
static UiColor accent_for_group(const char *group)
{
    if (!strcmp(group, "LED strip layout")) return COL_AMBER;
    if (!strcmp(group, "Colour"))            return COL_AMBER;
    if (!strcmp(group, "RGB balance"))       return COL_CHAN_BLUE;
    return COL_CYAN;
}
static UiColor icon_color_for_group(const char *group)
{
    if (!strcmp(group, "RGB balance")) return COL_TEXT_LABEL;
    return accent_for_group(group);
}

int ui_screen_field_rows(UiScreenId screen, int rowStart[], int rowCount[], int maxRows)
{
    MenuScreen menuScreen = (screen == UI_SCREEN_SETUP) ? MENU_SCREEN_SETUP : MENU_SCREEN_CUSTOMIZE;
    int start, count;
    ui_screen_item_range(menuScreen, &start, &count);

    int rows = 0;
    int i = 0;
    while (i < count) {
        const char *group = kMenuItems[start + i].group;
        int groupStart = i;
        while (i < count && !strcmp(kMenuItems[start + i].group, group)) i++;
        int groupCount = i - groupStart;

        const GroupLayout *gl = layout_for_group(group);
        if (!gl) continue;

        int localIdx = 0;
        for (int r = 0; r < gl->rowCount && localIdx < groupCount && rows < maxRows; r++) {
            int n = gl->rowSizes[r];
            if (n > groupCount - localIdx) n = groupCount - localIdx;
            rowStart[rows] = groupStart + localIdx;
            rowCount[rows] = n;
            rows++;
            localIdx += n;
        }
    }
    return rows;
}

// Builds every card for one settings screen directly from kMenuItems.
// More: docs/code-comments.md (companion-app/source/ui_screens.c:253)
static int build_group_cards(MenuScreen screen, const AmbientConfig *cfg, int focus, ValueBuf *vb,
                              UiCard *cards, UiField *fp, UiFieldRow *rp)
{
    int start, count;
    ui_screen_item_range(screen, &start, &count);

    UiScreenId uiScreen = (screen == MENU_SCREEN_SETUP) ? UI_SCREEN_SETUP : UI_SCREEN_CUSTOMIZATION;
    int rowFieldStart[16], rowFieldCount[16];
    int totalRows = ui_screen_field_rows(uiScreen, rowFieldStart, rowFieldCount, 16);

    int ci = 0, fi = 0, ri = 0;
    int rowIdx = 0;
    while (rowIdx < totalRows) {
        const char *group = kMenuItems[start + rowFieldStart[rowIdx]].group;
        const MenuItem *first = &kMenuItems[start + rowFieldStart[rowIdx]];
        const GroupLayout *gl = layout_for_group(group);
        if (!gl) { printf("[ui] no GroupLayout for \"%s\" -- check kGroupLayouts\n", group); rowIdx++; continue; }

        int cardFirstRow = ri;
        int cardRowCount = 0;
        while (rowIdx < totalRows && !strcmp(kMenuItems[start + rowFieldStart[rowIdx]].group, group)) {
            int rowStart = fi;
            for (int k = 0; k < rowFieldCount[rowIdx]; k++) {
                int globalFocusIdx = rowFieldStart[rowIdx] + k;
                const MenuItem *item = &kMenuItems[start + globalFocusIdx];

                UiField field;
                memset(&field, 0, sizeof(field));
                field.labelIcon = icon_for_key(item->key);
                field.label = active_hen == HEN_PS4HEN && !strcmp(item->key, "shell_autoload") ? "Autoload unavailable" : item->label;
                field.labelColor = label_color_for_key(item->key);
                field.focused = (focus == globalFocusIdx);

                float basis = 0.0f;
                bool fixed = fixed_width_for_key(item->key, &basis);
                field.basis = basis;
                field.fixed = fixed;

                if (item->type == FIELD_BOOL) {
                    field.kind = UI_FIELD_TOGGLE;
                    field.toggleOn = !(active_hen == HEN_PS4HEN && !strcmp(item->key, "shell_autoload")) && settings_get_i32(cfg, item) != 0;
                } else if (item->type == FIELD_ACTION) {
                    // Two actions: the Shell feed's "send the Ambilight payload now" button, and the preset reset (its...
                    // More: docs/code-comments.md (companion-app/source/ui_screens.c:298)
                    field.kind = UI_FIELD_BUTTON;
                    field.valueIcon = field.labelIcon;
                    field.armed = !strcmp(item->key, "preset_reset") && preset_reset_is_armed();
                    if (vb->n < 24) {
                        char *d = vb->s[vb->n++];
                        if (!strcmp(item->key, "shell_run_now"))
                            snprintf(d, 40, "%s", shell_start_label());
                        else if (!settings_action_text(item, preset_reset_is_armed(), preset_active(), d, 40))
                            snprintf(d, 40, "%s", item->label);
                        field.value = d;
                    }
                } else if (item->type == FIELD_ENUM && is_pill_enum(item->key)) {
                    field.kind = UI_FIELD_PILL;
                    field.value = format_value(item, cfg, vb);
                    field.valueIcon = field.labelIcon;
                } else {
                    field.kind = UI_FIELD_INPUT;
                    field.value = format_value(item, cfg, vb);
                }

                fp[fi++] = field;
            }
            // Row index within THIS card (0-based) decides whether the group's row2MarginTop applies...
            // More: docs/code-comments.md (companion-app/source/ui_screens.c:323)
            rp[ri++] = (UiFieldRow){ &fp[rowStart], rowFieldCount[rowIdx],
                                      (cardRowCount == 1) ? gl->row2MarginTop : 0.0f };
            cardRowCount++;
            rowIdx++;
        }

        int totalAfterRow = -1;
        static char totalLabelBuf[32];
        static char totalValueBuf[32];
        const char *totalLabel = NULL, *totalValue = NULL;
        if (gl->injectTotalAfterRow0) {
            totalAfterRow = 0;
            int total = (int)(cfg->ledCountTop + cfg->ledCountRight + cfg->ledCountBottom + cfg->ledCountLeft);
            snprintf(totalLabelBuf, sizeof(totalLabelBuf), "Physical strip total: ");
            snprintf(totalValueBuf, sizeof(totalValueBuf), "%d LEDs", total);
            totalLabel = totalLabelBuf;
            totalValue = totalValueBuf;
        }

        cards[ci++] = (UiCard){
            accent_for_group(group), gl->icon, icon_color_for_group(group),
            group, first->groupDesc,
            &rp[cardFirstRow], cardRowCount,
            totalAfterRow, totalLabel, totalValue
        };
    }

    return ci;
}

// Help Static prose, not data-driven from kMenuItems like Set up/ Customization are -- there's nothing...
// More: docs/code-comments.md (companion-app/source/ui_screens.c:356)
#define HELP_CARD_COUNT 6

static void help_cards_init(UiCard out[HELP_CARD_COUNT])
{
    out[0] = (UiCard){ COL_CYAN, ICON_DOWNLOAD, COL_CYAN, "Getting started",
        "Install ps4_ambient_light.prx from Home -- "
        "the button there reads Install, Update or Enable depending on "
        "what's already on the console. From there, Set up connects WLED "
        "and describes your physical strip, and Customization tunes how "
        "captured colours look. Test strip on Home sends live colours to "
        "your strip so you can check it before starting a game. Test strip "
        "only appears once nothing on Home is waiting to be installed or updated. "
        "Update notices from the game plugin and Shell Feed appear even when routine notifications are off. Open PS4 Ambilight to install updates.",
        NULL, 0, -1, NULL, NULL };

    out[1] = (UiCard){ COL_AMBER, ICON_WIFI, COL_AMBER, "Set up your strip",
        "Under WLED connection, enter your WLED controller's IPv4 address "
        "and UDP port (DDP defaults to 4048). Under LED strip layout, set "
        "how many LEDs run along each edge, which corner the strip starts "
        "from, which direction it runs, and colour order -- these have to "
        "match how the strip is physically wired, not just how many LEDs "
        "you own. Live reload controls how often the plugin re-reads this "
        "file while a game is running, so changes apply without closing it.",
        NULL, 0, -1, NULL, NULL };

    out[2] = (UiCard){ COL_AMBER, ICON_LEVELS, COL_AMBER, "Tune the picture",
        "Screen sampling's edge depth sets how many pixels around each "
        "sample point are averaged. Auto "
        "letterbox finds black bars on its own and insets sampling to "
        "stay off them -- it's the only capture inset, so there's no "
        "manual margin to raise; raise its threshold if real bars aren't "
        "pure black. Colour shapes brightness, saturation, gamma and "
        "black/white levels. Motion and darkness controls transition "
        "smoothing and how the strip behaves in very dark scenes. RGB "
        "balance calibrates each channel separately, for a strip or TV "
        "with an off white point.",
        NULL, 0, -1, NULL, NULL };

    out[3] = (UiCard){ COL_CYAN, ICON_LOOP, COL_CYAN, "Shell feed (optional)",
        active_hen == HEN_PS4HEN ?
        "Captures Home, system menus and compatible homebrew. Enable Shell feed in Set up and complete any installation or repair from Home. Ambilight installs ps4_shell_feed.prx only. Send ps4-ambilight.bin yourself using an external payload sender, such as a computer. Repeat after reboot. "
        "Use supported firmware; see shell-feed/docs/support-matrix.md in the repo." :
        active_hen == HEN_NEXHEN ?
        "Captures Home, system menus and compatible homebrew. Enable Shell feed in Set up, complete any installation or repair from Home, then select Start Shell feed. If BinLoader is disabled, Ambilight can enable it for you. Autoload at boot is optional. Use supported firmware; see shell-feed/docs/support-matrix.md in the repo." :
        "Captures Home, system menus and compatible homebrew. Enable Shell feed in Set up, complete any installation or repair from Home, then select Start Shell feed if needed. If Ambilight notifies you that the Payload Server is disabled or unavailable, enable it under GoldHEN > Server Settings > Payload Server, return and retry. Autoload at boot is optional. Use supported firmware; see shell-feed/docs/support-matrix.md in the repo.",
        NULL, 0, -1, NULL, NULL };

    out[4] = (UiCard){ COL_CYAN, ICON_HELP, COL_CYAN, "Controls",
        "D-Pad moves between fields and cards, and scrolls this screen. "
        "Cross selects a highlighted item, opens the on-screen keyboard "
        "for a text field, or cycles an enum value one step. L1/R1 nudge "
        "a focused number up or down directly, without opening the "
        "keyboard -- the fast way to walk a value across its full range. "
        "Circle goes back a screen. Options saves and quits from Home.",
        NULL, 0, -1, NULL, NULL };

    out[5] = (UiCard){ COL_WARN, ICON_WARNING, COL_WARN, "Troubleshooting",
        active_hen == HEN_GOLDHEN ?
        "If Home says the plugin loader is off, close this app and enable it under GoldHEN Plugin Settings. "
        "Strip stays dark: check WLED host/port and network. Wrong colours: check start corner, direction and colour order. Update the plugin if lights stay on after quitting. " :
        active_hen == HEN_NEXHEN ?
        "Check plugin installation on Home and plugin rules in NexHEN Toolbox. Non-CUSA homebrew may not receive the game plugin. "
        "Strip stays dark: check WLED host/port and network. Wrong colours: check start corner, direction and colour order. Update the plugin if lights stay on after quitting. " :
        "Check plugin installation on Home and ps4HEN plugin configuration. For Shell feed, send the payload externally. "
        "Strip stays dark: check WLED host/port and network. Wrong colours: check start corner, direction and colour order. Update the plugin if lights stay on after quitting.",
        NULL, 0, -1, NULL, NULL };
}

static float help_content_height(const UiFonts *f)
{
    UiCard cards[HELP_CARD_COUNT];
    help_cards_init(cards);

    float h = 0.0f;
    for (int i = 0; i < HELP_CARD_COUNT; i++) {
        if (i) h += CARD_GAP;
        h += ui_card_height(f, &cards[i], CONTENT_W);
    }
    // Clears the back-hint bar (96px) plus the same margin above it
    // that the settings screens leave above their taller save bar.
    h += 40.0f + 96.0f;
    return h;
}


// ---- Scroll layer cache: cards are painted once into a tall transparent layer and the visible slice is composited each frame;
// a card repaints only when its signature changes (or it first scrolls into view), so a focus move repaints at most two.

#define SC_MAX_CARDS 8

struct UiScreenCache {
    UiCanvas *layer;
    UiScreenId screen;
    bool layoutValid;
    int n;
    float y[SC_MAX_CARDS], h[SC_MAX_CARDS];
    uint32_t sig[SC_MAX_CARDS];      // signature of what is painted in the layer; 0 = nothing painted
    // Last measured height per signature, so an unchanged card is not re-measured every frame.
    uint32_t hSig[SC_MAX_CARDS];
    float hVal[SC_MAX_CARDS];
};

UiScreenCache *ui_screen_cache_create(void) { return (UiScreenCache *)calloc(1, sizeof(UiScreenCache)); }

void ui_screen_cache_destroy(UiScreenCache *sc)
{
    if (!sc) return;
    ui_canvas_destroy(sc->layer);
    free(sc);
}

void ui_screen_cache_invalidate(UiScreenCache *sc)
{
    if (!sc) return;
    sc->layoutValid = false;
}

// Brings the layer in line with `cards`, painting only cards that intersect the visible rows...
// [srcY, srcY + CONTENT_H). Returns false if the layer can't be used (allocation failed).
static bool scroll_layer_sync(UiScreenCache *sc, const UiFonts *f, UiScreenId screen,
                              const UiCard *cards, int n, int srcY)
{
    if (n > SC_MAX_CARDS) return false;

    uint32_t sig[SC_MAX_CARDS];
    float y[SC_MAX_CARDS], h[SC_MAX_CARDS];
    float cy = 0.0f;
    for (int i = 0; i < n; i++) {
        sig[i] = ui_card_signature(&cards[i]);
        bool known = (sc->hSig[i] == sig[i]);
        h[i] = known ? sc->hVal[i] : ui_card_height(f, &cards[i], CONTENT_W);
        sc->hSig[i] = sig[i]; sc->hVal[i] = h[i];
        y[i] = cy;
        cy += h[i] + CARD_GAP;
    }
    int needH = (int)ceilf(cy) + 8;

    bool relayout = !sc->layoutValid || sc->screen != screen || sc->n != n;
    for (int i = 0; !relayout && i < n; i++)
        if (sc->y[i] != y[i] || sc->h[i] != h[i]) relayout = true;

    if (!sc->layer || sc->layer->h < needH) {
        ui_canvas_destroy(sc->layer);
        sc->layer = ui_canvas_create_layer((int)PAGE_W, needH + 256);   // headroom: growth won't realloc each time
        if (!sc->layer) return false;
        relayout = true;
    }
    if (relayout) {
        ui_layer_clear_rows(sc->layer, 0, sc->layer->h);
        memset(sc->sig, 0, sizeof(sc->sig));
        sc->screen = screen; sc->n = n; sc->layoutValid = true;
        for (int i = 0; i < n; i++) { sc->y[i] = y[i]; sc->h[i] = h[i]; }
    }

    UiCanvas *lc = sc->layer;
    ui_clip_reset(lc);
    for (int i = 0; i < n; i++) {
        if (y[i] + h[i] < (float)srcY - 2.0f || y[i] > (float)(srcY + (int)CONTENT_H) + 2.0f) continue;
        if (sc->sig[i] == sig[i]) continue;
        // The gap between cards is 20px, so a 8px margin can't touch a neighbour.
        ui_layer_clear_rows(lc, (int)floorf(y[i]) - 8, (int)ceilf(y[i] + h[i]) + 8);
        ui_card_draw(lc, f, &cards[i], PAGE_MARGIN_X, y[i], CONTENT_W);
        sc->sig[i] = sig[i];
    }
    return true;
}

// Draws the cards for one scrolling screen, from the layer if there is one, else directly.
static void draw_card_stack(UiCanvas *c, const UiFonts *f, UiScreenCache *sc, UiScreenId screen,
                            const UiCard *cards, int n, float scrollY)
{
    if (sc) {
        int srcY = (int)floorf(scrollY + 0.5f);
        if (srcY < 0) srcY = 0;
        if (scroll_layer_sync(sc, f, screen, cards, n, srcY)) {
            // Layer row r lands on screen row CONTENT_TOP - srcY + r, so the slice starts at srcY.
            ui_layer_composite(c, sc->layer, srcY, (int)CONTENT_TOP, (int)CONTENT_H);
            return;
        }
    }
    ui_clip_push(c, ui_rect(0.0f, CONTENT_TOP, PAGE_W, CONTENT_H));
    float y = CONTENT_TOP - scrollY;
    for (int i = 0; i < n; i++) {
        float h = ui_card_height(f, &cards[i], CONTENT_W);
        if (y + h > CONTENT_TOP - 40.0f && y < CONTENT_TOP + CONTENT_H + 40.0f)
            ui_card_draw(c, f, &cards[i], PAGE_MARGIN_X, y, CONTENT_W);
        y += h + CARD_GAP;
    }
    ui_clip_pop(c);
}

static void render_help_screen(UiCanvas *c, const UiFonts *f, const UiState *st, UiScreenCache *sc)
{
    ui_draw_scene(c);
    // The version line also says when a newer app is out, since Help is where people look for the version.
    char helpSub[200];
    if (st->appUpdateVersion[0])
        snprintf(helpSub, sizeof(helpSub),
                 "Setup steps, controls and fixes for common problems, in one place. App version " APP_VERSION
                 ". Version %s is available.", st->appUpdateVersion);
    else
        snprintf(helpSub, sizeof(helpSub),
                 "Setup steps, controls and fixes for common problems, in one place. App version " APP_VERSION ".");
    ui_page_header(c, f, "Help", helpSub);

    UiCard cards[HELP_CARD_COUNT];
    help_cards_init(cards);

    // .content { top:236px; height:844px; overflow-y:auto } -- same viewport the settings screens scroll within.
    draw_card_stack(c, f, sc, UI_SCREEN_HELP, cards, HELP_CARD_COUNT, st->scrollY);

    // A plain hint bar, not the settings screens' save bar -- Help has
    // nothing to save, just somewhere to scroll back from.
    {
        float barH = 96.0f;
        float barY = PAGE_H - barH;
        ui_fill_rect(c, ui_rect(0.0f, barY, PAGE_W, barH), COL_BG0);
        ui_fill_rect(c, ui_rect(0.0f, barY, PAGE_W, 1.0f), COL_PANEL_BORDER);

        float hintsTop = barY + (barH - ui_hint_row_line_height(f)) * 0.5f;
        float hintsBase = hintsTop + ui_hint_row_baseline_above(f);
        UiHintItem hints[3] = {
            { "D-Pad", "scroll" },
            { "\xE2\x96\xB3", "QR code" },
            { "\xE2\x97\x8B", "back" },
        };
        ui_draw_hint_row(c, f, PAGE_MARGIN_X, hintsBase, hints, 3);
    }
}

// Help -> QR popup (Triangle) A dim backdrop over whatever Help already drew, plus one centered panel...
// More: docs/code-comments.md (companion-app/source/ui_screens.c:510)
static void render_qr_modal(UiCanvas *c, const UiFonts *f)
{
    // Backdrop -- same idea as a CSS position:fixed dimmer, just a flat rect the size of the page at low...
    // More: docs/code-comments.md (companion-app/source/ui_screens.c:523)
    ui_fill_rect(c, ui_rect(0.0f, 0.0f, PAGE_W, PAGE_H), ui_rgba(0, 0, 0, 0.72f));

    int qrSize = help_qr_size();
    if (qrSize <= 0) {
        // help_qr_init() failed (see main.c's startup check) -- rather than draw an empty panel that looks...
        // More: docs/code-comments.md (companion-app/source/ui_screens.c:530)
        float pw = 720.0f, ph = 220.0f;
        UiRect p = ui_rect((PAGE_W - pw) * 0.5f, (PAGE_H - ph) * 0.5f, pw, ph);
        ui_fill_round_rect(c, p, ui_radius_all(RADIUS_PANEL), COL_PANEL_BG);
        ui_stroke_round_rect(c, p, ui_radius_all(RADIUS_PANEL), 1.0f, COL_PANEL_BORDER);
        float ty = p.y + 40.0f;
        ui_text_draw_box(c, f->cardTitle, p.x + 32.0f, ty, 0.0f, "Couldn't build QR code", COL_TEXT_HEADING);
        ty += ui_font_line_normal(f->cardTitle) + 16.0f;
        ui_text_draw_box(c, f->note, p.x + 32.0f, ty, 0.0f, "Visit the URL below instead:", COL_TEXT_BODY);
        ty += ui_font_line_normal(f->note) + 12.0f;
        ui_text_draw_box(c, f->monoStatus, p.x + 32.0f, ty, 0.0f, HELP_QR_URL, COL_CYAN);
        return;
    }

    // Each module drawn at a fixed on-screen size rather than stretching to fill some target box -- at...
    // More: docs/code-comments.md (companion-app/source/ui_screens.c:546)
    const float moduleSize = 8.0f;
    float qrPx = (float)qrSize * moduleSize;

    float pw = qrPx + 96.0f;
    float ph = qrPx + 96.0f + 120.0f; // + title/instructions above, URL below
    UiRect p = ui_rect((PAGE_W - pw) * 0.5f, (PAGE_H - ph) * 0.5f, pw, ph);

    ui_fill_round_rect(c, p, ui_radius_all(RADIUS_PANEL), COL_PANEL_BG);
    ui_stroke_round_rect(c, p, ui_radius_all(RADIUS_PANEL), 1.0f, COL_PANEL_BORDER_STRONG);

    float ty = p.y + 36.0f;
    ui_text_draw_box(c, f->cardTitle, p.x + 48.0f, ty, 0.0f, "Scan for the full guide", COL_TEXT_HEADING);
    ty += ui_font_line_normal(f->cardTitle) + 10.0f;
    ui_text_draw_box(c, f->note, p.x + 48.0f, ty, 0.0f,
        "Opens this project's README on GitHub.",
        COL_TEXT_BODY);

    // QR itself -- a plain white square behind it first (most scanners expect light modules to actually be...
    // More: docs/code-comments.md (companion-app/source/ui_screens.c:569)
    float qrTop = p.y + 118.0f;
    float qrX = p.x + (pw - qrPx) * 0.5f;
    ui_fill_rect(c, ui_rect(qrX, qrTop, qrPx, qrPx), ui_rgb(255, 255, 255));
    for (int y = 0; y < qrSize; y++) {
        for (int x = 0; x < qrSize; x++) {
            if (!help_qr_module(x, y)) continue;
            ui_fill_rect_fast(c,
                ui_rect(qrX + (float)x * moduleSize, qrTop + (float)y * moduleSize, moduleSize, moduleSize),
                ui_rgb(0x0b, 0x0c, 0x0e)); // COL_BG0 -- reads on camera better than pure black on some sensors
        }
    }

    float urlY = qrTop + qrPx + 28.0f;
    float urlW = ui_text_width(f->monoStatus, HELP_QR_URL);
    ui_text_draw_box(c, f->monoStatus, p.x + (pw - urlW) * 0.5f, urlY, 0.0f, HELP_QR_URL, COL_TEXT_LABEL);

    // Hint bar for the modal itself, bottom of the page -- same slot
    // Help's own hint bar uses, since the modal fully covers it.
    {
        float barH = 96.0f;
        float barY = PAGE_H - barH;
        ui_fill_rect(c, ui_rect(0.0f, barY, PAGE_W, barH), COL_BG0);
        ui_fill_rect(c, ui_rect(0.0f, barY, PAGE_W, 1.0f), COL_PANEL_BORDER);

        float hintsTop = barY + (barH - ui_hint_row_line_height(f)) * 0.5f;
        float hintsBase = hintsTop + ui_hint_row_baseline_above(f);
        UiHintItem hints[1] = {
            { "\xE2\x9C\x95 / \xE2\x97\x8B", "close" },
        };
        ui_draw_hint_row(c, f, PAGE_MARGIN_X, hintsBase, hints, 1);
    }
}

// Settings-screen shell
// More: docs/code-comments.md (companion-app/source/ui_screens.c:605)

static int build_cards(const AmbientConfig *cfg, const UiState *st, UiScreenId screen, ValueBuf *vb,
                        UiCard *cards, UiField *fp, UiFieldRow *rp)
{
    MenuScreen menuScreen = (screen == UI_SCREEN_SETUP) ? MENU_SCREEN_SETUP : MENU_SCREEN_CUSTOMIZE;
    return build_group_cards(menuScreen, cfg, st->focusField, vb, cards, fp, rp);
}

float ui_screen_content_height(const UiFonts *f, const AmbientConfig *cfg, UiScreenId screen)
{
    if (screen == UI_SCREEN_HELP) return help_content_height(f);

    UiCard cards[8]; UiField fields[32]; UiFieldRow rows[12];
    ValueBuf vb; vb.n = 0;
    UiState st; memset(&st, 0, sizeof(st)); st.focusField = -1;

    int n = build_cards(cfg, &st, screen, &vb, cards, fields, rows);
    float h = 0.0f;
    for (int i = 0; i < n; i++) {
        if (i) h += CARD_GAP;
        h += ui_card_height(f, &cards[i], CONTENT_W);
    }
    // .content-inner padding-bottom: clears the save bar (now 156px, up from 120px, to fit the hint row)...
    // More: docs/code-comments.md (companion-app/source/ui_screens.c:630)
    h += 226.0f;
    return h;
}

bool ui_screen_focus_bounds(const UiFonts *f, const AmbientConfig *cfg, UiScreenId screen,
                             int fieldIndex, float *outTop, float *outBottom)
{
    if (fieldIndex < 0) return false;

    UiCard cards[8]; UiField fields[32]; UiFieldRow rows[12];
    ValueBuf vb; vb.n = 0;
    UiState st; memset(&st, 0, sizeof(st)); st.focusField = -1; st.screen = screen;

    int n = build_cards(cfg, &st, screen, &vb, cards, fields, rows);
    float y = CONTENT_TOP;
    int seen = 0;
    for (int i = 0; i < n; i++) {
        for (int r = 0; r < cards[i].rowCount; r++) {
            int cnt = cards[i].rows[r].count;
            if (fieldIndex < seen + cnt) {
                float ry, rh;
                if (!ui_card_row_offset(f, &cards[i], r, &ry, &rh)) return false;
                *outTop = y + ry;
                *outBottom = y + ry + rh;
                return true;
            }
            seen += cnt;
        }
        y += ui_card_height(f, &cards[i], CONTENT_W) + CARD_GAP;
    }
    return false;
}

static void render_settings_screen(UiCanvas *c, const UiFonts *f, const AmbientConfig *cfg,
                                    const UiState *st, const char *title, const char *subtitle,
                                    UiScreenCache *sc)
{
    ui_draw_scene(c);
    ui_page_header(c, f, title, subtitle);

    UiCard cards[8]; UiField fields[32]; UiFieldRow rows[12];
    ValueBuf vb; vb.n = 0;
    int n = build_cards(cfg, st, st->screen, &vb, cards, fields, rows);

    // .content { top:236px; height:844px; overflow-y:auto }
    draw_card_stack(c, f, sc, st->screen, cards, n, st->scrollY);

    {
        // .save-bar -- shared by Set up and Customization, not Customization-only.
        // More: docs/code-comments.md (companion-app/source/ui_screens.c:688)
        float barH = 156.0f;
        float barY = PAGE_H - barH;
        ui_fill_rect(c, ui_rect(0.0f, barY, PAGE_W, barH), COL_BG0);
        ui_fill_rect(c, ui_rect(0.0f, barY, PAGE_W, 1.0f), COL_PANEL_BORDER);

        float noteBoxTop = barY + 36.0f;
        ui_text_draw_box(c, f->note, PAGE_MARGIN_X, noteBoxTop, 0.0f,
                          st->settingsHint[0] ? st->settingsHint : "Changes apply after saving.",
                          st->settingsHint[0] ? COL_WARN : COL_TEXT_BODY);

        float hintsTop = noteBoxTop + ui_font_line_normal(f->note) + 12.0f;
        float hintsBase = hintsTop + ui_hint_row_baseline_above(f);
        UiHintItem hints[4] = {
            { "L1/R1", "nudge value" },
            { "\xE2\x9C\x95", "edit / cycle" },
            { "\xE2\x96\xA1", "quick save" },
            { "\xE2\x97\x8B", "back" },
        };
        ui_draw_hint_row(c, f, PAGE_MARGIN_X, hintsBase, hints, 4);

        // .save-btn -- a solid amber fill, same as the blueprint, always, EXCEPT for two states layered on...
        // More: docs/code-comments.md (companion-app/source/ui_screens.c:714)
        bool showConfirm = st->saveJustConfirmed;
        const char *label = showConfirm ? "Saved!"
                           : (st->screen == UI_SCREEN_SETUP) ? "Save setup" : "Save customization";
        UiIconId icon = showConfirm ? ICON_CHECK : ICON_SAVE;

        float tw = ui_text_width(f->btn, label);
        float bw = 28.0f * 2.0f + 20.0f + 12.0f + tw;
        float bh = 18.0f * 2.0f + fmaxf(20.0f, ui_font_line_normal(f->btn));
        float bx = PAGE_W - PAGE_MARGIN_X - bw;
        float by = barY + (barH - bh) * 0.5f;
        UiRect btnRect = ui_rect(bx, by, bw, bh);

        // Derived from the schema, same as main.c's navigation -- NOT a hardcoded count.
        // More: docs/code-comments.md (companion-app/source/ui_screens.c:739)
        int screenFieldStart = 0, screenFieldCount = 0;
        ui_screen_item_range((st->screen == UI_SCREEN_SETUP) ? MENU_SCREEN_SETUP : MENU_SCREEN_CUSTOMIZE,
                             &screenFieldStart, &screenFieldCount);
        bool saveFocused = !showConfirm && (st->focusField >= screenFieldCount);

        UiColor fill = showConfirm ? COL_OK : (saveFocused ? COL_AMBER_BRIGHT : COL_AMBER);
        ui_fill_round_rect(c, btnRect, ui_radius_all(RADIUS_INPUT), fill);
        ui_icon_draw(c, icon, bx + 28.0f, by + (bh - 20.0f) * 0.5f, 20.0f, COL_ON_AMBER);
        ui_text_draw_box(c, f->btn, bx + 28.0f + 20.0f + 12.0f,
                          by + (bh - ui_font_line_normal(f->btn)) * 0.5f, 0.0f, label, COL_ON_AMBER);
        if (saveFocused) ui_focus_ring(c, btnRect, ui_radius_all(RADIUS_INPUT), 5.0f, 3.0f, COL_TEXT_HEADING);
    }

    led_frame_draw(c, st->ledSlots, st->ledSlotCount, st->ledColors, st->ledColorCount);
}

// Home
// More: docs/code-comments.md (companion-app/source/ui_screens.c:760)

void ui_render_credit(UiCanvas *c, const UiFonts *f);

// Home banners and button (plugin + shell feed) With the shell feed off, Home draws ONE banner (the...
// More: docs/code-comments.md (companion-app/source/ui_screens.c:766)

// Splits `text` into at most two lines that each fit `maxW`, breaking at spaces. A second
// line that still doesn't fit is cut short with "...". ASCII only, which every string here is.
static void fit_two_lines(UiFont *font, const char *text, float maxW,
                          char *l1, size_t n1, char *l2, size_t n2)
{
    l1[0] = l2[0] = '\0';
    if (ui_text_width(font, text) <= maxW) { snprintf(l1, n1, "%s", text); return; }

    size_t len = strlen(text), cut = 0;
    char probe[256];
    for (size_t i = 1; i <= len && i < sizeof(probe); i++) {
        if (text[i] != ' ' && text[i] != '\0') continue;
        memcpy(probe, text, i); probe[i] = '\0';
        if (ui_text_width(font, probe) <= maxW) cut = i; else break;
    }
    if (cut == 0) cut = (len < n1 - 1) ? len : n1 - 1;       // one unbreakable word: hard cut
    snprintf(l1, n1, "%.*s", (int)cut, text);

    const char *rest = text + cut;
    while (*rest == ' ') rest++;
    snprintf(l2, n2, "%s", rest);
    if (ui_text_width(font, l2) > maxW) {
        size_t m = strlen(l2);
        while (m > 3) {
            m--;
            l2[m] = '\0';
            char tmp[260]; snprintf(tmp, sizeof(tmp), "%s...", l2);
            if (ui_text_width(font, tmp) <= maxW) { snprintf(l2, n2, "%s", tmp); break; }
        }
    }
}

static void draw_banner(UiCanvas *c, const UiFonts *f, UiRect b, UiColor accent,
                        const char *title, const char *desc, bool compact)
{
    float h2h = ui_font_line_normal(f->cardTitle);
    float ph = 1.55f * 15.0f;
    float block = h2h + 6.0f + ph * (compact ? 2.0f : 1.0f);
    float padX = compact ? 28.0f : 40.0f;
    float padY = compact ? (b.h - 2.0f - block) * 0.5f : 32.0f;

    ui_fill_round_rect(c, b, ui_radius_all(RADIUS_PANEL), COL_PANEL_BG);
    ui_stroke_round_rect(c, b, ui_radius_all(RADIUS_PANEL), 1.0f, COL_PANEL_BORDER);
    ui_clip_push(c, ui_rect(b.x, b.y, 3.0f, b.h));
    ui_stroke_round_rect(c, b, ui_radius_all(RADIUS_PANEL), 3.0f, accent);
    ui_clip_pop(c);

    float cx = b.x + 3.0f + padX;
    float cy = b.y + 1.0f + padY;

    // .dot with its 4px box-shadow halo
    float dcx = cx + 6.0f, dcy = cy + block * 0.5f;
    ui_fill_circle(c, dcx, dcy, 10.0f, ui_fade(accent, 0.16f));
    ui_fill_circle(c, dcx, dcy, 6.0f, accent);

    float tx = cx + 12.0f + 22.0f;
    ui_text_draw_box(c, f->cardTitle, tx, cy, 0.0f, title, COL_TEXT_HEADING);
    float dy = cy + h2h + 6.0f;
    if (!compact) {
        ui_text_draw_box(c, f->monoBanner, tx, dy, ph, desc, COL_TEXT_BODY);
    } else {
        char l1[200], l2[200];
        float maxW = (b.x + b.w) - 1.0f - padX - tx;
        fit_two_lines(f->monoBanner, desc, maxW, l1, sizeof(l1), l2, sizeof(l2));
        ui_text_draw_box(c, f->monoBanner, tx, dy, ph, l1, COL_TEXT_BODY);
        if (l2[0]) ui_text_draw_box(c, f->monoBanner, tx, dy + ph, ph, l2, COL_TEXT_BODY);
    }
}

static void plugin_banner_text(PluginLoaderState loader, UiInstallState install,
                               UiColor *accent, const char **title, const char **desc)
{
    if (loader == LOADER_OFF) {     // outranks the plugin's own state: nothing loads while it is off
        *accent = COL_WARN;
        *title = "Plugin loader is off";
        *desc = "No plugin loads while it is off. Close this app, then tick Settings > GoldHEN > Plugin Settings > Enable Plugins Loader.";
        return;
    }
    switch (install) {
        case UI_INSTALL_NONE:
            *accent = COL_TEXT_BODY;
            *title = "Plugin not installed";
            *desc = "Install ps4_ambient_light.prx to enable ambient lighting.";
            break;
        case UI_INSTALL_UPDATE:
            *accent = COL_WARN;
            *title = "Update available";
            *desc = "A newer version of ps4_ambient_light.prx is ready.";
            break;
        case UI_INSTALL_DISABLED:
            *accent = COL_WARN;
            *title = "Plugin disabled";
            *desc = "ps4_ambient_light.prx is installed, but not active in plugins.ini.";
            break;
        default:
            *accent = COL_OK;
            *title = "Plugin installed";
            *desc = "ps4_ambient_light.prx is registered and up to date.";
            break;
    }
}

// "the Ambilight payload", "ps4_shell_feed.prx" or "the Ambilight payload and ps4_shell_feed.prx", for a SHELL_BIT_* mask.
static void shell_file_names(int mask, char *out, size_t n)
{
    if ((mask & SHELL_BIT_PAYLOAD) && (mask & SHELL_BIT_PRX)) snprintf(out, n, "the Ambilight payload and ps4_shell_feed.prx");
    else if (mask & SHELL_BIT_PAYLOAD)                         snprintf(out, n, "the Ambilight payload");
    else                                                       snprintf(out, n, "ps4_shell_feed.prx");
}

static void shell_banner_text(const UiState *st, const AmbientConfig *cfg, UiColor *accent,
                              const char **title, char *desc, size_t dn)
{
    char names[96];
    switch (st->shell.state) {
        case SHELL_NOT_INSTALLED:
            *accent = COL_TEXT_BODY;
            *title = "Shell feed not installed";
            snprintf(desc, dn, active_hen == HEN_PS4HEN ? "Needs ps4_shell_feed.prx. Press the button to install it." : "Needs the Ambilight payload and ps4_shell_feed.prx. Press the button to install both.");
            break;
        case SHELL_INCOMPLETE:
            *accent = COL_WARN;
            *title = "Shell feed needs repair";
            shell_file_names(st->shell.missingMask, names, sizeof(names));
            snprintf(desc, dn, "Missing: %s. Press the button to restore %s.", names,
                     st->shell.missing > 1 ? "them" : "it");
            break;
        case SHELL_UPDATE_AVAILABLE:
            *accent = COL_WARN;
            *title = "Shell feed update available";
            shell_file_names(st->shell.updateMask, names, sizeof(names));
            snprintf(desc, dn, "A newer build of %s is ready. Press the button to update.", names);
            break;
        default:
            *accent = COL_OK;
            if (st->shellFeedRunning) {
                *title = "Shell feed running";
                snprintf(desc, dn, cfg->shellAutoload
                         ? "Ambilight payload is running. Autoload at boot is on."
                         : "Ambilight payload is running. Launch it again after a reboot if needed.");
            } else if (st->shellFeedStarting) {
                *title = "Shell feed starting";
                snprintf(desc, dn, "Waiting for Shell feed to become ready.");
            } else {
                *title = "Shell feed installed";
                snprintf(desc, dn, active_hen == HEN_PS4HEN ? "PRX installed. Send the Ambilight payload externally." : cfg->shellAutoload
                         ? "Ambilight payload and ps4_shell_feed.prx are in place. Autoload at boot is on."
                         : "Ambilight payload and ps4_shell_feed.prx are in place. Start Shell feed below.");
            }
            break;
    }
}

static void home_cta_label(const UiState *st, const HomePlan *plan, char *label, size_t n,
                           UiIconId *icon, UiColor *fill)
{
    *fill = COL_AMBER;
    switch (plan->cta) {
        case CTA_LOADER_OFF:     snprintf(label, n, "Close app to turn on plugin loader"); *icon = ICON_REFRESH; return;
        case CTA_INSTALL_PLUGIN: snprintf(label, n, "Install plugin");       *icon = ICON_DOWNLOAD; return;
        case CTA_UPDATE_PLUGIN:  snprintf(label, n, "Update plugin");        *icon = ICON_REFRESH;  return;
        case CTA_ENABLE_PLUGIN:  snprintf(label, n, "Enable plugin");        *icon = ICON_REFRESH;  return;
        case CTA_INSTALL_SHELL:  snprintf(label, n, "Install shell feed");   *icon = ICON_DOWNLOAD; return;
        case CTA_REPAIR_SHELL:   snprintf(label, n, "Repair shell feed");    *icon = ICON_REFRESH;  return;
        case CTA_UPDATE_SHELL:   snprintf(label, n, "Update shell feed");    *icon = ICON_REFRESH;  return;
        case CTA_INSTALL_ALL:    snprintf(label, n, "Install all (%d)", plan->pending); *icon = ICON_DOWNLOAD; return;
        case CTA_UPDATE_ALL:     snprintf(label, n, "Update all (%d)", plan->pending);  *icon = ICON_REFRESH;  return;
        default: break;
    }
    if (active_hen != HEN_PS4HEN && !st->testRunning && st->shell.state == SHELL_OK && !st->shellFeedRunning) {
        snprintf(label, n, "%s", shell_start_label()); *icon = ICON_ACTIVITY; return;
    }
    if (st->testRunning) { snprintf(label, n, "Stop test");  *icon = ICON_STOP;     *fill = COL_CYAN; }
    else                 { snprintf(label, n, "Test strip"); *icon = ICON_ACTIVITY; }
}

// One of Home's notice panels: an accent bar, an icon, a heading line and one body line. The toast, the firmware warning
// and the app update notice all use it; the caller picks the rect.
static void draw_home_notice(UiCanvas *c, const UiFonts *f, UiRect t, UiIconId icon, UiColor accent,
                             const char *title, const char *body)
{
    float lh = 1.5f * 14.0f;
    ui_fill_round_rect(c, t, ui_radius_all(RADIUS_PANEL), COL_PANEL_BG);
    ui_stroke_round_rect(c, t, ui_radius_all(RADIUS_PANEL), 1.0f, COL_PANEL_BORDER);
    ui_clip_push(c, ui_rect(t.x, t.y, 3.0f, t.h));
    ui_stroke_round_rect(c, t, ui_radius_all(RADIUS_PANEL), 3.0f, accent);
    ui_clip_pop(c);

    float cx = t.x + 3.0f + 22.0f;
    float cy = t.y + 1.0f + 18.0f;
    ui_icon_draw(c, icon, cx, cy + 2.0f, 18.0f, accent);   // .icon { margin-top: 2px }
    float px = cx + 18.0f + 14.0f;
    ui_text_draw_box(c, f->hint, px, cy, lh, title, COL_TEXT_HEADING);
    ui_text_draw_box(c, f->hint, px, cy + lh, lh, body, COL_TEXT_LABEL);
}

void ui_render_home_static(UiCanvas *c, const UiFonts *f, const AmbientConfig *cfg, const UiState *st)
{
    ui_draw_scene(c);

    // .home-header
    ui_text_draw_box(c, f->h1, PAGE_MARGIN_X, 64.0f, 0.0f, "PS4 Ambilight", COL_TEXT_HEADING);
    float subTop = 64.0f + ui_font_line_normal(f->h1) + 12.0f;
    ui_text_draw_box(c, f->pageSub, PAGE_MARGIN_X, subTop, 0.0f,
                      active_hen == HEN_PS4HEN ? "Screen-reactive ambient lighting for your PS4, powered by ps4HEN." : active_hen == HEN_NEXHEN ? "Screen-reactive ambient lighting for your PS4, powered by NexHEN." : "Screen-reactive ambient lighting for your PS4, powered by GoldHEN.", COL_TEXT_BODY);

    // .toast (and the firmware warning, which is the same panel and yields to the toast)
    {
        const char *warnTitle = NULL, *warnBody = NULL;
        if (st->toastVisible) {
            warnTitle = "LEDs aren't set up yet.";
            warnBody  = "Add your WLED connection and strip layout on Set Up first.";
        } else if (cfg->shellEnabled && st->fwTitle[0]) {
            warnTitle = st->fwTitle;
            warnBody  = st->fwBody;
        }
        const float noticeW = 640.0f, noticeGap = 24.0f;
        float lh = 1.5f * 14.0f;
        float th = 1.0f + 18.0f + lh * 2.0f + 18.0f + 1.0f;
        if (warnTitle) {
            draw_home_notice(c, f, ui_rect(PAGE_MARGIN_X, 236.0f, noticeW, th), ICON_WARNING, COL_WARN,
                             warnTitle, warnBody);
        }
        // A newer companion app. Its own slot, so neither of the panels above can hide it: beside them when one
        // is showing, otherwise where they would be. Triangle downloads the .pkg; the console installs it.
        if (st->appUpdateVersion[0]) {
            char body[160], title[64];
            if (st->appPkgPath[0]) {
                snprintf(title, sizeof(title), "App update downloaded: %s", st->appUpdateVersion);
                snprintf(body, sizeof(body), "Verified package saved in %s. Use your HEN package installer.", active_hen == HEN_NEXHEN ? APP_NEX_PKG_DIR : APP_PKG_DIR);
            } else {
                snprintf(title, sizeof(title), "App update available: %s", st->appUpdateVersion);
                snprintf(body, sizeof(body), "You have " APP_VERSION ". Press Triangle to download. Install manually.");
            }
            float x = warnTitle ? PAGE_MARGIN_X + noticeW + noticeGap : PAGE_MARGIN_X;
            float w = warnTitle ? CONTENT_W - noticeW - noticeGap : 808.0f;
            draw_home_notice(c, f, ui_rect(x, 236.0f, w, th), ICON_DOWNLOAD, COL_AMBER, title, body);
        }
    }

    // .banner -- one at full width (shell feed off: exactly as before), or two side by side
    {
        UiColor accent; const char *title; const char *desc;
        plugin_banner_text(st->loader, st->install, &accent, &title, &desc);

        float h2h = ui_font_line_normal(f->cardTitle);
        float ph = 1.55f * 15.0f;
        float block = h2h + 6.0f + ph;
        float bh = 1.0f + 32.0f + block + 32.0f + 1.0f;   // the single banner's height; the pair match it

        if (st->shell.state == SHELL_OFF) {
            draw_banner(c, f, ui_rect(PAGE_MARGIN_X, 330.0f, CONTENT_W, bh), accent, title, desc, false);
        } else {
            float gap = 24.0f;
            float w = (CONTENT_W - gap) * 0.5f;
            UiColor shellAccent; const char *shellTitle; char shellDesc[200];
            shell_banner_text(st, cfg, &shellAccent, &shellTitle, shellDesc, sizeof(shellDesc));
            draw_banner(c, f, ui_rect(PAGE_MARGIN_X, 330.0f, w, bh), shellAccent, shellTitle, shellDesc, true);
            draw_banner(c, f, ui_rect(PAGE_MARGIN_X + w + gap, 330.0f, w, bh), accent, title, desc, true);
        }
    }

    // .cta
    {
        HomePlan plan = home_plan(st->install, st->shell, st->loader);
        char label[40]; UiIconId icon; UiColor fill;
        home_cta_label(st, &plan, label, sizeof(label), &icon, &fill);

        UiRect r = ui_rect(PAGE_MARGIN_X, 472.0f, CONTENT_W, 96.0f);
        ui_fill_round_rect(c, r, ui_radius_all(RADIUS_PANEL), fill);

        float tw = ui_text_width(f->cta, label);
        float total = 22.0f + 14.0f + tw;
        float sx = r.x + (r.w - total) * 0.5f;
        ui_icon_draw(c, icon, sx, r.y + (r.h - 22.0f) * 0.5f, 22.0f, COL_ON_AMBER);
        ui_text_draw_box(c, f->cta, sx + 22.0f + 14.0f,
                          r.y + (r.h - ui_font_line_normal(f->cta)) * 0.5f, 0.0f, label, COL_ON_AMBER);

        if (st->homeFocus == HOME_FOCUS_CTA) ui_focus_brackets(c, r, COL_TEXT_HEADING);
    }

    // .home-nav
    {
        const char *labels[3] = { "Help", "Set up", "Customization" };
        UiIconId icons[3] = { ICON_HELP, ICON_CALENDAR, ICON_LEVELS };
        float gap = 16.0f;
        float w = (CONTENT_W - gap * 2.0f) / 3.0f;
        // align-items: stretch makes every pill as tall as the tallest,
        // which is the selected one with its 30px icon badge.
        float h = 1.0f + 24.0f + 30.0f + 24.0f + 2.0f;
        float top = 640.0f;

        for (int i = 0; i < 3; i++) {
            float x = PAGE_MARGIN_X + (float)i * (w + gap);
            bool selected = (st->homeFocus == HOME_FOCUS_HELP + i);
            UiRect r = ui_rect(x, top, w, h);

            ui_fill_round_rect(c, r, ui_radius_all(RADIUS_PANEL),
                                selected ? COL_PANEL_BG_RAISED : COL_PANEL_BG);
            ui_stroke_round_rect(c, r, ui_radius_all(RADIUS_PANEL), 1.0f,
                                  selected ? COL_PANEL_BORDER_STRONG : COL_PANEL_BORDER);
            // border-bottom: 2px solid var(--accent-amber) when selected
            if (selected) {
                ui_clip_push(c, ui_rect(r.x, r.y + h - 2.0f, w, 2.0f));
                ui_stroke_round_rect(c, r, ui_radius_all(RADIUS_PANEL), 2.0f, COL_AMBER);
                ui_clip_pop(c);
            }

            float contentTop = r.y + 1.0f + 24.0f;
            float contentH = 30.0f;
            float ix = r.x + 1.0f + 28.0f;

            if (selected) {
                // .icon-badge -- a 30px amber-dim tile holding a 16px icon
                UiRect badge = ui_rect(ix, contentTop, 30.0f, 30.0f);
                ui_fill_round_rect(c, badge, ui_radius_all(2.0f), COL_AMBER_DIM);
                ui_icon_draw(c, icons[i], ix + 7.0f, contentTop + 7.0f, 16.0f, COL_AMBER);
                ix += 30.0f + 16.0f;
            } else {
                ui_icon_draw(c, icons[i], ix, contentTop + (contentH - 23.0f) * 0.5f, 23.0f, COL_TEXT_LABEL);
                ix += 23.0f + 16.0f;
            }

            ui_text_draw_box(c, f->navPill, ix,
                              contentTop + (contentH - ui_font_line_normal(f->navPill)) * 0.5f, 0.0f,
                              labels[i], COL_TEXT_HEADING);
        }
    }

    // .home-footer
    {
        float top = 792.0f;
        ui_fill_rect(c, ui_rect(PAGE_MARGIN_X, top, CONTENT_W, 1.0f), COL_PANEL_BORDER);
        float y = top + 1.0f + 28.0f;

        // The hints line contains inline-flex .keycap boxes, which are taller than the 14px text strut.
        // More: docs/code-comments.md (companion-app/source/ui_screens.c:1081)
        float hintsLineH = ui_hint_row_line_height(f);
        float base = y + ui_hint_row_baseline_above(f);

        UiHintItem hints[4] = {
            { "D-Pad", "move" }, { "\xE2\x9C\x95", "select" }, { "Opt", "save & quit" }
        };
        int hintCount = 3;
        if (st->appUpdateVersion[0] && !st->appPkgPath[0]) {
            hints[hintCount].cap = "\xE2\x96\xB3";
            hints[hintCount].word = "get app update";
            hintCount++;
        }
        ui_draw_hint_row(c, f, PAGE_MARGIN_X, base, hints, hintCount);

        float sy = y + hintsLineH + 14.0f;   // .status { margin-top: 14px }
        float sbase = ui_text_baseline_for_box(f->monoStatus, sy, 0.0f);
        const char *line = st->statusLine[0] ? st->statusLine : "Ready.";
        if (st->statusIsSaved) {
            // Blueprint's own two-tone example: a cyan "saved -> " flag
            // ahead of the rest of the line in the muted label colour.
            const char *flag = "saved \xE2\x86\x92 ";
            ui_text_draw(c, f->monoStatus, PAGE_MARGIN_X, sbase, flag, COL_CYAN);
            float fx = PAGE_MARGIN_X + ui_text_width(f->monoStatus, flag);
            ui_text_draw(c, f->monoStatus, fx, sbase, line, COL_TEXT_LABEL);
        } else {
            ui_text_draw(c, f->monoStatus, PAGE_MARGIN_X, sbase, line,
                          st->statusIsError ? COL_WARN : COL_TEXT_LABEL);
        }
    }

    ui_render_credit(c, f);
}

// "by Shimy", bottom-right of Home.
// More: docs/code-comments.md (companion-app/source/ui_screens.c:1114)
void ui_render_credit(UiCanvas *c, const UiFonts *f)
{
    UiFont *nameFont = f->credit ? f->credit : f->cta;   // Michroma, or Space Grotesk if that file is missing
    const char *by   = "by";
    const char *name = "Shimy";

    const float gapBarText = 14.0f, gapByName = 12.0f, barW = 3.0f;
    float nameW = ui_text_width(nameFont, name);
    float byW   = ui_text_width(f->pageSub, by);

    float right = PAGE_W - PAGE_MARGIN_X;
    float nameX = right - nameW;
    float byX   = nameX - gapByName - byW;
    float barX  = byX - gapBarText - barW;

    float baseline = PAGE_H - 60.0f;
    float lineH = ui_font_line_normal(nameFont);
    float barTop = baseline - lineH * 0.78f;
    ui_fill_rect(c, ui_rect(barX, barTop, barW, lineH * 0.78f), COL_AMBER);

    ui_text_draw(c, f->pageSub, byX, baseline, by, COL_TEXT_LABEL);
    ui_text_draw(c, nameFont, nameX, baseline, name, COL_AMBER);
}

// Thin wrapper matching this function's old combined behavior, used by ui_render()'s own dispatch...
// More: docs/code-comments.md (companion-app/source/ui_screens.c:1145)
static void render_home(UiCanvas *c, const UiFonts *f, const AmbientConfig *cfg, const UiState *st)
{
    ui_render_home_static(c, f, cfg, st);
    if (st->testRunning) led_frame_draw(c, st->ledSlots, st->ledSlotCount, st->ledColors, st->ledColorCount);
}

// ---------------------------------------------------------------

static void render_screen(UiCanvas *c, const UiFonts *f, const AmbientConfig *cfg, const UiState *st,
                          UiScreenCache *sc)
{
    ui_clip_reset(c);
    switch (st->screen) {
        case UI_SCREEN_SETUP:
            render_settings_screen(c, f, cfg, st, "Set up",
                "Connect WLED and describe how the physical LED strip runs around your display.", sc);
            break;
        case UI_SCREEN_CUSTOMIZATION:
            render_settings_screen(c, f, cfg, st, "Customization",
                "Tune how captured colours are sampled, balanced and animated on the strip.", sc);
            break;
        case UI_SCREEN_HELP:
            render_help_screen(c, f, st, sc);
            if (st->qrVisible) render_qr_modal(c, f);
            break;
        case UI_SCREEN_HOME:
        default:
            render_home(c, f, cfg, st);
            break;
    }
}

void ui_render(UiCanvas *c, const UiFonts *f, const AmbientConfig *cfg, const UiState *st)
{
    render_screen(c, f, cfg, st, NULL);
}

void ui_render_cached(UiCanvas *c, const UiFonts *f, const AmbientConfig *cfg, const UiState *st,
                      UiScreenCache *cache)
{
    render_screen(c, f, cfg, st, cache);
}
