/* See LICENSE file for copyright and license details. */

#include <X11/XF86keysym.h>

/* appearance */
static const unsigned int borderpx = 1; /* border pixel of windows */
static const unsigned int default_border =
    1; /* to switch back to default border after dynamic border resizing via
          keybinds */
static const unsigned int snap = 32; /* snap pixel */

/* gaps (replaces vertpad/sidepad from plain dwm) */
static const unsigned int gappih = 8; /* horiz inner gap between windows */
static const unsigned int gappiv = 8; /* vert inner gap between windows */
static const unsigned int gappoh =
    12; /* horiz outer gap between windows and screen edge (was sidepad) */
static const unsigned int gappov =
    8; /* vert outer gap between windows and screen edge (was vertpad) */
static const int smartgaps =
    0; /* 1 means no outer gap when there is only one window */

/* systray */
static const unsigned int systraypinning =
    0; /* 0: sloppy systray follows selected monitor, >0: pin systray to monitor
          X */
static const unsigned int systrayspacing = 8;   /* systray spacing */
static const unsigned int systrayiconsize = 20; /* systray icon size in px */
static const int systraypinningfailfirst =
    1; /* 1: if pinning fails, display systray on the 1st monitor, 0: display
          systray on last monitor */
static const int showsystray = 1; /* 0 means no systray */

/* bar / tabs */
static const int showbar = 1; /* 0 means no bar */
static const int showtab =
    showtab_never;           /* showtab_never | showtab_auto | showtab_always */
static const int toptab = 1; /* 0 means bottom tab */
static const int floatbar = 1; /* 1 means the bar will float (don't have
                                  padding), 0 means the bar have padding */
static const int topbar = 1;   /* 0 means bottom bar */
static const int horizpadbar = 5;
static const int vertpadbar = 11;
static const int vertpadtab = 35;
static const int horizpadtabi = 15;
static const int horizpadtabo = 15;
static const int scalepreview = 4;
static const int tag_preview = 0; /* 1 means enable, 0 is off */
static const int colorfultag = 1; /* 1 = per-tag colours from tagschemes, 0 =
                                     SchemeSel for occupied tags */
static const int new_window_attach_on_end =
    0; /* 1 means the new window will attach on the end; 0 means the new window
          will attach on the front */
#define ICONSIZE 19   /* icon size */
#define ICONSPACING 8 /* space between icon and title */

static const char *fonts[] = {"JetBrains Mono:size=12",
                              "JetBrainsMono Nerd Font:size=13"};
static const char dmenufont[] = "JetBrains Mono:size=12";

/* theme: change this one line to switch (tokyonight.h, catppuccin.h, tundra.h,
 * ...) the header must define: black white gray2 gray3 gray4 blue green red
 * orange yellow pink */
#include "themes/tokyonight.h"

static const char *colors[][3] = {
    /*                     fg       bg      border */
    [SchemeNorm] = {gray3, black, gray2},
    [SchemeSel] = {gray4, blue, blue},     /* border = focused window border */
    [SchemeTitle] = {white, black, black}, /* active window title */
    [TabSel] = {blue, gray2, black},
    [TabNorm] = {gray3, black, black},
    [SchemeTag] = {gray3, black, black}, /* vacant tags */
    [SchemeTag1] = {blue, black, black},
    [SchemeTag2] = {red, black, black},
    [SchemeTag3] = {orange, black, black},
    [SchemeTag4] = {green, black, black},
    [SchemeTag5] = {pink, black, black},
    [SchemeLayout] = {green, black, black},
    [SchemeBtnPrev] = {green, black, black},
    [SchemeBtnNext] = {yellow, black, black},
    [SchemeBtnClose] = {red, black, black},
};

/* tagging */
static char *tags[] = {"●", "●", "●", "●", "●", "●", "●", "●", "●", ""};

