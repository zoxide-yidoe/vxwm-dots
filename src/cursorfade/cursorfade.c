
#define _POSIX_C_SOURCE 200809L

#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/extensions/Xfixes.h>
#include <X11/extensions/Xrender.h>
#include <X11/extensions/shape.h>
#include <X11/extensions/XInput2.h>

#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#define DEFAULT_DELAY 3000
#define DEFAULT_FADE  300
#define FRAME_NS      8000000L

static Display *dpy;
static Window root, overlay;

static Visual *argb_visual;
static XRenderPictFormat *argb_format;

static Picture overlay_picture;
static Picture cursor_picture;
static Pixmap cursor_pixmap;
static GC cursor_gc;

static unsigned long cached_serial;
static int cursor_w, cursor_h;

static int native_hidden;
static int overlay_visible;
static int running = 1;

static int xi_opcode;
static int fixes_event_base;

static unsigned int delay_ms = DEFAULT_DELAY;
static unsigned int fade_ms = DEFAULT_FADE;

static uint64_t last_motion;
static int fading;

static void
handle_signal(int sig)
{
    (void)sig;
    running = 0;
}

static uint64_t
now_ms(void)
{
    struct timespec ts;

    clock_gettime(CLOCK_MONOTONIC, &ts);

    return (uint64_t)ts.tv_sec * 1000ULL +
           (uint64_t)ts.tv_nsec / 1000000ULL;
}

static void
clear_cursor_cache(void)
{
    if (cursor_picture)
        XRenderFreePicture(dpy, cursor_picture);

    if (cursor_pixmap)
        XFreePixmap(dpy, cursor_pixmap);

    if (cursor_gc)
        XFreeGC(dpy, cursor_gc);

    cursor_picture = None;
    cursor_pixmap = None;
    cursor_gc = None;

    cached_serial = 0;
}

static int
cache_cursor(XFixesCursorImage *ci)
{
    XImage *image;
    size_t data_size;
    int x, y;

    clear_cursor_cache();

    cursor_w = (int)ci->width;
    cursor_h = (int)ci->height;

    if (cursor_w <= 0 || cursor_h <= 0)
        return 0;

    cursor_pixmap = XCreatePixmap(
        dpy, root,
        (unsigned int)cursor_w,
        (unsigned int)cursor_h,
        32
    );

    if (!cursor_pixmap)
        return 0;

    image = XCreateImage(
        dpy,
        argb_visual,
        32,
        ZPixmap,
        0,
        NULL,
        (unsigned int)cursor_w,
        (unsigned int)cursor_h,
        32,
        0
    );

    if (!image) {
        clear_cursor_cache();
        return 0;
    }

    data_size = (size_t)image->bytes_per_line *
                (size_t)image->height;

    image->data = calloc(1, data_size);

    if (!image->data) {
        image->data = NULL;
        XDestroyImage(image);
        clear_cursor_cache();
        return 0;
    }

    for (y = 0; y < cursor_h; y++) {
        for (x = 0; x < cursor_w; x++) {
            unsigned long pixel =
                ci->pixels[(size_t)y * cursor_w + x];

            XPutPixel(image, x, y, pixel & 0xffffffffUL);
        }
    }

    cursor_gc = XCreateGC(dpy, cursor_pixmap, 0, NULL);

    if (!cursor_gc) {
        XDestroyImage(image);
        clear_cursor_cache();
        return 0;
    }

    XPutImage(
        dpy,
        cursor_pixmap,
        cursor_gc,
        image,
        0, 0, 0, 0,
        (unsigned int)cursor_w,
        (unsigned int)cursor_h
    );

    XDestroyImage(image);

    cursor_picture = XRenderCreatePicture(
        dpy,
        cursor_pixmap,
        argb_format,
        0,
        NULL
    );

    if (!cursor_picture) {
        clear_cursor_cache();
        return 0;
    }

    cached_serial = ci->cursor_serial;

    return 1;
}

static void
hide_overlay(void)
{
    if (overlay_visible) {
        XUnmapWindow(dpy, overlay);
        overlay_visible = 0;
    }
}

static void
hide_native_cursor(void)
{
    if (!native_hidden) {
        XFixesHideCursor(dpy, root);
        native_hidden = 1;
    }
}

static void
show_native_cursor(void)
{
    if (native_hidden) {
        XFixesShowCursor(dpy, root);
        native_hidden = 0;
    }
}

static void
show_real_cursor(void)
{
    hide_overlay();
    show_native_cursor();
}

