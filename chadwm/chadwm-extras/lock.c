/* lock.c - minimal themed X11 screen locker
 *
 *   wallpaper background, clock + date at top centre, lock icon at the bottom,
 *   dots for typed characters, the lock shakes on a wrong password,
 *   Enter submits, correct password unlocks.  PAM authentication.
 *
 * build: see Makefile.   run:  lock -h
 */
#define _GNU_SOURCE
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>
#include <X11/Xft/Xft.h>
#include <X11/extensions/Xinerama.h>
#include <Imlib2.h>
#include <security/pam_appl.h>
#include <ctype.h>
#include <locale.h>
#include <math.h>
#include <poll.h>
#include <pwd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#define MAXPW 256
#define MAXDOTS 24

static Display *dpy;
static int scr, W, H, demo;
static Window root, win;
static Pixmap bgpix, buf;
static GC gc;
static Visual *vis;
static Colormap cmap;
static XftColor c_fg, c_accent, c_err, c_dark, c_shadow;
static XftFont *f_time, *f_date;
static int mx, my, mw, mh;          /* monitor the UI is drawn on */
static double S;                    /* ui scale */
static char pwd[MAXPW];
static int pwlen;

static const char *pam_service = "login";
static const char *pam_pw;

/* ---------------------------------------------------------------- PAM */
static int pam_conv_cb(int n, const struct pam_message **msg,
                       struct pam_response **resp, void *data)
{
    struct pam_response *r = calloc(n, sizeof *r);
    (void)data;
    if (!r) return PAM_BUF_ERR;
    for (int i = 0; i < n; i++)
        if (msg[i]->msg_style == PAM_PROMPT_ECHO_OFF || msg[i]->msg_style == PAM_PROMPT_ECHO_ON)
            r[i].resp = strdup(pam_pw);
    *resp = r;
    return PAM_SUCCESS;
}
static void no_delay(int status, unsigned usec, void *p) { (void)status; (void)usec; (void)p; }

static int pam_ok(const char *user, const char *pw, int probe)
{
    pam_handle_t *h = NULL;
    struct pam_conv conv = { pam_conv_cb, NULL };
    int rc;
    pam_pw = pw;
    if (pam_start(pam_service, user, &conv, &h) != PAM_SUCCESS) return 0;
    if (probe) { pam_end(h, PAM_SUCCESS); return 1; }
    pam_set_item(h, PAM_FAIL_DELAY, (const void *)no_delay);
    rc = pam_authenticate(h, 0);
    pam_end(h, rc);
    return rc == PAM_SUCCESS;
}

/* ------------------------------------------------------------- drawing */
static void alloc_color(const char *name, XftColor *c)
{
    if (!XftColorAllocName(dpy, vis, cmap, name, c)) {
        fprintf(stderr, "lock: bad colour %s\n", name);
        XftColorAllocName(dpy, vis, cmap, "#ffffff", c);
    }
}

static XftFont *open_font(const char *family, const char *style, int px)
{
    char pat[256];
    XftFont *f;
    snprintf(pat, sizeof pat, "%s:style=%s:pixelsize=%d", family, style, px);
    if ((f = XftFontOpenName(dpy, scr, pat))) return f;
    snprintf(pat, sizeof pat, "monospace:pixelsize=%d", px);
    if ((f = XftFontOpenName(dpy, scr, pat))) return f;
    fprintf(stderr, "lock: no usable font\n"); exit(2);
}

static void rrect(Drawable d, int x, int y, int w, int h, int r)
{
    XFillRectangle(dpy, d, gc, x + r, y, w - 2 * r, h);
    XFillRectangle(dpy, d, gc, x, y + r, w, h - 2 * r);
    XFillArc(dpy, d, gc, x, y, 2 * r, 2 * r, 90 * 64, 90 * 64);
    XFillArc(dpy, d, gc, x + w - 2 * r, y, 2 * r, 2 * r, 0, 90 * 64);
    XFillArc(dpy, d, gc, x, y + h - 2 * r, 2 * r, 2 * r, 180 * 64, 90 * 64);
    XFillArc(dpy, d, gc, x + w - 2 * r, y + h - 2 * r, 2 * r, 2 * r, 270 * 64, 90 * 64);
}

static void text_center(XftDraw *d, XftFont *f, XftColor *col, int cx, int base, const char *s)
{
    XGlyphInfo e;
    XftTextExtentsUtf8(dpy, f, (const FcChar8 *)s, strlen(s), &e);
    XftDrawStringUtf8(d, &c_shadow, f, cx - e.xOff / 2 + 2, base + 2, (const FcChar8 *)s, strlen(s));
    XftDrawStringUtf8(d, col, f, cx - e.xOff / 2, base, (const FcChar8 *)s, strlen(s));
}

