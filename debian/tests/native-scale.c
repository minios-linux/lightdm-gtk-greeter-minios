/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "greeterscale.h"
#include "greetermenubar.h"
#include <glib/gstdio.h>

static void
small_theme_bitmap (void)
{
    gchar *dir = g_dir_make_tmp ("greeter-icons-XXXXXX", NULL);
    gchar *path = g_build_filename (dir, "tiny-test-icon.png", NULL);
    GdkPixbuf *pix = gdk_pixbuf_new (GDK_COLORSPACE_RGB, TRUE, 8, 16, 16);
    gdk_pixbuf_fill (pix, 0xff00ffff);
    g_assert_true (gdk_pixbuf_save (pix, path, "png", NULL, NULL));
    gtk_icon_theme_append_search_path (gtk_icon_theme_get_default (), dir);
    g_assert_cmpint (greeter_icon_pixels ("tiny-test-icon", 28), ==, 16);
    g_object_unref (pix);
    g_remove (path);
    g_rmdir (dir);
    g_free (path);
    g_free (dir);
}

static void
policy (void)
{
    g_assert_cmpint (greeter_auto_percent (3840, 2160, 600, 340, "HDMI-1"), ==, 175);
    g_assert_cmpint (greeter_auto_percent (2160, 3840, 600, 340, "HDMI-1"), ==, 175);
    g_assert_cmpint (greeter_auto_percent (3840, 2160, 310, 174, "eDP-1"), ==, 200);
    g_assert_cmpint (greeter_auto_percent (1920, 1080, 510, 290, "DP-1"), ==, 100);
    g_assert_cmpint (greeter_auto_percent (3840, 2160, 0, 0, "DP-1"), ==, 100);
    g_assert_cmpint (greeter_auto_percent (3840, 2160, 310, 174, "Virtual-1"), ==, 100);
}

static void
monitor_changes (void)
{
    g_type_ensure (GREETER_MENU_BAR_TYPE);
    GtkBuilder *b = gtk_builder_new_from_file ("src/lightdm-gtk-greeter.glade");
    GtkWidget *panel = GTK_WIDGET (gtk_builder_get_object (b, "panel_window"));
    GtkWidget *entry = GTK_WIDGET (gtk_builder_get_object (b, "password_entry"));
    GtkWidget *grid = GTK_WIDGET (gtk_builder_get_object (b, "grid1"));
    gtk_entry_set_text (GTK_ENTRY (entry), "unfinished");
    guint base = gtk_grid_get_column_spacing (GTK_GRID (grid));
    gint base_w, h;
    gtk_widget_get_size_request (entry, &base_w, &h);
    const gint steps[] = {125, 150, 175, 200, 100, 150, 100};
    for (guint i = 0; i < G_N_ELEMENTS (steps); ++i) {
        greeter_scale_widgets (b, panel, steps[i]);
        gint w;
        gtk_widget_get_size_request (entry, &w, &h);
        g_assert_cmpint (w, ==, (base_w * steps[i] + 50) / 100);
        g_assert_cmpuint (gtk_grid_get_column_spacing (GTK_GRID (grid)), ==,
                          (base * steps[i] + 50) / 100);
        g_assert_cmpstr (gtk_entry_get_text (GTK_ENTRY (entry)), ==, "unfinished");
    }
    g_object_unref (b);
}

int
main (int argc, char **argv)
{
    gtk_test_init (&argc, &argv, NULL);
    g_test_add_func ("/greeter/policy", policy);
    g_test_add_func ("/greeter/monitor-changes", monitor_changes);
    g_test_add_func ("/greeter/no-bitmap-enlargement", small_theme_bitmap);
    return g_test_run ();
}
