/*
 * SPDX-FileCopyrightText: 2026 hw_verify contributors
 * SPDX-License-Identifier: CC0-1.0
 *
 * Target test app: start the web player on the card and exercise the API over
 * 127.0.0.1.
 */
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "esp_http_client.h"
#include "esp_log.h"
#include "sd_card.h"
#include "unity.h"
#include "web_player.h"

#define BASE_URL "http://127.0.0.1"
#define RESPONSE_MAX 8192

static int do_request(esp_http_client_method_t method, const char *path, const char *body,
                      const char *player_header, char *response, size_t response_len)
{
    char url[256];
    snprintf(url, sizeof(url), BASE_URL "%s", path);
    esp_http_client_config_t config = {
        .url = url,
        .timeout_ms = 5000,
    };
    esp_http_client_handle_t client = esp_http_client_init(&config);
    TEST_ASSERT_NOT_NULL(client);
    esp_http_client_set_method(client, method);
    if (player_header != NULL) {
        esp_http_client_set_header(client, "X-Player", player_header);
    }
    if (body != NULL) {
        esp_http_client_set_header(client, "Content-Type", "text/plain");
        esp_http_client_set_post_field(client, body, (int)strlen(body));
    }
    esp_err_t err = esp_http_client_perform(client);
    TEST_ASSERT_EQUAL_INT(ESP_OK, err);
    int status = esp_http_client_get_status_code(client);
    if (response != NULL && response_len > 0) {
        int read = esp_http_client_read_response(client, response, (int)response_len - 1);
        response[read > 0 ? read : 0] = '\0';
    }
    esp_http_client_cleanup(client);
    return status;
}

static void prepare_card(void)
{
    TEST_ASSERT_EQUAL_INT(ESP_OK, sd_card_mount());
    FILE *file = fopen("/sdcard/test.wav", "wb");
    TEST_ASSERT_NOT_NULL(file);
    fwrite("RIFF", 1, 4, file);
    fclose(file);
}

TEST_CASE("web player lists the card and rejects bad requests", "[web_player]")
{
    prepare_card();
    TEST_ASSERT_EQUAL_INT(ESP_OK, web_player_start());

    char response[RESPONSE_MAX];
    int status = do_request(HTTP_METHOD_GET, "/", NULL, NULL, response, sizeof(response));
    TEST_ASSERT_EQUAL_INT(200, status);
    TEST_ASSERT_NOT_NULL(strstr(response, "SD Card Player"));

    status =
        do_request(HTTP_METHOD_GET, "/api/list?path=%2F", NULL, NULL, response, sizeof(response));
    TEST_ASSERT_EQUAL_INT(200, status);
    TEST_ASSERT_NOT_NULL(strstr(response, "\"entries\":["));
    TEST_ASSERT_NOT_NULL(strstr(response, "test.wav"));

    status = do_request(HTTP_METHOD_GET, "/api/list?path=%2F..%2Fx", NULL, NULL, response,
                        sizeof(response));
    TEST_ASSERT_EQUAL_INT(400, status);
    TEST_ASSERT_NOT_NULL(strstr(response, "\"bad_path\""));

    status = do_request(HTTP_METHOD_GET, "/api/state", NULL, NULL, response, sizeof(response));
    TEST_ASSERT_EQUAL_INT(200, status);
    TEST_ASSERT_NOT_NULL(strstr(response, "\"state\":\"stopped\""));

    status =
        do_request(HTTP_METHOD_POST, "/api/play", "/test.wav", NULL, response, sizeof(response));
    TEST_ASSERT_EQUAL_INT(403, status);
    TEST_ASSERT_NOT_NULL(strstr(response, "\"forbidden\""));

    status = do_request(HTTP_METHOD_DELETE, "/api/list", NULL, NULL, response, sizeof(response));
    TEST_ASSERT_TRUE(status == 404 || status == 405);
    status = do_request(HTTP_METHOD_PUT, "/api/list", NULL, NULL, response, sizeof(response));
    TEST_ASSERT_TRUE(status == 404 || status == 405);
    status = do_request(HTTP_METHOD_POST, "/api/upload", "x", NULL, response, sizeof(response));
    TEST_ASSERT_TRUE(status == 404 || status == 405);

    unlink("/sdcard/test.wav");
    printf("web_player test app: done\n");
}

void app_main(void)
{
    unity_run_all_tests();
}