/* one entry per tag (10), used when colorfultag = 1 */
static const int tagschemes[] = {
    SchemeTag1, SchemeTag2, SchemeTag3, SchemeTag4, SchemeTag5,
    SchemeTag1, SchemeTag2, SchemeTag3, SchemeTag4, SchemeTag5,
};

/* power menu: opened by the power icon in the bar AND by Super+Shift+e */
static const char *powercmd[] = {"sh", "-c", "$HOME/.local/bin/powermenu", NULL};

/* clickable buttons at the far left of the bar */
static const Launcher launchers[] = {
    /* command         name to display */
    {powercmd, "\xef\x80\x91"}, /* power icon (Nerd Font U+F011) */
};

static const unsigned int ulinepad =
    5; /* horizontal padding between the underline and tag */
static const unsigned int ulinestroke =
    2; /* thickness / height of the underline */
static const unsigned int ulinevoffset =
    0; /* how far above the bottom of the bar the line should appear */
static const int ulineall =
    0; /* 1 to show underline on all tags, 0 for just the active ones */

static const Rule rules[] = {
    /* xprop(1):
     *  WM_CLASS(STRING) = instance, class
     *  WM_NAME(STRING) = title
     */
    /* class         instance    title       tags mask     iscentered isfloating
       monitor */
    {"Gimp", NULL, NULL, 0, 0, 1, -1},
    {"firefox-esr", NULL, NULL, 1 << 4, 0, 0, -1},
};

/* layout(s) */
static const float mfact = 0.55; /* factor of master area size [0.05..0.95] */
static const int nmaster = 1;    /* number of clients in master area */
static const int resizehints =
    1; /* 1 means respect size hints in tiled resizals */
static const int lockfullscreen =
    1; /* 1 will force focus on the fullscreen window */

#define FORCE_VSPLIT                                                           \
    1 /* nrowgrid layout: force two clients to always split vertically */
#include "functions.h"

/* indexes 0-2 match your old dwm config; the rest are chadwm extras */
static const Layout layouts[] = {
    /* symbol     arrange function */
    {"[]=", tile}, /* first entry is default */
    {"><>", NULL}, /* no layout function means floating behavior */
    {"[M]", monocle},        {"[@]", spiral}, {"[\\]", dwindle},
    {"H[]", deck},           {"TTT", bstack}, {"HHH", grid},
    {"|M|", centeredmaster}, {NULL, NULL}, /* terminator, required by
                                              cyclelayout */
};

/* key definitions */
#define MODKEY Mod4Mask
#define TAGKEYS(KEY, TAG)                                                      \
    {MODKEY, KEY, view, {.ui = 1 << TAG}},                                     \
        {MODKEY | ControlMask, KEY, toggleview, {.ui = 1 << TAG}},             \
        {MODKEY | ShiftMask, KEY, tag, {.ui = 1 << TAG}},                      \
        {MODKEY | ControlMask | ShiftMask, KEY, toggletag, {.ui = 1 << TAG}},

/* helper for spawning shell commands in the pre dwm-5.0 fashion */
#define SHCMD(cmd)                                                             \
    {                                                                          \
        .v = (const char *[]) { "/bin/sh", "-c", cmd, NULL }                   \
    }

/* commands */
static char dmenumon[2] =
    "0"; /* component of dmenucmd, manipulated in spawn() */
static const char *dmenucmd[] = {"dmenu_run", "-m",  dmenumon, "-fn", dmenufont,
                                 "-nb",       black, "-nf",    white, "-sb",
                                 blue,        "-sf", black,    NULL};

static const char *termcmd[] = {"st", NULL};
/* screenshots: F3 = full screen, F4 = region select (clipboard + preview) */
static const char *shotfull[] = {"sh", "-c",
                                 "$HOME/.local/bin/screenshot.sh full", NULL};
static const char *shotregion[] = {
    "sh", "-c", "$HOME/.local/bin/screenshot.sh region", NULL};
static const char *brup[] = {"brightnessctl", "set", "5%+", NULL};
static const char *brdown[] = {"brightnessctl", "set", "5%-", NULL};
static const char *kbup[] = {"brightnessctl", "--device=smc::kbd_backlight",
                             "set", "10%+", NULL};
