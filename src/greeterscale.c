/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "greeterscale.h"
#include <math.h>

gint
greeter_auto_percent (gint w, gint h, gint mmw, gint mmh, const gchar *connector)
{
    if (w <= 0 || h <= 0 || mmw < 60 || mmh < 60 || mmw > 2200 || mmh > 2200)
        return 100;
    if (connector && (g_str_has_prefix (connector, "Virtual") ||
                      g_str_has_prefix (connector, "VNC") ||
                      g_str_has_prefix (connector, "XWAYLAND")))
        return 100;
    /* Some drivers report unrotated EDID dimensions for portrait outputs. */
    if ((w > h) != (mmw > mmh)) {
        gint tmp = mmw; mmw = mmh; mmh = tmp;
    }
    gdouble dx = 25.4 * w / mmw, dy = 25.4 * h / mmh;
    if (MIN (dx, dy) < 50 || MAX (dx, dy) > 500 || fabs (dx / dy - 1) > 0.15)
        return 100;
    gboolean internal = connector && (g_str_has_prefix (connector, "eDP") ||
                                      g_str_has_prefix (connector, "LVDS") ||
                                      g_str_has_prefix (connector, "DSI"));
    gdouble ratio = MIN (dx, dy) / (internal ? 125.0 : 96.0);
    gint limit = CLAMP (MIN (w, h) / 200, 4, 8);
    return ratio < 1.20 ? 100 : 25 * CLAMP ((gint) floor (4 * ratio + 0.5), 4, limit);
}

/* Keep the original builder metrics: A -> B -> A must not accumulate rounding. */
typedef struct {
    gint start, end, top, bottom, width, height, row, column, spacing, icon;
} Metrics;

static gint
scaled (gint value, gint percent)
{
    return value <= 0 ? value : (value * percent + 50) / 100;
}

/* GtkImage's pixel-size forces scaling even when the only theme asset is a
 * smaller bitmap. Limit that case; scalable symbolic icons keep GTK's native
 * recolouring and are rasterized at the requested size. */
gint
greeter_icon_pixels (const gchar *name, gint target)
{
    if (!name)
        return target;
    GtkIconInfo *info = gtk_icon_theme_lookup_icon (gtk_icon_theme_get_default (),
                                                   name, target, 0);
    if (info) {
        const gchar *path = gtk_icon_info_get_filename (info);
        gint width, height;
        GdkPixbufFormat *fmt = path ? gdk_pixbuf_get_file_info (path, &width, &height) : NULL;
        if (fmt && !gdk_pixbuf_format_is_scalable (fmt) && MAX (width, height) > 0)
            target = MIN (target, MAX (width, height));
        g_object_unref (info);
    }
    return target;
}

void
greeter_size_image (GtkImage *image, gint target)
{
    const gchar *name = NULL;
    if (gtk_image_get_storage_type (image) == GTK_IMAGE_ICON_NAME)
        gtk_image_get_icon_name (image, &name, NULL);
    gtk_image_set_pixel_size (image, greeter_icon_pixels (name, target));
}

static void
scale_widget (GtkWidget *w, gint percent)
{
    Metrics *m = g_object_get_data (G_OBJECT (w), "native-scale-metrics");
    if (!m) {
        m = g_new0 (Metrics, 1);
        m->start = gtk_widget_get_margin_start (w);
        m->end = gtk_widget_get_margin_end (w);
        m->top = gtk_widget_get_margin_top (w);
        m->bottom = gtk_widget_get_margin_bottom (w);
        gtk_widget_get_size_request (w, &m->width, &m->height);
        if (GTK_IS_GRID (w)) {
            m->row = gtk_grid_get_row_spacing (GTK_GRID (w));
            m->column = gtk_grid_get_column_spacing (GTK_GRID (w));
        }
        if (GTK_IS_BOX (w))
            m->spacing = gtk_box_get_spacing (GTK_BOX (w));
        if (GTK_IS_IMAGE (w)) {
            m->icon = gtk_image_get_pixel_size (GTK_IMAGE (w));
            if (m->icon < 0) {
                gint size, height;
                g_object_get (w, "icon-size", &size, NULL);
                if (!gtk_icon_size_lookup (size, &m->icon, &height))
                    m->icon = 16;
            }
        }
        g_object_set_data_full (G_OBJECT (w), "native-scale-metrics", m, g_free);
    }
    gtk_widget_set_margin_start (w, scaled (m->start, percent));
    gtk_widget_set_margin_end (w, scaled (m->end, percent));
    gtk_widget_set_margin_top (w, scaled (m->top, percent));
    gtk_widget_set_margin_bottom (w, scaled (m->bottom, percent));
    gtk_widget_set_size_request (w, scaled (m->width, percent), scaled (m->height, percent));
    if (GTK_IS_GRID (w)) {
        gtk_grid_set_row_spacing (GTK_GRID (w), scaled (m->row, percent));
        gtk_grid_set_column_spacing (GTK_GRID (w), scaled (m->column, percent));
    }
    if (GTK_IS_BOX (w))
        gtk_box_set_spacing (GTK_BOX (w), scaled (m->spacing, percent));
    if (GTK_IS_IMAGE (w))
        greeter_size_image (GTK_IMAGE (w), scaled (m->icon, percent));
}

static void
scale_panel_images (GtkWidget *w, gpointer data)
{
    if (GTK_IS_IMAGE (w))
        scale_widget (w, GPOINTER_TO_INT (data));
    if (GTK_IS_CONTAINER (w))
        gtk_container_foreach (GTK_CONTAINER (w), scale_panel_images, data);
}

void
greeter_scale_widgets (GtkBuilder *builder, GtkWidget *panel, gint percent)
{
    GSList *objects = gtk_builder_get_objects (builder);
    for (GSList *i = objects; i; i = i->next)
        if (GTK_IS_WIDGET (i->data))
            scale_widget (i->data, percent);
    g_slist_free (objects);
    scale_panel_images (panel, GINT_TO_POINTER (percent));
}
