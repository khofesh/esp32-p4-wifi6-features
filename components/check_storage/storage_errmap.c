/*
 * SPDX-FileCopyrightText: 2026 hw_verify contributors
 * SPDX-License-Identifier: CC0-1.0
 */
#include "storage_errmap.h"

#include <errno.h>

hwc_reason_t storage_map_mount_error(esp_err_t err)
{
    switch (err) {
    case ESP_ERR_TIMEOUT:
    case ESP_ERR_NOT_FOUND:
        return HWC_REASON_NO_CARD;
    case ESP_FAIL:
    case ESP_ERR_INVALID_STATE:
    case ESP_ERR_INVALID_RESPONSE:
    case ESP_ERR_NOT_SUPPORTED:
        return HWC_REASON_MOUNT_FAILED;
    default:
        return HWC_REASON_MOUNT_FAILED;
    }
}

hwc_reason_t storage_map_file_errno(int err_no, bool writing)
{
    switch (err_no) {
    case EROFS:
    case EACCES:
        return HWC_REASON_WRITE_PROTECTED;
    case ENOSPC:
        return HWC_REASON_CARD_FULL;
    case EIO:
        return HWC_REASON_IO_ERROR;
    default:
        return writing ? HWC_REASON_WRITE_FAILED : HWC_REASON_READ_FAILED;
    }
}
