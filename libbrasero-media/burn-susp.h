/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * Libbrasero-media
 * Copyright (C) Philippe Rouquier 2005-2009 <bonfire-app@wanadoo.fr>
 *
 * Libbrasero-media is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * The Libbrasero-media authors hereby grant permission for non-GPL compatible
 * GStreamer plugins to be used and distributed together with GStreamer
 * and Libbrasero-media. This permission is above and beyond the permissions granted
 * by the GPL license by which Libbrasero-media is covered. If you modify this code
 * you may extend this exception to your version of the code, but you are not
 * obligated to do so. If you do not wish to do so, delete this exception
 * statement from your version.
 *
 * Libbrasero-media is distributed in the hope that it will be useful,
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

#include <glib.h>

#ifndef _BURN_SUSP_H
#define _BURN_SUSP_H

G_BEGIN_DECLS

struct _BraseroSuspCtx {
  gchar *rr_name;

  gboolean has_SP;
  gboolean has_RE;
  gboolean has_RockRidge;

  gint32 CL_address;

  guint32 CE_address;
  guint32 CE_offset;
  guint32 CE_len;

  gint rr_parent;

  guchar skip;

  gboolean rr_name_continue;
};
typedef struct _BraseroSuspCtx BraseroSuspCtx;

void
brasero_susp_ctx_clean (BraseroSuspCtx *ctx);

gboolean
brasero_susp_read (BraseroSuspCtx *ctx,
                   gchar          *buffer,
                   guint           max);

G_END_DECLS

#endif /* _BURN_SUSP_H */
