/* -*- Mode: C; indent-tabs-mode: nil; c-basic-offset: 2; tab-width: 2 -*- */
/*
 * Copyright (C) 2003 Novell, Inc.
 * Copyright (C) 2003-2004 Red Hat, Inc.
 * Copyright (C) 2005 William Jon McCann <mccann@jhu.edu>
 * Copyright (C) 2008-2009 Philippe Rouquier <bonfire-app@wanadoo.fr> (modified to work with brasero)
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License as
 * published by the Free Software Foundation; either version 2 of the
 * License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * General Public License for more details.
 *
 * You should have received a copy of the GNU General Public
 * License along with this program; if not, write to the
 * Free Software Foundation, Inc., 51 Franklin Street, Fifth Floor,
 * Boston, MA 02110-1301, USA.
 *
 */

#include "config.h"

#include <stdlib.h>
#include <string.h>
#include <glib/gi18n-lib.h>

#include <nautilus-extension.h>

#define NAUTILUS_TYPE_DISC_BURN  (nautilus_disc_burn_get_type ())
#define NAUTILUS_DISC_BURN(o)    (G_TYPE_CHECK_INSTANCE_CAST ((o), NAUTILUS_TYPE_DISC_BURN, NautilusDiscBurn))
#define NAUTILUS_IS_DISC_BURN(o) (G_TYPE_CHECK_INSTANCE_TYPE ((o), NAUTILUS_TYPE_DISC_BURN))

typedef struct {
  GObject parent;
} NautilusDiscBurn;

typedef struct {
  GObjectClass parent_class;
} NautilusDiscBurnClass;

static GType nautilus_disc_burn_get_type (void);
static void  nautilus_disc_burn_register_type (GTypeModule *module);

static void
nautilus_disc_burn_menu_provider_iface_init (NautilusMenuProviderInterface *iface);

static void
nautilus_disc_burn_properties_model_provider_iface_init (NautilusPropertiesModelProviderInterface *iface);

/*#define DEBUG_PRINT(format_MACRO,...)           g_print (format_MACRO, ##__VA_ARGS__); */
#define DEBUG_PRINT(format_MACRO, ...)

G_DEFINE_DYNAMIC_TYPE_EXTENDED (NautilusDiscBurn,
                                nautilus_disc_burn,
                                G_TYPE_OBJECT,
                                0,
                                G_IMPLEMENT_INTERFACE_DYNAMIC (NAUTILUS_TYPE_MENU_PROVIDER,
                                                               nautilus_disc_burn_menu_provider_iface_init)
                                G_IMPLEMENT_INTERFACE_DYNAMIC (NAUTILUS_TYPE_PROPERTIES_MODEL_PROVIDER,
                                                               nautilus_disc_burn_properties_model_provider_iface_init));

typedef struct {
  gboolean is_optical;
  gboolean is_blank;
  gboolean is_rewritable;
  gboolean has_data;
  guint32 num_tracks;
  guint32 num_audio_tracks;
  guint32 num_data_tracks;
  guint32 num_sessions;
  gchar *media;
} OpticalDriveInfo;

static void
optical_drive_info_clear (OpticalDriveInfo *info)
{
  g_clear_pointer (&info->media, g_free);
}

G_DEFINE_AUTO_CLEANUP_CLEAR_FUNC (OpticalDriveInfo, optical_drive_info_clear)

static const gchar *
format_optical_media_type (const gchar *media)
{
  if (media == NULL)
    return _("Optical Disc");

  if (g_strcmp0 (media, "optical_cd") == 0)
    return "CD-ROM";
  if (g_strcmp0 (media, "optical_cd_r") == 0)
    return "CD-R";
  if (g_strcmp0 (media, "optical_cd_rw") == 0)
    return "CD-RW";
  if (g_strcmp0 (media, "optical_dvd") == 0)
    return "DVD-ROM";
  if (g_strcmp0 (media, "optical_dvd_r") == 0)
    return "DVD-R";
  if (g_strcmp0 (media, "optical_dvd_rw") == 0)
    return "DVD-RW";
  if (g_strcmp0 (media, "optical_dvd_ram") == 0)
    return "DVD-RAM";
  if (g_strcmp0 (media, "optical_dvd_plus_r") == 0)
    return "DVD+R";
  if (g_strcmp0 (media, "optical_dvd_plus_rw") == 0)
    return "DVD+RW";
  if (g_strcmp0 (media, "optical_dvd_plus_r_dl") == 0)
    return "DVD+R DL";
  if (g_strcmp0 (media, "optical_dvd_plus_rw_dl") == 0)
    return "DVD+RW DL";
  if (g_strcmp0 (media, "optical_bd") == 0)
    return "BD-ROM";
  if (g_strcmp0 (media, "optical_bd_r") == 0)
    return "BD-R";
  if (g_strcmp0 (media, "optical_bd_re") == 0)
    return "BD-RE";
  if (g_strcmp0 (media, "optical_hddvd") == 0)
    return "HD DVD";
  if (g_strcmp0 (media, "optical_hddvd_r") == 0)
    return "HD DVD-R";
  if (g_strcmp0 (media, "optical_hddvd_rw") == 0)
    return "HD DVD-RW";

  return _("Optical Disc");
}