/* state: 0 normal, 1 error (red), 2 unlocked (open, accent) */
static void draw(int dx, int state)
{
    char tb[32], db[96];
    time_t t = time(NULL);
    struct tm *tm = localtime(&t);
    XftDraw *xd;
    XftColor *ic = state == 1 ? &c_err : state == 2 ? &c_accent : &c_fg;
    int cx = mx + mw / 2;
    int bw = (int)(58 * S), bh = (int)(46 * S), rad = (int)(10 * S);
    int bx, by = my + mh - (int)(150 * S);
    int sr = (int)(17 * S), lw = (int)(6 * S);
    int dy = state == 2 ? (int)(11 * S) : 0;

    strftime(tb, sizeof tb, "%H:%M", tm);
    strftime(db, sizeof db, "%A, %d %B %Y", tm);

    XCopyArea(dpy, bgpix, buf, gc, 0, 0, W, H, 0, 0);
    xd = XftDrawCreate(dpy, buf, vis, cmap);
    text_center(xd, f_time, &c_fg, cx, my + (int)(mh * 0.075) + f_time->ascent, tb);
    text_center(xd, f_date, &c_fg, cx, my + (int)(mh * 0.075) + f_time->ascent + f_date->height + (int)(14 * S), db);

    /* lock icon */
    bx = cx - bw / 2 + dx;
    XSetForeground(dpy, gc, ic->pixel);
    XSetLineAttributes(dpy, gc, lw, LineSolid, CapRound, JoinRound);
    XDrawArc(dpy, buf, gc, cx + dx - sr, by - 2 * sr + (int)(4 * S) - dy, 2 * sr, 2 * sr, 0, 180 * 64);
    XDrawLine(dpy, buf, gc, cx + dx - sr, by - sr + (int)(4 * S) - dy, cx + dx - sr, by + 2);
    if (state != 2)
        XDrawLine(dpy, buf, gc, cx + dx + sr, by - sr + (int)(4 * S), cx + dx + sr, by + 2);
    rrect(buf, bx, by, bw, bh, rad);
    XSetForeground(dpy, gc, c_dark.pixel);                     /* keyhole */
    XFillArc(dpy, buf, gc, cx + dx - (int)(6 * S), by + (int)(12 * S), (int)(12 * S), (int)(12 * S), 0, 360 * 64);
    XFillRectangle(dpy, buf, gc, cx + dx - (int)(2 * S), by + (int)(20 * S), (int)(4 * S), (int)(12 * S));

    /* typed-character dots above the icon */
    if (pwlen > 0) {
        int n = pwlen > MAXDOTS ? MAXDOTS : pwlen;
        int step = (int)(24 * S), r = (int)(6 * S);
        int x0 = cx + dx - (n - 1) * step / 2, y = by - (int)(62 * S);
        XSetForeground(dpy, gc, ic->pixel);
        for (int i = 0; i < n; i++)
            XFillArc(dpy, buf, gc, x0 + i * step - r, y - r, 2 * r, 2 * r, 0, 360 * 64);
    }
    XftDrawDestroy(xd);
    XCopyArea(dpy, buf, win, gc, 0, 0, W, H, 0, 0);
    XFlush(dpy);
}

static void sleep_ms(int ms)
{
    struct timespec ts = { ms / 1000, (ms % 1000) * 1000000L };
    nanosleep(&ts, NULL);
}

static void drain_events(void)
{
    XEvent ev;
    while (XPending(dpy)) XNextEvent(dpy, &ev);
}

static void shake(void)
{
    const int frames = 30;
    for (int i = 0; i < frames; i++) {
        double t = (double)i / frames;
        int dx = (int)(34 * S * sin(t * 2 * M_PI * 4.5) * (1.0 - t));
        draw(dx, 1);
        drain_events();                 /* ignore typing during the shake */
        sleep_ms(16);
    }
    draw(0, 1);
    sleep_ms(120);
}

