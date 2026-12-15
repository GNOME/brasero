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

#include "scsi-base.h"
#include "scsi-device.h"
#include "scsi-error.h"
#include "scsi-read-cd.h"
#include "scsi-read-disc-info.h"
#include "scsi-read-toc-pma-atip.h"
#include "scsi-read-track-information.h"
#include "scsi-mech-status.h"

#ifndef _BURN_MMC1_H
#define _BURN_MMC1_H

G_BEGIN_DECLS

BraseroScsiResult
brasero_mmc1_read_disc_information_std (BraseroDeviceHandle     *handle,
                                        BraseroScsiDiscInfoStd **info_return,
                                        int                     *size,
                                        BraseroScsiErrCode      *error);

BraseroScsiResult
brasero_mmc1_read_toc_formatted (BraseroDeviceHandle          *handle,
                                 int                           track_num,
                                 BraseroScsiFormattedTocData **data,
                                 int                          *size,
                                 BraseroScsiErrCode           *error);
BraseroScsiResult
brasero_mmc1_read_toc_raw (BraseroDeviceHandle    *handle,
                           int                     session_num,
                           BraseroScsiRawTocData **data,
                           int                    *size,
                           BraseroScsiErrCode     *error);
BraseroScsiResult
brasero_mmc1_read_atip (BraseroDeviceHandle  *handle,
                        BraseroScsiAtipData **data,
                        int                  *size,
                        BraseroScsiErrCode   *error);

BraseroScsiResult
brasero_mmc1_read_track_info (BraseroDeviceHandle  *handle,
                              int                   track_num,
                              BraseroScsiTrackInfo *track_info,
                              int                  *size,
                              BraseroScsiErrCode   *error);

BraseroScsiResult
brasero_mmc1_read_block (BraseroDeviceHandle       *handle,
                         gboolean                   user_data,
                         BraseroScsiBlockType       type,
                         BraseroScsiBlockHeader     header,
                         BraseroScsiBlockSubChannel channel,
                         int                        start,
                         int                        size,
                         unsigned char             *buffer,
                         int                        buffer_len,
                         BraseroScsiErrCode        *error);
BraseroScsiResult
brasero_mmc1_mech_status (BraseroDeviceHandle      *handle,
                          BraseroScsiMechStatusHdr *hdr,
                          BraseroScsiErrCode       *error);

G_END_DECLS

#endif /* _BURN_MMC1_H */