static gboolean
get_optical_drive_info (const gchar      *device_path,
                        OpticalDriveInfo *info)
{
  g_autoptr (GDBusConnection) bus = NULL;
  g_autofree gchar *device_name = NULL;
  g_autofree gchar *block_path = NULL;
  g_autoptr (GVariant) block_result = NULL;
  g_autoptr (GVariant) drive_var = NULL;
  g_autoptr (GVariant) drive_result = NULL;
  g_autoptr (GVariant) props = NULL;
  const gchar *drive_path = NULL;
  GVariantDict dict;
  gboolean optical = FALSE;
  gboolean optical_blank = FALSE;
  guint32 num_tracks = 0;
  guint32 num_audio_tracks = 0;
  guint32 num_data_tracks = 0;
  guint32 num_sessions = 0;
  const gchar *media = NULL;

  bus = g_bus_get_sync (G_BUS_TYPE_SYSTEM, NULL, NULL);
  if (bus == NULL) {
    return FALSE;
  }

  device_name = g_path_get_basename (device_path);
  block_path = g_strconcat ("/org/freedesktop/UDisks2/block_devices/", device_name, NULL);
  if (!g_variant_is_object_path (block_path)) {
    return FALSE;
  }

  block_result = g_dbus_connection_call_sync (bus,
                                              "org.freedesktop.UDisks2",
                                              block_path,
                                              "org.freedesktop.DBus.Properties",
                                              "Get",
                                              g_variant_new ("(ss)",
                                                             "org.freedesktop.UDisks2.Block",
                                                             "Drive"),
                                              G_VARIANT_TYPE ("(v)"),
                                              G_DBUS_CALL_FLAGS_NONE,
                                              -1,
                                              NULL,
                                              NULL);
  if (block_result == NULL) {
    return FALSE;
  }

  g_variant_get (block_result, "(v)", &drive_var);
  if (!g_variant_is_of_type (drive_var, G_VARIANT_TYPE_OBJECT_PATH)) {
    return FALSE;
  }

  drive_path = g_variant_get_string (drive_var, NULL);
  if (drive_path == NULL || g_strcmp0 (drive_path, "/") == 0) {
    return FALSE;
  }

  drive_result = g_dbus_connection_call_sync (bus,
                                              "org.freedesktop.UDisks2",
                                              drive_path,
                                              "org.freedesktop.DBus.Properties",
                                              "GetAll",
                                              g_variant_new ("(s)",
                                                             "org.freedesktop.UDisks2.Drive"),
                                              G_VARIANT_TYPE ("(a{sv})"),
                                              G_DBUS_CALL_FLAGS_NONE,
                                              -1,
                                              NULL,
                                              NULL);
  if (drive_result == NULL) {
    return FALSE;
  }

  props = g_variant_get_child_value (drive_result, 0);
  g_variant_dict_init (&dict, props);
  g_variant_dict_lookup (&dict, "Optical", "b", &optical);
  g_variant_dict_lookup (&dict, "OpticalBlank", "b", &optical_blank);
  g_variant_dict_lookup (&dict, "OpticalNumTracks", "u", &num_tracks);
  g_variant_dict_lookup (&dict, "OpticalNumAudioTracks", "u", &num_audio_tracks);
  g_variant_dict_lookup (&dict, "OpticalNumDataTracks", "u", &num_data_tracks);
  g_variant_dict_lookup (&dict, "OpticalNumSessions", "u", &num_sessions);
  g_variant_dict_lookup (&dict, "Media", "&s", &media);

  info->is_optical = optical;
  info->is_blank = optical_blank;
  info->num_tracks = num_tracks;
  info->num_audio_tracks = num_audio_tracks;
  info->num_data_tracks = num_data_tracks;
  info->num_sessions = num_sessions;
  info->has_data = (num_data_tracks > 0);
  info->media = g_strdup (media);
  info->is_rewritable = (media != NULL)
                        && (g_strcmp0 (media, "optical_cd_rw") == 0
                            || g_strcmp0 (media, "optical_dvd_rw") == 0
                            || g_strcmp0 (media, "optical_dvd_ram") == 0
                            || g_strcmp0 (media, "optical_dvd_plus_rw") == 0
                            || g_strcmp0 (media, "optical_dvd_plus_rw_dl") == 0
                            || g_strcmp0 (media, "optical_bd_re") == 0
                            || g_strcmp0 (media, "optical_hddvd_rw") == 0);

  g_variant_dict_clear (&dict);

  return TRUE;
}

