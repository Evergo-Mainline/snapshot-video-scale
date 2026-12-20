/* SPDX-License-Identifier: MIT */
/*
 * LD_PRELOAD helper for GNOME Snapshot on the MT6833 evergo port.
 *
 * 1. Record a 768-pixel-wide VP8 video branch by default.  This keeps the
 *    recorded resolution high enough to be clear while still allowing the
 *    encoder to keep up on this SoC.
 * 2. Use bilinear scaling / linear chroma resampling and disable dithering
 *    on the GStreamer conversion elements to keep the image clean.
 * 3. Override Snapshot's broken VP8 target bitrate (2000 b/s) with 2 Mb/s.
 */
#define _GNU_SOURCE
#include <dlfcn.h>
#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef void GstCaps;
typedef void GstEncodingProfile;
typedef void GstBin;
typedef void GstElement;
typedef int gboolean;

static int is_snapshot(void)
{
    return strcmp(program_invocation_short_name, "snapshot") == 0;
}

static char *obj_name(void *obj)
{
    char *(*get_name)(void *) = dlsym(RTLD_DEFAULT, "gst_object_get_name");
    return (obj && get_name) ? get_name(obj) : NULL;
}

static void configure_element(GstElement *element)
{
    void (*free_string)(void *) = dlsym(RTLD_DEFAULT, "g_free");
    void (*set_arg)(void *, const char *, const char *) =
        dlsym(RTLD_DEFAULT, "gst_util_set_object_arg");

    if (!set_arg)
        return;

    char *name = obj_name(element);
    if (!name)
        return;

    char *factory = NULL;
    void *(*get_factory)(void *) = dlsym(RTLD_DEFAULT, "gst_element_get_factory");
    if (get_factory) {
        void *f = get_factory(element);
        if (f)
            factory = obj_name(f);
    }

    int is_convert = strstr(name, "videoconvert") != NULL ||
                     (factory && strcmp(factory, "videoconvert") == 0);
    int is_scale = strstr(name, "videoscale") != NULL ||
                   (factory && strcmp(factory, "videoscale") == 0);

    if (is_convert || is_scale) {
        set_arg(element, "dither", "none");
        if (is_scale) {
            set_arg(element, "method", "bilinear");
            set_arg(element, "chroma-resampler", "linear");
        }
    }

    if (strncmp(name, "vp8enc", 6) == 0) {
        int bitrate = 2000000;
        const char *env = getenv("SNAPSHOT_VIDEO_BITRATE");
        if (env && atoi(env) > 0)
            bitrate = atoi(env);

        /*
         * Snapshot sets target-bitrate=2000, which GStreamer interprets as
         * bits/sec (2 kbps); override it with a usable 2 Mbps rate.
         */
        void (*obj_set)(void *, const char *, ...) = dlsym(RTLD_DEFAULT, "g_object_set");
        if (obj_set)
            obj_set(element, "target-bitrate", bitrate, NULL);
    }

    if (factory && free_string)
        free_string(factory);
    if (free_string)
        free_string(name);
}

gboolean gst_bin_add(GstBin *bin, GstElement *element)
{
    static gboolean (*real)(GstBin *, GstElement *);
    if (!real)
        real = dlsym(RTLD_NEXT, "gst_bin_add");

    gboolean ret = real(bin, element);
    if (ret && is_snapshot())
        configure_element(element);

    return ret;
}

gboolean gst_bin_add_many(GstBin *bin, GstElement *element_1, ...)
{
    static gboolean (*real_many)(GstBin *, GstElement *, ...);
    static gboolean (*real_one)(GstBin *, GstElement *);
    if (!real_many)
        real_many = dlsym(RTLD_NEXT, "gst_bin_add_many");
    if (!real_one)
        real_one = dlsym(RTLD_NEXT, "gst_bin_add");

    GstElement *a[16] = { 0 };
    int n = 0;
    va_list args;
    va_start(args, element_1);
    for (GstElement *element = element_1; element && n < 16;
         element = va_arg(args, GstElement *))
        a[n++] = element;
    va_end(args);

    gboolean ret = 0;
    switch (n) {
    case 0:
        ret = 1;
        break;
    case 1:
        ret = real_many(bin, a[0], NULL);
        break;
    case 2:
        ret = real_many(bin, a[0], a[1], NULL);
        break;
    case 3:
        ret = real_many(bin, a[0], a[1], a[2], NULL);
        break;
    case 4:
        ret = real_many(bin, a[0], a[1], a[2], a[3], NULL);
        break;
    case 5:
        ret = real_many(bin, a[0], a[1], a[2], a[3], a[4], NULL);
        break;
    case 6:
        ret = real_many(bin, a[0], a[1], a[2], a[3], a[4], a[5], NULL);
        break;
    case 7:
        ret = real_many(bin, a[0], a[1], a[2], a[3], a[4], a[5], a[6], NULL);
        break;
    case 8:
        ret = real_many(bin, a[0], a[1], a[2], a[3], a[4], a[5], a[6], a[7],
                        NULL);
        break;
    case 9:
        ret = real_many(bin, a[0], a[1], a[2], a[3], a[4], a[5], a[6], a[7],
                        a[8], NULL);
        break;
    case 10:
        ret = real_many(bin, a[0], a[1], a[2], a[3], a[4], a[5], a[6], a[7],
                        a[8], a[9], NULL);
        break;
    case 11:
        ret = real_many(bin, a[0], a[1], a[2], a[3], a[4], a[5], a[6], a[7],
                        a[8], a[9], a[10], NULL);
        break;
    case 12:
        ret = real_many(bin, a[0], a[1], a[2], a[3], a[4], a[5], a[6], a[7],
                        a[8], a[9], a[10], a[11], NULL);
        break;
    default:
        ret = 1;
        for (int i = 0; i < n; i++)
            if (!real_one(bin, a[i]))
                ret = 0;
        break;
    }

    if (ret && is_snapshot())
        for (int i = 0; i < n; i++)
            configure_element(a[i]);

    return ret;
}

void gst_encoding_profile_set_format(GstEncodingProfile *profile, GstCaps *format)
{
    static void (*real)(GstEncodingProfile *, GstCaps *);
    if (!real)
        real = dlsym(RTLD_NEXT, "gst_encoding_profile_set_format");

    real(profile, format);

    if (!is_snapshot())
        return;

    char *(*caps_to_string)(const GstCaps *) = dlsym(RTLD_DEFAULT, "gst_caps_to_string");
    void (*free_string)(void *) = dlsym(RTLD_DEFAULT, "g_free");
    void (*set_restriction)(GstEncodingProfile *, GstCaps *) =
        dlsym(RTLD_NEXT, "gst_encoding_profile_set_restriction");
    GstCaps *(*caps_from_string)(const char *) = dlsym(RTLD_DEFAULT, "gst_caps_from_string");

    if (!caps_to_string || !set_restriction || !caps_from_string)
        return;

    char *name = caps_to_string(format);
    if (!name)
        return;

    if (strstr(name, "video/x-vp8")) {
        int width = 768;
        const char *env = getenv("SNAPSHOT_VIDEO_WIDTH");
        if (env && atoi(env) > 0)
            width = atoi(env);

        char buf[200];
        snprintf(buf, sizeof(buf),
                 "video/x-raw,width=(int)%d,height=(int)[16,2048],pixel-aspect-ratio=(fraction)1/1",
                 width);

        GstCaps *caps = caps_from_string(buf);
        if (caps)
            set_restriction(profile, caps);
    }

    if (free_string)
        free_string(name);
}
