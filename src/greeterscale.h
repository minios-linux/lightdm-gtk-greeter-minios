/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef GREETER_SCALE_H
#define GREETER_SCALE_H
#include <gtk/gtk.h>

gint greeter_auto_percent (gint w, gint h, gint mmw, gint mmh,
                           const gchar *connector);
void greeter_scale_widgets (GtkBuilder *builder, GtkWidget *panel, gint percent);
gint greeter_icon_pixels (const gchar *name, gint target);
void greeter_size_image (GtkImage *image, gint target);

#endif