static GVolume *
drive_get_first_volume (GDrive *drive)
{
  GVolume *volume;
  GList *volumes;

  volumes = g_drive_get_volumes (drive);

  volume = g_list_nth_data (volumes, 0);

  if (volume != NULL) {
    g_object_ref (volume);
  }

  g_list_foreach (volumes, (GFunc)g_object_unref, NULL);
  g_list_free (volumes);

  return volume;
}

static gchar *
get_optical_device_path_for_file (NautilusFileInfo *file_info)
{
  g_autoptr (GMount) mount = NULL;
  g_autoptr (GDrive) drive = NULL;
  g_autoptr (GVolume) volume = NULL;

  /*
   * We handle two cases here.  The selection is:
   *  A) a volume
   *  B) a drive
   *
   * This is because there is very little distinction between
   * the two for CD/DVD media
   */
  mount = nautilus_file_info_get_mount (file_info);
  if (mount != NULL) {
    drive = g_mount_get_drive (mount);
    volume = g_mount_get_volume (mount);
  }

  if (drive == NULL && volume != NULL) {
    /* case A */
    drive = g_volume_get_drive (volume);
  } else if (volume == NULL && drive != NULL) {
    /* case B */
    volume = drive_get_first_volume (drive);
  }

  if (drive == NULL || volume == NULL) {
    return NULL;
  }

  return g_volume_get_identifier (volume, G_VOLUME_IDENTIFIER_KIND_UNIX_DEVICE);
}

static void
launch_brasero (const gchar * const *argv)
{
  g_autoptr (GError) error = NULL;
  g_autoptr (GSubprocess) proc = NULL;
  g_autoptr (GPtrArray) full_argv = NULL;

  if (argv == NULL || argv[0] == NULL)
    return;

  full_argv = g_ptr_array_new ();
  g_ptr_array_add (full_argv, (gpointer)argv[0]);
  g_ptr_array_add (full_argv, "--no-existing-session");
  for (gsize i = 1; argv[i] != NULL; i++) {
    g_ptr_array_add (full_argv, (gpointer)argv[i]);
  }
  g_ptr_array_add (full_argv, NULL);

  proc = g_subprocess_newv ((const gchar * const *)full_argv->pdata,
                            G_SUBPROCESS_FLAGS_NONE,
                            &error);
  if (proc == NULL) {
    g_warning ("Failed to launch brasero: %s", error->message);
  }
}

static void
write_iso_activate_cb (NautilusMenuItem *item,
                       gpointer          user_data)
{
  const gchar *uri;
  g_autofree gchar *image_arg = NULL;

  uri = g_object_get_data (G_OBJECT (item), "image_uri");
  if (uri == NULL)
    return;

  image_arg = g_strconcat ("--image=", uri, NULL);
  const gchar *argv[] = { "brasero", image_arg, NULL };
  launch_brasero (argv);
}

static void
copy_disc_activate_cb (NautilusMenuItem *item,
                       gpointer          user_data)
{
  const gchar *device_path;
  g_autofree gchar *copy_arg = NULL;

  device_path = g_object_get_data (G_OBJECT (item), "drive_device_path");
  if (device_path == NULL)
    return;

  copy_arg = g_strconcat ("--copy=", device_path, NULL);
  const gchar *argv[] = { "brasero", copy_arg, NULL };
  launch_brasero (argv);
}