/* -------------------------------------------------------- background */
static void make_background(const char *img, const char *bgcol, int darken)
{
    XftColor bg;
    XGCValues gv;
    gc = XCreateGC(dpy, root, 0, &gv);
    bgpix = XCreatePixmap(dpy, root, W, H, DefaultDepth(dpy, scr));
    buf = XCreatePixmap(dpy, root, W, H, DefaultDepth(dpy, scr));
    alloc_color(bgcol, &bg);
    XSetForeground(dpy, gc, bg.pixel);
    XFillRectangle(dpy, bgpix, gc, 0, 0, W, H);
    if (!img || !*img) return;

    Imlib_Image src = imlib_load_image(img);
    if (!src) { fprintf(stderr, "lock: cannot load %s\n", img); return; }
    imlib_context_set_image(src);
    int iw = imlib_image_get_width(), ih = imlib_image_get_height();
    double sc = fmax((double)W / iw, (double)H / ih);
    int cw = (int)ceil(W / sc), ch = (int)ceil(H / sc);
    int cx0 = (iw - cw) / 2, cy0 = (ih - ch) / 2;
    if (cx0 < 0) cx0 = 0;
    if (cy0 < 0) cy0 = 0;
    if (cw > iw) cw = iw;
    if (ch > ih) ch = ih;
    Imlib_Image out = imlib_create_cropped_scaled_image(cx0, cy0, cw, ch, W, H);
    imlib_free_image();
    if (!out) return;
    imlib_context_set_image(out);
    imlib_context_set_display(dpy);
    imlib_context_set_visual(vis);
    imlib_context_set_colormap(cmap);
    imlib_context_set_drawable(bgpix);
    /* darken so the text stays readable */
    Imlib_Color_Modifier cm = imlib_create_color_modifier();
    imlib_context_set_color_modifier(cm);
    imlib_modify_color_modifier_brightness(-(double)darken / 100.0);
    imlib_render_image_on_drawable(0, 0);
    imlib_free_color_modifier();
    imlib_free_image();
}

static void pick_monitor(void)
{
    int n = 0, i;
    XineramaScreenInfo *si;
    Window dummy, rw; int rx, ry, wx, wy; unsigned m;
    mx = my = 0; mw = W; mh = H;
    if (!XineramaIsActive(dpy) || !(si = XineramaQueryScreens(dpy, &n)) || n < 1) return;
    XQueryPointer(dpy, root, &rw, &dummy, &rx, &ry, &wx, &wy, &m);
    for (i = 0; i < n; i++)
        if (rx >= si[i].x_org && rx < si[i].x_org + si[i].width &&
            ry >= si[i].y_org && ry < si[i].y_org + si[i].height) break;
    if (i == n) i = 0;
    mx = si[i].x_org; my = si[i].y_org; mw = si[i].width; mh = si[i].height;
    XFree(si);
}

static void usage(void)
{
    puts("usage: lock [-d] [-i image] [-b bg] [-f fg] [-a accent] [-e error] [-n font] [-k darken%]\n"
         "  -d  demo mode: normal window, no grab, password is \"demo\", Esc quits\n"
         "  -i  wallpaper image        -b  fallback background colour\n"
         "  -f  text/icon colour       -a  unlocked colour       -e  wrong-password colour\n"
         "  -n  font family            -k  darken wallpaper 0-90 (default 35)\n"
         "  env LOCK_PAM_SERVICE overrides the PAM service (default: login)");
}

