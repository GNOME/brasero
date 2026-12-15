/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * Libbrasero-misc
 * Copyright (C) Philippe Rouquier 2005-2009 <bonfire-app@wanadoo.fr>
 *
 * Libbrasero-misc is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * The Libbrasero-misc authors hereby grant permission for non-GPL compatible
 * GStreamer plugins to be used and distributed together with GStreamer
 * and Libbrasero-misc. This permission is above and beyond the permissions granted
 * by the GPL license by which Libbrasero-burn is covered. If you modify this code
 * you may extend this exception to your version of the code, but you are not
 * obligated to do so. If you do not wish to do so, delete this exception
 * statement from your version.
 *
 * Libbrasero-misc is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU Library General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to:
 *  The Free Software Foundation, Inc.,
 *  51 Franklin Street, Fifth Floor
 *  Boston, MA  02110-1301, USA.
 */

#ifndef _BRASERO_TOOL_COLOR_PICKER_H_
#define _BRASERO_TOOL_COLOR_PICKER_H_

#include <glib-object.h>

#include <gtk/gtk.h>

G_BEGIN_DECLS

#define BRASERO_TYPE_TOOL_COLOR_PICKER             (brasero_tool_color_picker_get_type ())
#define BRASERO_TOOL_COLOR_PICKER(obj)             (G_TYPE_CHECK_INSTANCE_CAST ((obj), BRASERO_TYPE_TOOL_COLOR_PICKER, BraseroToolColorPicker))
#define BRASERO_TOOL_COLOR_PICKER_CLASS(klass)     (G_TYPE_CHECK_CLASS_CAST ((klass), BRASERO_TYPE_TOOL_COLOR_PICKER, BraseroToolColorPickerClass))
#define BRASERO_IS_TOOL_COLOR_PICKER(obj)          (G_TYPE_CHECK_INSTANCE_TYPE ((obj), BRASERO_TYPE_TOOL_COLOR_PICKER))
#define BRASERO_IS_TOOL_COLOR_PICKER_CLASS(klass)  (G_TYPE_CHECK_CLASS_TYPE ((klass), BRASERO_TYPE_TOOL_COLOR_PICKER))
#define BRASERO_TOOL_COLOR_PICKER_GET_CLASS(obj)   (G_TYPE_INSTANCE_GET_CLASS ((obj), BRASERO_TYPE_TOOL_COLOR_PICKER, BraseroToolColorPickerClass))

typedef struct _BraseroToolColorPickerClass BraseroToolColorPickerClass;
typedef struct _BraseroToolColorPicker BraseroToolColorPicker;

struct _BraseroToolColorPickerClass {
  GtkToolButtonClass parent_class;
};

struct _BraseroToolColorPicker {
  GtkToolButton parent_instance;
};

GType brasero_tool_color_picker_get_type (void) G_GNUC_CONST;

GtkWidget *
brasero_tool_color_picker_new (void);

void
brasero_tool_color_picker_set_text (BraseroToolColorPicker *picker,
                                    const gchar            *text);
void
brasero_tool_color_picker_set_color (BraseroToolColorPicker *picker,
                                     GdkColor               *color);
void
brasero_tool_color_picker_get_color (BraseroToolColorPicker *picker,
                                     GdkColor               *color);

G_END_DECLS

#endif /* _BRASERO_TOOL_COLOR_PICKER_H_ */