static void
blank_disc_activate_cb (NautilusMenuItem *item,
                        gpointer          user_data)
{
  const gchar *device_path;
  g_autofree gchar *device_arg = NULL;

  device_path = g_object_get_data (G_OBJECT (item), "drive_device_path");
  if (device_path == NULL)
    return;

  device_arg = g_strconcat ("--device=", device_path, NULL);
  const gchar *argv[] = { "brasero", "--blank", device_arg, NULL };
  launch_brasero (argv);
}

static void
check_disc_activate_cb (NautilusMenuItem *item,
                        gpointer          user_data)
{
  const gchar *device_path;
  g_autofree gchar *device_arg = NULL;

  device_path = g_object_get_data (G_OBJECT (item), "drive_device_path");
  if (device_path == NULL)
    return;

  device_arg = g_strconcat ("--device=", device_path, NULL);
  const gchar *argv[] = { "brasero", "--check", device_arg, NULL };
  launch_brasero (argv);
}

static void
burn_selection_activate_cb (NautilusMenuItem *item,
                            gpointer          user_data)
{
  const gchar *project_flag = user_data;
  gchar **uris;
  g_autoptr (GPtrArray) argv = NULL;

  uris = g_object_get_data (G_OBJECT (item), "uris");
  if (uris == NULL || uris[0] == NULL)
    return;

  argv = g_ptr_array_new ();
  g_ptr_array_add (argv, "brasero");
  g_ptr_array_add (argv, (gpointer)project_flag);
  g_ptr_array_add (argv, "--immediately");
  for (gsize i = 0; uris[i] != NULL; i++) {
    g_ptr_array_add (argv, uris[i]);
  }
  g_ptr_array_add (argv, NULL);

  launch_brasero ((const gchar * const *)argv->pdata);
}

static gboolean
is_disc_image_mime_type (const gchar *mime_type)
{
  if (mime_type == NULL)
    return FALSE;

  return (strcmp (mime_type, "application/x-iso-image") == 0)
         || (strcmp (mime_type, "application/vnd.efi.iso") == 0)
         || (strcmp (mime_type, "application/x-cd-image") == 0)
         || (strcmp (mime_type, "application/x-cue") == 0)
         || (strcmp (mime_type, "application/x-toc") == 0)
         || (strcmp (mime_type, "application/x-cdrdao-toc") == 0);
}

static NautilusMenuItem *
create_burn_selection_item (const gchar *name,
                            const gchar *label,
                            const gchar *tip,
                            const gchar *icon,
                            const gchar *project_flag,
                            GStrv        uris)
{
  NautilusMenuItem *item;

  item = nautilus_menu_item_new (name, label, tip, icon);
  g_object_set_data_full (G_OBJECT (item), "uris", g_strdupv (uris), (GDestroyNotify)g_strfreev);
  g_signal_connect (item, "activate",
                    G_CALLBACK (burn_selection_activate_cb),
                    (gpointer)project_flag);
  return item;
}

