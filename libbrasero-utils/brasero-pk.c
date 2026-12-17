/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * Libbrasero-burn
 * Copyright (C) Luis Medinas 2008 <lmedinas@gmail.com>
 * Copyright (C) Philippe Rouquier 2008 <bonfire-app@wanadoo.fr>
 *
 * Libbrasero-burn is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * The Libbrasero-burn authors hereby grant permission for non-GPL compatible
 * GStreamer plugins to be used and distributed together with GStreamer
 * and Libbrasero-burn. This permission is above and beyond the permissions granted
 * by the GPL license by which Libbrasero-burn is covered. If you modify this code
 * you may extend this exception to your version of the code, but you are not
 * obligated to do so. If you do not wish to do so, delete this exception
 * statement from your version.
 *
 * Libbrasero-burn is distributed in the hope that it will be useful,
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

#ifdef HAVE_CONFIG_H
#  include <config.h>
#endif

#include <string.h>

#include <glib.h>
#include <gdk/gdk.h>

#include <gst/gst.h>

#include "brasero-misc.h"
#include "brasero-pk.h"

static GSList *already_tested = NULL;

typedef struct _BraseroPKPrivate BraseroPKPrivate;
struct _BraseroPKPrivate {
  GDBusConnection *connection;
  GDBusProxy *proxy;

  GVariant *values;
  GMainLoop *loop;
  gboolean res;
};


G_DEFINE_TYPE_WITH_PRIVATE (BraseroPK, brasero_pk, G_TYPE_OBJECT);

static void
brasero_pk_install_missing_files_result (GObject      *source_object,
                                         GAsyncResult *result,
                                         gpointer      user_data)
{
  GError *error = NULL;
  BraseroPKPrivate *priv = brasero_pk_get_instance_private (user_data);

  priv->proxy = G_DBUS_PROXY (source_object);

  priv->values = g_dbus_proxy_call_finish (priv->proxy,
                                           result,
                                           &error);

  if (priv->values == NULL) {
    if (error) {
      BRASERO_UTILS_LOG ("%s", error->message);
      g_error_free (error);
    }
  } else {
    g_variant_unref (priv->values);
    priv->values = NULL;
    priv->res = TRUE;
  }

  g_clear_object (&priv->proxy);

  if (priv->loop)
    g_main_loop_quit (priv->loop);
}

static void
brasero_pk_cancelled (GCancellable *cancel,
                      BraseroPK    *package)
{
  BraseroPKPrivate *priv = brasero_pk_get_instance_private (package);

  priv->res = FALSE;

  if (priv->loop)
    g_main_loop_quit (priv->loop);
}

static gboolean
brasero_pk_wait_for_call_end (BraseroPK    *package,
                              GCancellable *cancel)
{
  BraseroPKPrivate *priv;
  GMainLoop *loop;
  gulong sig_int;

  priv = brasero_pk_get_instance_private (package);

  loop = g_main_loop_new (NULL, FALSE);
  priv->loop = loop;

  sig_int = g_signal_connect (cancel,
                              "cancelled",
                              G_CALLBACK (brasero_pk_cancelled),
                              package);

  GDK_THREADS_LEAVE ();
  g_main_loop_run (loop);
  GDK_THREADS_ENTER ();

  g_signal_handler_disconnect (cancel, sig_int);

  g_main_loop_unref (loop);
  priv->loop = NULL;

  return priv->res;
}

static gboolean
brasero_pk_connect (BraseroPK *package)
{
  BraseroPKPrivate *priv;
  GError *error = NULL;

  priv = brasero_pk_get_instance_private (package);

  /* check dbus connections, exit if not valid */
  g_clear_object (&priv->connection);
  priv->connection = g_bus_get_sync (G_BUS_TYPE_SESSION, NULL, &error);
  if (priv->connection == NULL) {
    BRASERO_UTILS_LOG ("%s", error->message);
    g_error_free (error);
    return FALSE;
  }

  /* get a connection */
  g_clear_object (&priv->proxy);
  priv->proxy = g_dbus_proxy_new_sync (priv->connection,
                                       G_DBUS_PROXY_FLAGS_NONE,
                                       NULL,
                                       "org.freedesktop.PackageKit",
                                       "/org/freedesktop/PackageKit",
                                       "org.freedesktop.PackageKit.Modify2",
                                       NULL,
                                       &error);
  if (priv->proxy == NULL) {
    BRASERO_UTILS_LOG ("Cannot connect to session service: %s", error->message);
    g_error_free (error);
    return FALSE;
  }

  /* don't timeout, as dbus-glib sets the timeout ~25 seconds */
  g_dbus_proxy_set_default_timeout (priv->proxy, INT_MAX);

  return TRUE;
}

