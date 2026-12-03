/*
 * SPDX-FileCopyrightText: 2026 hw_verify contributors
 * SPDX-License-Identifier: CC0-1.0
 */
#include <errno.h>

#include "storage_errmap.h"
#include "unity.h"

TEST_CASE("mount and card-init errors map to the contract reasons", "[storage][errmap]")
{
    TEST_ASSERT_EQUAL_INT(HWC_REASON_NO_CARD, storage_map_mount_error(ESP_ERR_TIMEOUT));
    TEST_ASSERT_EQUAL_INT(HWC_REASON_NO_CARD, storage_map_mount_error(ESP_ERR_NOT_FOUND));
    TEST_ASSERT_EQUAL_INT(HWC_REASON_MOUNT_FAILED, storage_map_mount_error(ESP_FAIL));
    TEST_ASSERT_EQUAL_INT(HWC_REASON_MOUNT_FAILED, storage_map_mount_error(ESP_ERR_INVALID_STATE));
    TEST_ASSERT_EQUAL_INT(HWC_REASON_MOUNT_FAILED, storage_map_mount_error(ESP_ERR_NOT_SUPPORTED));
}

TEST_CASE("file errno maps to write/read reasons", "[storage][errmap]")
{
    TEST_ASSERT_EQUAL_INT(HWC_REASON_WRITE_PROTECTED, storage_map_file_errno(EROFS, true));
    TEST_ASSERT_EQUAL_INT(HWC_REASON_WRITE_PROTECTED, storage_map_file_errno(EACCES, true));
    TEST_ASSERT_EQUAL_INT(HWC_REASON_CARD_FULL, storage_map_file_errno(ENOSPC, true));
    TEST_ASSERT_EQUAL_INT(HWC_REASON_IO_ERROR, storage_map_file_errno(EIO, true));
    TEST_ASSERT_EQUAL_INT(HWC_REASON_IO_ERROR, storage_map_file_errno(EIO, false));
    TEST_ASSERT_EQUAL_INT(HWC_REASON_WRITE_FAILED, storage_map_file_errno(ENOENT, true));
    TEST_ASSERT_EQUAL_INT(HWC_REASON_READ_FAILED, storage_map_file_errno(ENOENT, false));
}