static GList *
nautilus_disc_burn_get_file_items (NautilusMenuProvider *provider,
                                   GList                *selection)
{
  GList *items = NULL;
  NautilusMenuItem *item;
  g_autoptr (GPtrArray) uris = NULL;
  gboolean all_audio = TRUE;
  gboolean all_video = TRUE;

  DEBUG_PRINT ("Getting file items\n");

  if (selection == NULL) {
    return NULL;
  }

  /* Single-selection special cases: optical disc mount or disc image file */
  if (selection->next == NULL) {
    NautilusFileInfo *file_info = NAUTILUS_FILE_INFO (selection->data);
    g_autofree gchar *device_path = NULL;
    g_autofree gchar *mime_type = NULL;

    if (nautilus_file_info_is_gone (file_info)) {
      return NULL;
    }

    device_path = get_optical_device_path_for_file (file_info);
    if (device_path != NULL) {
      g_auto (OpticalDriveInfo) info = { 0 };

      if (get_optical_drive_info (device_path, &info) && info.is_optical) {
        if (!info.is_blank) {
          /* user may want to copy it ... */
          item = nautilus_menu_item_new ("NautilusDiscBurn::copy_disc",
                                         _("_Copy Disc…"),
                                         _("Create a copy of this CD or DVD"),
                                         "media-optical-copy");
          g_object_set_data_full (G_OBJECT (item), "drive_device_path", g_strdup (device_path), g_free);
          g_signal_connect (item, "activate", G_CALLBACK (copy_disc_activate_cb), NULL);
          items = g_list_append (items, item);

          if (info.is_rewritable) {
            /* ... or if it's a rewritable medium to blank it ... */
            item = nautilus_menu_item_new ("NautilusDiscBurn::blank_disc",
                                           _("_Blank Disc…"),
                                           _("Blank this CD or DVD"),
                                           "media-optical-blank");
            g_object_set_data_full (G_OBJECT (item), "drive_device_path", g_strdup (device_path), g_free);
            g_signal_connect (item, "activate", G_CALLBACK (blank_disc_activate_cb), NULL);
            items = g_list_append (items, item);
          }

          if (info.has_data) {
            /* ... or verify medium. */
            item = nautilus_menu_item_new ("NautilusDiscBurn::check_disc",
                                           _("_Check Disc…"),
                                           _("Check the data integrity on this CD or DVD"),
                                           NULL);
            g_object_set_data_full (G_OBJECT (item), "drive_device_path", g_strdup (device_path), g_free);
            g_signal_connect (item, "activate", G_CALLBACK (check_disc_activate_cb), NULL);
            items = g_list_append (items, item);
          }
        }

        return items;
      }
    }

    mime_type = nautilus_file_info_get_mime_type (file_info);
    DEBUG_PRINT ("Mime type: %s\n", mime_type);
    if (is_disc_image_mime_type (mime_type)) {
      g_autofree gchar *uri = nautilus_file_info_get_uri (file_info);

      if (uri != NULL) {
        item = nautilus_menu_item_new ("NautilusDiscBurn::write_iso",
                                       _("_Write to Disc…"),
                                       _("Write disc image to a CD or DVD"),
                                       "media-optical-data-new");
        g_object_set_data_full (G_OBJECT (item), "image_uri", g_steal_pointer (&uri), g_free);
        g_signal_connect (item, "activate", G_CALLBACK (write_iso_activate_cb), NULL);
        items = g_list_append (items, item);
      }

      return items;
    }
  }

  /* General file/folder selection: burn as Data, Audio, or Video disc */
  uris = g_ptr_array_new_with_free_func (g_free);

  for (GList *l = selection; l != NULL; l = l->next) {
    NautilusFileInfo *file_info = NAUTILUS_FILE_INFO (l->data);
    g_autofree gchar *uri = NULL;
    g_autofree gchar *scheme = NULL;
    g_autofree gchar *mime_type = NULL;

    if (nautilus_file_info_is_gone (file_info)) {
      return NULL;
    }

    scheme = nautilus_file_info_get_uri_scheme (file_info);
    if (g_strcmp0 (scheme, "trash") == 0) {
      return NULL;
    }

    uri = nautilus_file_info_get_uri (file_info);
    if (uri == NULL) {
      return NULL;
    }

    g_ptr_array_add (uris, g_steal_pointer (&uri));

    if (nautilus_file_info_is_directory (file_info)) {
      all_audio = FALSE;
      all_video = FALSE;
    } else {
      mime_type = nautilus_file_info_get_mime_type (file_info);
      if (mime_type == NULL || !g_str_has_prefix (mime_type, "audio/")) {
        all_audio = FALSE;
      }
      if (mime_type == NULL || !g_str_has_prefix (mime_type, "video/")) {
        all_video = FALSE;
      }
    }
  }

  if (uris->len == 0) {
    return NULL;
  }

  g_ptr_array_add (uris, NULL);

  if (all_audio || all_video) {
    NautilusMenu *submenu;
    NautilusMenuItem *subitem;

    item = nautilus_menu_item_new ("NautilusDiscBurn::write_submenu",
                                   _("_Write to Disc"),
                                   _("Write selected files to a CD or DVD"),
                                   "media-optical-data-new");
    submenu = nautilus_menu_new ();
    nautilus_menu_item_set_submenu (item, submenu);

    if (all_audio) {
      subitem = create_burn_selection_item ("NautilusDiscBurn::write_audio",
                                            _("_Audio Disc…"),
                                            _("Create an audio CD from the selected files"),
                                            "media-optical-audio-new",
                                            "--audio",
                                            (GStrv)uris->pdata);
      nautilus_menu_append_item (submenu, subitem);
      g_object_unref (subitem);
    }

    if (all_video) {
      subitem = create_burn_selection_item ("NautilusDiscBurn::write_video",
                                            _("_Video Disc…"),
                                            _("Create a video DVD or SVCD from the selected files"),
                                            "media-optical-video-new",
                                            "--video",
                                            (GStrv)uris->pdata);
      nautilus_menu_append_item (submenu, subitem);
      g_object_unref (subitem);
    }

    subitem = create_burn_selection_item ("NautilusDiscBurn::write_data",
                                          _("_Data Disc…"),
                                          _("Write selected files to a data CD or DVD"),
                                          "media-optical-data-new",
                                          "--data",
                                          (GStrv)uris->pdata);
    nautilus_menu_append_item (submenu, subitem);
    g_object_unref (subitem);

    g_object_unref (submenu);
    items = g_list_append (items, item);
  } else {
    item = create_burn_selection_item ("NautilusDiscBurn::write_data",
                                       _("_Write to Disc…"),
                                       _("Write selected files to a CD or DVD"),
                                       "media-optical-data-new",
                                       "--data",
                                       (GStrv)uris->pdata);
    items = g_list_append (items, item);
  }

  DEBUG_PRINT ("Items returned\n");
  return items;
}