static gboolean
brasero_pk_install_file_requirement (BraseroPK    *package,
                                     GPtrArray    *missing_files,
                                     GCancellable *cancel)
{
  BraseroPKPrivate *priv;
  GVariantBuilder platform_data;

  priv = brasero_pk_get_instance_private (package);
  priv->res = FALSE;

  if (!brasero_pk_connect (package))
    return FALSE;

  g_variant_builder_init (&platform_data, G_VARIANT_TYPE ("a{sv}"));

  g_dbus_proxy_call (priv->proxy,
                     "InstallProvideFiles",
                     g_variant_new ("(^asssa{sv})",
                                    missing_files->pdata,
                                    "hide-confirm-search,hide-finished,hide-warning",
                                    "org.gnome.Brasero.desktop",
                                    &platform_data),
                     G_DBUS_CALL_FLAGS_NONE,
                     -1,
                     cancel,
                     brasero_pk_install_missing_files_result,
                     package);

  return brasero_pk_wait_for_call_end (package, cancel);
}

gboolean
brasero_pk_install_missing_app (BraseroPK    *package,
                                const gchar  *file_name,
                                GCancellable *cancel)
{
  gchar *path;
  gboolean res;
  GPtrArray *missing_files;

  if (g_path_is_absolute (file_name))
    path = g_strdup (file_name);
  else
    path = g_build_filename (SYSTEM_BINDIR, file_name, NULL);

  if (g_slist_find_custom (already_tested, path, (GCompareFunc)g_strcmp0)) {
    g_free (path);
    return FALSE;
  }
  already_tested = g_slist_prepend (already_tested, g_strdup (path));

  missing_files = g_ptr_array_new ();
  g_ptr_array_add (missing_files, path);
  g_ptr_array_add (missing_files, NULL);

  res = brasero_pk_install_file_requirement (package, missing_files, cancel);

  g_strfreev ((gchar **)missing_files->pdata);
  g_ptr_array_free (missing_files, FALSE);

  return res;
}

gboolean
brasero_pk_install_missing_library (BraseroPK    *package,
                                    const gchar  *library_name,
                                    GCancellable *cancel)
{
  gchar *path;
  gboolean res;
  GPtrArray *missing_files;

  if (g_path_is_absolute (library_name))
    path = g_strdup (library_name);
  else
    path = g_build_filename (SYSTEM_LIBDIR, library_name, NULL);

  if (g_slist_find_custom (already_tested, path, (GCompareFunc)g_strcmp0)) {
    g_free (path);
    return FALSE;
  }
  already_tested = g_slist_prepend (already_tested, g_strdup (path));

  missing_files = g_ptr_array_new ();
  g_ptr_array_add (missing_files, path);
  g_ptr_array_add (missing_files, NULL);

  res = brasero_pk_install_file_requirement (package, missing_files, cancel);

  g_strfreev ((gchar **)missing_files->pdata);
  g_ptr_array_free (missing_files, FALSE);

  return res;
}

gboolean
brasero_pk_install_gstreamer_plugin (BraseroPK    *package,
                                     const gchar  *element_name,
                                     GCancellable *cancel)
{
  gchar *filename;
  gchar *resource;
  const gchar *name;
  BraseroPKPrivate *priv;
  GPtrArray *missing_files;

  priv = brasero_pk_get_instance_private (package);

  /* Some GStreamer plugins bundle multiple elements under a single library name */
  if (!strncmp (element_name, "avenc_", 6) ||
      !strncmp (element_name, "avdec_", 6))
    name = "libav";
  else if (!strcmp (element_name, "rgvolume") ||
           !strcmp (element_name, "rganalysis"))
    name = "replaygain";
  else
    name = element_name;

  filename = g_strdup_printf ("libgst%s.so", name);
  resource = g_build_filename (GST_PLUGINS_DIR, filename, NULL);
  g_free (filename);

  if (g_slist_find_custom (already_tested, resource, (GCompareFunc)g_strcmp0)) {
    g_free (resource);
    return FALSE;
  }
  already_tested = g_slist_prepend (already_tested, g_strdup (resource));

  missing_files = g_ptr_array_new ();
  g_ptr_array_add (missing_files, resource);
  g_ptr_array_add (missing_files, NULL);

  priv->res = brasero_pk_install_file_requirement (package, missing_files, cancel);

  if (priv->res)
    priv->res = gst_update_registry ();

  g_strfreev ((gchar **)missing_files->pdata);
  g_ptr_array_free (missing_files, FALSE);

  return priv->res;
}

static void
brasero_pk_init (BraseroPK *object)
{}

static void
brasero_pk_finalize (GObject *object)
{
  BraseroPK *pk = BRASERO_PK (object);
  BraseroPKPrivate *priv;

  priv = brasero_pk_get_instance_private (pk);

  if (priv->loop)
    g_main_loop_quit (priv->loop);

  g_clear_object (&priv->proxy);
  g_clear_object (&priv->connection);

  G_OBJECT_CLASS (brasero_pk_parent_class)->finalize (object);
}

static void
brasero_pk_class_init (BraseroPKClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);

  object_class->finalize = brasero_pk_finalize;
}

BraseroPK *
brasero_pk_new (void)
{
  return g_object_new (BRASERO_TYPE_PK, NULL);
}