int main(int argc, char **argv)
{
    const char *img = NULL, *bgc = "#1a1b26", *fg = "#ffffff", *acc = "#9ece6a",
               *err = "#f7768e", *font = "JetBrains Mono";
    int darken = 35, opt;
    struct passwd *pw;
    XSetWindowAttributes wa;
    int failures = 0, lastsec = -1;

    setlocale(LC_ALL, "");
    while ((opt = getopt(argc, argv, "di:b:f:a:e:n:k:h")) != -1) {
        switch (opt) {
        case 'd': demo = 1; break;
        case 'i': img = optarg; break;
        case 'b': bgc = optarg; break;
        case 'f': fg = optarg; break;
        case 'a': acc = optarg; break;
        case 'e': err = optarg; break;
        case 'n': font = optarg; break;
        case 'k': darken = atoi(optarg); if (darken < 0) darken = 0; if (darken > 90) darken = 90; break;
        default: usage(); return opt == 'h' ? 0 : 2;
        }
    }
    if (getenv("LOCK_PAM_SERVICE")) pam_service = getenv("LOCK_PAM_SERVICE");

    if (!(pw = getpwuid(getuid()))) { fprintf(stderr, "lock: no passwd entry\n"); return 2; }
    if (!demo && !pam_ok(pw->pw_name, "", 1)) {
        fprintf(stderr, "lock: PAM service '%s' unusable - refusing to lock (would lock you out)\n", pam_service);
        return 2;
    }
    if (!(dpy = XOpenDisplay(NULL))) { fprintf(stderr, "lock: cannot open display\n"); return 2; }
    scr = DefaultScreen(dpy); root = RootWindow(dpy, scr);
    vis = DefaultVisual(dpy, scr); cmap = DefaultColormap(dpy, scr);

    if (demo) { W = 1280; H = 720; }
    else { W = DisplayWidth(dpy, scr); H = DisplayHeight(dpy, scr); }

    wa.override_redirect = demo ? False : True;
    wa.background_pixel = BlackPixel(dpy, scr);
    wa.event_mask = KeyPressMask | ExposureMask | VisibilityChangeMask | StructureNotifyMask;
    win = XCreateWindow(dpy, root, 0, 0, W, H, 0, DefaultDepth(dpy, scr), CopyFromParent, vis,
                        CWOverrideRedirect | CWBackPixel | CWEventMask, &wa);
    if (demo) XStoreName(dpy, win, "lock-demo");

    if (demo) { mx = my = 0; mw = W; mh = H; }
    else pick_monitor();
    S = (double)mh / 1080.0; if (S < 0.7) S = 0.7;

    alloc_color(fg, &c_fg); alloc_color(acc, &c_accent); alloc_color(err, &c_err);
    alloc_color(bgc, &c_dark); alloc_color("#000000", &c_shadow);
    f_time = open_font(font, "Bold", (int)(mh * 0.13));
    f_date = open_font(font, "Regular", (int)(mh * 0.028));
    make_background(img, bgc, darken);

    XMapRaised(dpy, win);

    if (!demo) {
        char cdata[1] = { 0 };
        XColor black;
        Pixmap blank = XCreateBitmapFromData(dpy, win, cdata, 1, 1);
        Cursor cur;
        int i, ok = 0;
        memset(&black, 0, sizeof black);
        cur = XCreatePixmapCursor(dpy, blank, blank, &black, &black, 0, 0);
        for (i = 0; i < 1000; i++) {
            if (XGrabPointer(dpy, root, False, ButtonPressMask | ButtonReleaseMask | PointerMotionMask,
                             GrabModeAsync, GrabModeAsync, None, cur, CurrentTime) == GrabSuccess &&
                XGrabKeyboard(dpy, root, True, GrabModeAsync, GrabModeAsync, CurrentTime) == GrabSuccess) {
                ok = 1; break;
            }
            sleep_ms(5);
        }
        if (!ok) { fprintf(stderr, "lock: could not grab keyboard/pointer\n"); return 2; }
    }

    draw(0, 0);
    for (;;) {
        XEvent ev;
        struct pollfd pfd = { ConnectionNumber(dpy), POLLIN, 0 };
        while (XPending(dpy)) {
            XNextEvent(dpy, &ev);
            if (ev.type == VisibilityNotify && !demo && ev.xvisibility.state != VisibilityUnobscured)
                XRaiseWindow(dpy, win);
            else if (ev.type == Expose) draw(0, 0);
            else if (ev.type == KeyPress) {
                char buf8[32]; KeySym ks;
                int num = XLookupString(&ev.xkey, buf8, sizeof buf8, &ks, NULL);
                if (ks == XK_Return || ks == XK_KP_Enter || ks == XK_ISO_Enter) {
                    int good;
                    if (pwlen == 0) continue;
                    pwd[pwlen] = 0;
                    good = demo ? strcmp(pwd, "demo") == 0 : pam_ok(pw->pw_name, pwd, 0);
                    explicit_bzero(pwd, sizeof pwd); pwlen = 0;
                    if (good) {
                        draw(0, 2); sleep_ms(350);
                        if (!demo) { XUngrabKeyboard(dpy, CurrentTime); XUngrabPointer(dpy, CurrentTime); }
                        return 0;
                    }
                    shake();
                    if (++failures >= 3) sleep_ms(1500);   /* brute-force brake */
                    drain_events();
                    draw(0, 0);
                } else if (ks == XK_BackSpace) {
                    if (pwlen) pwd[--pwlen] = 0;
                    draw(0, 0);
                } else if (ks == XK_Escape) {
                    if (demo) return 1;
                    explicit_bzero(pwd, sizeof pwd); pwlen = 0; draw(0, 0);
                } else if ((ev.xkey.state & ControlMask) && ks == XK_u) {
                    explicit_bzero(pwd, sizeof pwd); pwlen = 0; draw(0, 0);
                } else if (num > 0 && !iscntrl((unsigned char)buf8[0]) && pwlen + num < MAXPW) {
                    memcpy(pwd + pwlen, buf8, num); pwlen += num;
                    draw(0, 0);
                }
            }
        }
        poll(&pfd, 1, 1000);
        {   /* refresh the clock when the minute changes */
            time_t t = time(NULL); struct tm *tm = localtime(&t);
            if (tm->tm_min != lastsec) { lastsec = tm->tm_min; draw(0, 0); }
        }
    }
}