static void
nautilus_disc_burn_menu_provider_iface_init (NautilusMenuProviderInterface *iface)
{
  iface->get_file_items = nautilus_disc_burn_get_file_items;
}

static void
append_properties_item (GListStore  *store,
                        const gchar *name,
                        const gchar *value)
{
  g_autoptr (NautilusPropertiesItem) item = NULL;

  item = nautilus_properties_item_new (name, value);
  g_list_store_append (store, item);
}

static GList *
nautilus_disc_burn_get_models (NautilusPropertiesModelProvider *provider,
                               GList                           *files)
{
  NautilusFileInfo *file_info;
  g_autofree gchar *device_path = NULL;
  g_auto (OpticalDriveInfo) info = { 0 };
  g_autoptr (GListStore) store = NULL;
  NautilusPropertiesModel *model;
  const gchar *status;

  if (files == NULL || files->next != NULL) {
    return NULL;
  }

  file_info = NAUTILUS_FILE_INFO (files->data);
  if (nautilus_file_info_is_gone (file_info)) {
    return NULL;
  }

  device_path = get_optical_device_path_for_file (file_info);
  if (device_path == NULL) {
    return NULL;
  }

  if (!get_optical_drive_info (device_path, &info) || !info.is_optical) {
    return NULL;
  }

  store = g_list_store_new (NAUTILUS_TYPE_PROPERTIES_ITEM);

  append_properties_item (store,
                          _("Media Type"),
                          format_optical_media_type (info.media));

  if (info.is_blank) {
    status = info.is_rewritable ? _("Blank (Rewritable)") : _("Blank");
  } else {
    status = info.is_rewritable ? _("Rewritable") : _("Read-only");
  }
  append_properties_item (store, _("Status"), status);
  append_properties_item (store, _("Device"), device_path);

  if (!info.is_blank) {
    if (info.num_data_tracks > 0) {
      g_autofree gchar *val = g_strdup_printf ("%u", info.num_data_tracks);
      append_properties_item (store, _("Data Tracks"), val);
    }

    if (info.num_audio_tracks > 0) {
      g_autofree gchar *val = g_strdup_printf ("%u", info.num_audio_tracks);
      append_properties_item (store, _("Audio Tracks"), val);
    }

    if (info.num_sessions > 0) {
      g_autofree gchar *val = g_strdup_printf ("%u", info.num_sessions);
      append_properties_item (store, _("Sessions"), val);
    }
  }

  model = nautilus_properties_model_new (_("Disc Information"), G_LIST_MODEL (store));

  return g_list_append (NULL, model);
}

static void
nautilus_disc_burn_properties_model_provider_iface_init (NautilusPropertiesModelProviderInterface *iface)
{
  iface->get_models = nautilus_disc_burn_get_models;
}

static void
nautilus_disc_burn_init (NautilusDiscBurn *burn)
{
}

static void
nautilus_disc_burn_class_init (NautilusDiscBurnClass *klass)
{
}

static void
nautilus_disc_burn_class_finalize (NautilusDiscBurnClass *klass)
{
}

void
nautilus_module_initialize (GTypeModule *module)
{
  DEBUG_PRINT ("Initializing nautilus-disc-recorder\n");
  nautilus_disc_burn_register_type (module);
}

void
nautilus_module_shutdown (void)
{
  DEBUG_PRINT ("Shutting down nautilus disc recorder\n");
}

void
nautilus_module_list_types (const GType **types,
                            int          *num_types)
{
  static GType type_list[1];

  type_list [0] = NAUTILUS_TYPE_DISC_BURN;

  *types = type_list;
  *num_types = 1;
}