static const char *kbdown[] = {"brightnessctl", "--device=smc::kbd_backlight",
                               "set", "10%-", NULL};
static const char *volup[] = {"pamixer", "-i", "5", NULL};
static const char *voldown[] = {"pamixer", "-d", "5", NULL};
static const char *volmute[] = {"pamixer", "-t", NULL};

static const Key keys[] = {
    /* modifier                         key         function        argument */

    // media / brightness / screenshot
    {0, XF86XK_LaunchA, spawn, {.v = shotfull}},   /* F3 */
    {0, XF86XK_LaunchB, spawn, {.v = shotregion}}, /* F4 */
    {0, XF86XK_AudioRaiseVolume, spawn, {.v = volup}},
    {0, XF86XK_AudioLowerVolume, spawn, {.v = voldown}},
    {0, XF86XK_AudioMute, spawn, {.v = volmute}},
    {0, XF86XK_MonBrightnessDown, spawn, {.v = brdown}},
    {0, XF86XK_MonBrightnessUp, spawn, {.v = brup}},
    {0, XF86XK_KbdBrightnessDown, spawn, {.v = kbdown}},
    {0, XF86XK_KbdBrightnessUp, spawn, {.v = kbup}},

    // launchers
    {MODKEY, XK_c, spawn, {.v = dmenucmd}},
    {MODKEY, XK_p, spawn, SHCMD("rofi -show drun")},
    {MODKEY, XK_w, spawn, SHCMD("$HOME/.local/bin/wifi-menu")},
    {MODKEY | ShiftMask, XK_e, spawn, {.v = powercmd}}, /* same menu as the bar icon */
    {MODKEY | ShiftMask, XK_Return, spawn, {.v = termcmd}},

    // toggle stuff
    {MODKEY, XK_b, togglebar, {0}},
    {MODKEY | ControlMask, XK_t, togglegaps, {0}},
    {MODKEY | ShiftMask, XK_space, togglefloating, {0}},
    {MODKEY | ShiftMask, XK_f, togglefullscr, {0}},
    {MODKEY | ControlMask, XK_w, tabmode, {-1}},

    // focus / stack
    {MODKEY, XK_j, focusstack, {.i = +1}},
    {MODKEY, XK_k, focusstack, {.i = -1}},
    {MODKEY | ShiftMask, XK_j, movestack, {.i = +1}},
    {MODKEY | ShiftMask, XK_k, movestack, {.i = -1}},
    {MODKEY, XK_i, incnmaster, {.i = +1}},
    {MODKEY, XK_d, incnmaster, {.i = -1}},
    {MODKEY, XK_Return, zoom, {0}},
    {MODKEY, XK_Tab, view, {0}},

    // shift view
    {MODKEY, XK_Left, shiftview, {.i = -1}},
    {MODKEY, XK_Right, shiftview, {.i = +1}},

    // master / client factor
    {MODKEY, XK_h, setmfact, {.f = -0.05}},
    {MODKEY, XK_l, setmfact, {.f = +0.05}},
    {MODKEY | ShiftMask, XK_h, setcfact, {.f = +0.25}},
    {MODKEY | ShiftMask, XK_l, setcfact, {.f = -0.25}},
    {MODKEY | ShiftMask, XK_o, setcfact, {.f = 0.00}},

    // gaps
    {MODKEY | ControlMask, XK_i, incrgaps, {.i = +1}},
    {MODKEY | ControlMask, XK_d, incrgaps, {.i = -1}},
    {MODKEY | ControlMask | ShiftMask, XK_d, defaultgaps, {0}},

    // layouts
    {MODKEY, XK_t, setlayout, {.v = &layouts[0]}},
    {MODKEY, XK_f, setlayout, {.v = &layouts[1]}},
    {MODKEY, XK_m, setlayout, {.v = &layouts[2]}},
    {MODKEY, XK_space, setlayout, {0}},
    {MODKEY | ControlMask, XK_comma, cyclelayout, {.i = -1}},
    {MODKEY | ControlMask, XK_period, cyclelayout, {.i = +1}},

    // tags / monitors
    {MODKEY, XK_0, view, {.ui = ~0}},
    {MODKEY | ShiftMask, XK_0, tag, {.ui = ~0}},
    {MODKEY, XK_comma, focusmon, {.i = -1}},
    {MODKEY, XK_period, focusmon, {.i = +1}},
    {MODKEY | ShiftMask, XK_comma, tagmon, {.i = -1}},
    {MODKEY | ShiftMask, XK_period, tagmon, {.i = +1}},

    // border size
    {MODKEY | ShiftMask, XK_minus, setborderpx, {.i = -1}},
    {MODKEY | ShiftMask, XK_p, setborderpx, {.i = +1}},
    {MODKEY | ShiftMask, XK_w, setborderpx, {.i = default_border}},

    // hide & restore windows
    {MODKEY | ControlMask, XK_e, hidewin, {0}},
    {MODKEY | ControlMask | ShiftMask, XK_e, restorewin, {0}},

    // kill window / restart / quit (quit = kill chadwm + bar script)
    {MODKEY | ShiftMask, XK_c, killclient, {0}},
    {MODKEY | ShiftMask, XK_r, restart, {0}},
    {MODKEY | ShiftMask, XK_q, spawn,
     SHCMD("killall bar.sh chadwm")}, /* chadwm has no quit(); this ends bar.sh
                                         and the WM */

    {MODKEY | ShiftMask, XK_t, spawn,
     SHCMD("$HOME/.local/bin/st-theme --menu")},
    TAGKEYS(XK_1, 0) TAGKEYS(XK_2, 1) TAGKEYS(XK_3, 2) TAGKEYS(XK_4, 3)
        TAGKEYS(XK_5, 4) TAGKEYS(XK_6, 5) TAGKEYS(XK_7, 6) TAGKEYS(XK_8, 7)
            TAGKEYS(XK_9, 8)};

