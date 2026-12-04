/*
 * SPDX-FileCopyrightText: 2026 hw_verify contributors
 * SPDX-License-Identifier: CC0-1.0
 *
 * Target test app: mount, use lock, unmount and remount. Run with a FAT card.
 */
#include <stdio.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "sd_card.h"
#include "unity.h"

static volatile bool s_holder_ready;
static volatile bool s_holder_done;

static void holder_task(void *arg)
{
    (void)arg;
    TEST_ASSERT_EQUAL_INT(ESP_OK, sd_card_lock(portMAX_DELAY));
    s_holder_ready = true;
    vTaskDelay(pdMS_TO_TICKS(300));
    sd_card_unlock();
    s_holder_done = true;
    vTaskDelete(NULL);
}

TEST_CASE("sd_card mount, lock, unmount and remount", "[sd_card]")
{
    printf("step: ensure (mount if needed)\n");
    TEST_ASSERT_EQUAL_INT(ESP_OK, sd_card_ensure());
    TEST_ASSERT_TRUE(sd_card_is_mounted());
    TEST_ASSERT_NOT_NULL(sd_card_handle());
    TEST_ASSERT_EQUAL_STRING("/sdcard", sd_card_mount_point());
    TEST_ASSERT_EQUAL_STRING("0:", sd_card_fatfs_drive());

    printf("step: ensure again keeps the mount\n");
    TEST_ASSERT_EQUAL_INT(ESP_OK, sd_card_ensure());
    TEST_ASSERT_TRUE(sd_card_is_mounted());

    printf("step: a held use lock blocks unmount\n");
    s_holder_ready = false;
    s_holder_done = false;
    TEST_ASSERT_EQUAL_INT(pdPASS, xTaskCreate(holder_task, "holder", 3072, NULL, 5, NULL));
    while (!s_holder_ready) {
        vTaskDelay(pdMS_TO_TICKS(10));
    }
    TEST_ASSERT_EQUAL_INT(ESP_ERR_TIMEOUT, sd_card_lock(0));
    TEST_ASSERT_FALSE(s_holder_done);
    TEST_ASSERT_EQUAL_INT(ESP_OK, sd_card_lock(pdMS_TO_TICKS(2000)));
    sd_card_unlock();
    while (!s_holder_done) {
        vTaskDelay(pdMS_TO_TICKS(10));
    }
    TEST_ASSERT_TRUE(sd_card_is_mounted());

    printf("step: unmount waits and succeeds\n");
    TEST_ASSERT_EQUAL_INT(ESP_OK, sd_card_unmount());
    TEST_ASSERT_FALSE(sd_card_is_mounted());
    TEST_ASSERT_NULL(sd_card_handle());

    printf("step: remount\n");
    TEST_ASSERT_EQUAL_INT(ESP_OK, sd_card_ensure());
    TEST_ASSERT_TRUE(sd_card_is_mounted());
    TEST_ASSERT_EQUAL_INT(ESP_OK, sd_card_unmount());
    printf("sd_card test app: done\n");
}

void app_main(void)
{
    unity_run_all_tests();
}