static int
draw_cursor(XFixesCursorImage *ci, unsigned short alpha)
{
    XRenderColor color = {
        65535, 65535, 65535, alpha
    };

    Picture mask;

    if (!cursor_picture ||
        cached_serial != ci->cursor_serial) {

        if (!cache_cursor(ci))
            return 0;
    }

    if (!native_hidden)
        hide_native_cursor();

    XMoveResizeWindow(
        dpy,
        overlay,
        (int)ci->x - (int)ci->xhot,
        (int)ci->y - (int)ci->yhot,
        (unsigned int)cursor_w,
        (unsigned int)cursor_h
    );

    XRenderFillRectangle(
        dpy,
        PictOpSrc,
        overlay_picture,
        &(XRenderColor){0, 0, 0, 0},
        0, 0,
        (unsigned int)cursor_w,
        (unsigned int)cursor_h
    );

    mask = XRenderCreateSolidFill(dpy, &color);

    if (!mask)
        return 0;

    XRenderComposite(
        dpy,
        PictOpOver,
        cursor_picture,
        mask,
        overlay_picture,
        0, 0, 0, 0, 0, 0,
        (unsigned int)cursor_w,
        (unsigned int)cursor_h
    );

    XRenderFreePicture(dpy, mask);

    if (!overlay_visible) {
        XMapRaised(dpy, overlay);
        overlay_visible = 1;
    } else {
        XRaiseWindow(dpy, overlay);
    }

    return 1;
}

static void
start_fade(void)
{
    XFixesCursorImage *ci;

    ci = XFixesGetCursorImage(dpy);

    if (!ci)
        return;

    if (draw_cursor(ci, 65535))
        fading = 1;

    XFree(ci);
}

static void
update_fade(uint64_t elapsed)
{
    XFixesCursorImage *ci;
    unsigned short alpha;

    if (fade_ms == 0)
        alpha = 0;
    else if (elapsed >= fade_ms)
        alpha = 0;
    else
        alpha = (unsigned short)(
            65535ULL * (fade_ms - elapsed) / fade_ms
        );

    ci = XFixesGetCursorImage(dpy);

    if (!ci)
        return;

    if (draw_cursor(ci, alpha) && elapsed >= fade_ms) {
        /*
         * The native cursor stays hidden.
         * The transparent overlay is no longer needed.
         */
        hide_overlay();
        fading = 0;
    }

    XFree(ci);
}

static int
setup_argb_visual(void)
{
    XVisualInfo template;
    XVisualInfo *visuals;
    int count = 0;
    int i;

    template.screen = DefaultScreen(dpy);
    template.depth = 32;
    template.class = TrueColor;

    visuals = XGetVisualInfo(
        dpy,
        VisualScreenMask |
        VisualDepthMask |
        VisualClassMask,
        &template,
        &count
    );

    if (!visuals)
        return 0;

    for (i = 0; i < count; i++) {
        XRenderPictFormat *format =
            XRenderFindVisualFormat(dpy, visuals[i].visual);

        if (format &&
            format->type == PictTypeDirect &&
            format->direct.alphaMask) {

            argb_visual = visuals[i].visual;
            argb_format = format;
            break;
        }
    }

    XFree(visuals);

    return argb_visual != NULL;
}

static int
setup_overlay(void)
{
    XSetWindowAttributes attrs;

    attrs.override_redirect = True;
    attrs.background_pixel = 0;
    attrs.border_pixel = 0;

    attrs.colormap = XCreateColormap(
        dpy,
        root,
        argb_visual,
        AllocNone
    );

    overlay = XCreateWindow(
        dpy,
        root,
        0, 0, 1, 1,
        0,
        32,
        InputOutput,
        argb_visual,
        CWOverrideRedirect |
        CWBackPixel |
        CWBorderPixel |
        CWColormap,
        &attrs
    );

    if (!overlay)
        return 0;

    overlay_picture = XRenderCreatePicture(
        dpy,
        overlay,
        argb_format,
        0,
        NULL
    );

    if (!overlay_picture)
        return 0;

    /*
     * The overlay must never intercept mouse clicks.
     */
    {
        XserverRegion empty =
            XFixesCreateRegion(dpy, NULL, 0);

        XFixesSetWindowShapeRegion(
            dpy,
            overlay,
            ShapeInput,
            0, 0,
            empty
        );

        XFixesDestroyRegion(dpy, empty);
    }

    /* Keep it unmapped until the fade begins. */
    return 1;
}

static int
setup_mouse_events(void)
{
    int major = 2;
    int minor = 0;

    unsigned char mask[XIMaskLen(XI_RawMotion)] = {0};

    XIEventMask event_mask;

    if (XIQueryVersion(dpy, &major, &minor) != Success) {
        fprintf(stderr, "cursorfade: XInput2 unavailable\n");
        return 0;
    }

    XISetMask(mask, XI_RawMotion);

    event_mask.deviceid = XIAllMasterDevices;
    event_mask.mask_len = sizeof(mask);
    event_mask.mask = mask;

    if (XISelectEvents(
        dpy,
        root,
        &event_mask,
        1
    ) != Success) {
        fprintf(stderr, "cursorfade: cannot select mouse events\n");
        return 0;
    }

    return 1;
}