/* button definitions */
/* click can be ClkTagBar, ClkLtSymbol, ClkStatusText, ClkWinTitle,
 * ClkClientWin, or ClkRootWin */
static const Button buttons[] = {
    /* click                event mask      button          function argument */
    {ClkLtSymbol, 0, Button1, setlayout, {0}},
    {ClkLtSymbol, 0, Button3, setlayout, {.v = &layouts[2]}},
    {ClkWinTitle, 0, Button2, zoom, {0}},
    {ClkStatusText, 0, Button1, spawn, SHCMD("$HOME/.local/bin/wifi-menu")},
    {ClkStatusText, 0, Button2, spawn, {.v = termcmd}},

    /* placemouse options for moveorplace:
     *    0 - tiled position is relative to mouse cursor
     *    1 - tiled position is relative to window center
     *    2 - mouse pointer warps to window center */
    {ClkClientWin, MODKEY, Button1, moveorplace, {.i = 0}},
    {ClkClientWin, MODKEY, Button2, togglefloating, {0}},
    {ClkClientWin, MODKEY, Button3, resizemouse, {0}},
    {ClkClientWin, ControlMask, Button1, dragmfact, {0}},
    {ClkClientWin, ControlMask, Button3, dragcfact, {0}},
    {ClkTagBar, 0, Button1, view, {0}},
    {ClkTagBar, 0, Button3, toggleview, {0}},
    {ClkTagBar, MODKEY, Button1, tag, {0}},
    {ClkTagBar, MODKEY, Button3, toggletag, {0}},
    {ClkTabBar, 0, Button1, focuswin, {0}},
    {ClkTabPrev, 0, Button1, movestack, {.i = -1}},
    {ClkTabNext, 0, Button1, movestack, {.i = +1}},
    {ClkTabClose, 0, Button1, killclient, {0}},
};