static void
process_events(void)
{
    while (XPending(dpy)) {
        XEvent ev;

        XNextEvent(dpy, &ev);

        if (ev.type == GenericEvent &&
            ev.xcookie.extension == xi_opcode &&
            XGetEventData(dpy, &ev.xcookie)) {

            if (ev.xcookie.evtype == XI_RawMotion) {
                last_motion = now_ms();

                if (fading)
                    fading = 0;

                show_real_cursor();
            }

            XFreeEventData(dpy, &ev.xcookie);
        }

        /*
         * If an application changes the cursor while fading,
         * refresh the cached cursor image.
         */
        if (ev.type == fixes_event_base + XFixesCursorNotify) {
            if (fading)
                clear_cursor_cache();
        }
    }
}

static void
cleanup(void)
{
    if (!dpy)
        return;

    show_real_cursor();

    clear_cursor_cache();

    if (overlay_picture)
        XRenderFreePicture(dpy, overlay_picture);

    if (overlay)
        XDestroyWindow(dpy, overlay);

    XSync(dpy, False);
    XCloseDisplay(dpy);
}

static void
usage(const char *name)
{
    fprintf(stderr,
        "Usage: %s [-t delay_ms] [-f fade_ms]\n"
        "\n"
        "  -t  Mouse inactivity delay (default 3000 ms)\n"
        "  -f  Fade duration (default 300 ms)\n"
        "  -h  Show this help\n",
        name
    );
}

int
main(int argc, char **argv)
{
    int opt;
    int error_base;

    struct timespec frame_time = {
        0, FRAME_NS
    };

    while ((opt = getopt(argc, argv, "t:f:h")) != -1) {
        char *end;
        unsigned long value;

        switch (opt) {
        case 't':
        case 'f':
            value = strtoul(optarg, &end, 10);

            if (*optarg == '\0' || *end != '\0' ||
                value > 600000) {
                usage(argv[0]);
                return 1;
            }

            if (opt == 't')
                delay_ms = (unsigned int)value;
            else
                fade_ms = (unsigned int)value;

            break;

        case 'h':
            usage(argv[0]);
            return 0;

        default:
            usage(argv[0]);
            return 1;
        }
    }

    signal(SIGINT, handle_signal);
    signal(SIGTERM, handle_signal);

    dpy = XOpenDisplay(NULL);

    if (!dpy) {
        fprintf(stderr, "cursorfade: cannot open X display\n");
        return 1;
    }

    root = DefaultRootWindow(dpy);

    if (!XFixesQueryExtension(
        dpy, &fixes_event_base, &error_base)) {
        fprintf(stderr, "cursorfade: XFixes unavailable\n");
        cleanup();
        return 1;
    }

    if (!XRenderQueryExtension(dpy, &xi_opcode, &error_base)) {
        fprintf(stderr, "cursorfade: XRender unavailable\n");
        cleanup();
        return 1;
    }

    if (!XQueryExtension(
        dpy, "XInputExtension", &xi_opcode,
        &error_base, &error_base)) {
        fprintf(stderr, "cursorfade: XInput unavailable\n");
        cleanup();
        return 1;
    }

    if (!setup_argb_visual() ||
        !setup_overlay() ||
        !setup_mouse_events()) {
        fprintf(stderr, "cursorfade: initialization failed\n");
        cleanup();
        return 1;
    }

    XFixesSelectCursorInput(
        dpy,
        root,
        XFixesDisplayCursorNotifyMask
    );

    last_motion = now_ms();

    fprintf(stderr,
        "cursorfade: running\n"
        "  Mouse delay: %u ms\n"
        "  Fade time:   %u ms\n"
        "  Keyboard:    ignored\n"
        "  Press Ctrl+C to exit\n",
        delay_ms,
        fade_ms
    );

    while (running) {
        uint64_t elapsed;
        uint64_t current = now_ms();

        process_events();

        elapsed = current - last_motion;

        if (!fading && !native_hidden && elapsed >= delay_ms) {
            start_fade();
        }

        if (fading) {
            current = now_ms();
            elapsed = current - last_motion;

            if (elapsed >= delay_ms)
                update_fade(elapsed - delay_ms);
        }

        XFlush(dpy);

        nanosleep(&frame_time, NULL);
    }

    cleanup();

    fprintf(stderr, "cursorfade: stopped\n");

    return 0;
}
