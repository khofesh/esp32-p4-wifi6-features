/*
 * SPDX-FileCopyrightText: 2026 hw_verify contributors
 * SPDX-License-Identifier: CC0-1.0
 *
 * esp_console REPL and the five commands from contracts/console-commands.md.
 */
#include "hwc_console.h"

#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#include "check_wifi.h"
#include "cred_store.h"
#include "esp_console.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "hwc.h"
#include "hwc_masked_input.h"
#include "sdkconfig.h"

static const char *TAG = "hwc_console";

#define REPL_STACK_SIZE 8192
#define REPL_PRIORITY 2
#define REPL_CORE 0

static int stdin_read_char(void *ctx)
{
    (void)ctx;
    return fgetc(stdin);
}

static void stdout_write_text(void *ctx, const char *text)
{
    (void)ctx;
    fputs(text, stdout);
    fflush(stdout);
}

static void print_cred_state(void)
{
    cred_status_t status;
    if (cred_store_status(&status) != CRED_OK) {
        hwc_print_info("cred_state=unavailable");
        return;
    }
    if (status.state == CRED_STATE_PROVISIONED) {
        hwc_print_info("cred_state=%s ssid=\"%s\"", cred_state_name(status.state), status.ssid);
    } else {
        hwc_print_info("cred_state=%s", cred_state_name(status.state));
    }
}

static void print_stack_hwm(void)
{
    TaskHandle_t main_task = xTaskGetHandle("main");
    if (main_task != NULL) {
        hwc_print_info("stack_hwm task=main bytes=%u",
                       (unsigned)uxTaskGetStackHighWaterMark(main_task));
    }
    hwc_print_info("stack_hwm task=repl bytes=%u", (unsigned)uxTaskGetStackHighWaterMark(NULL));
}

static int cmd_run(int argc, char **argv)
{
    char err[96] = {0};
    hwc_check_selection_t selection = HWC_SELECTION_ALL;
    if (argc < 1 || hwc_console_parse_run(argc - 1, argv + 1, &selection, err, sizeof(err)) != 0) {
        printf("%s\n", err);
        hwc_print_ready();
        return 1;
    }

    hwc_run_t run;
    bool ok;
    if (selection == HWC_SELECTION_ALL) {
        ok = hwc_run_all(HWC_TRIGGER_CONSOLE, &run);
    } else {
        ok = hwc_run_one(hwc_console_selection_name(selection), &run);
    }
    if (!ok) {
        printf("error: run already in progress\n");
        hwc_print_ready();
        return 1;
    }

    print_stack_hwm();
    hwc_print_ready();
    return 0;
}

static int cmd_status(int argc, char **argv)
{
    char err[96] = {0};
    if (argc < 1 ||
        hwc_console_parse_no_args("status", argc - 1, argv + 1, err, sizeof(err)) != 0) {
        printf("%s\n", err);
        hwc_print_ready();
        return 1;
    }

    print_cred_state();
    cred_status_t status;
    if (cred_store_status(&status) == CRED_OK) {
        printf("password: %s\n", status.password_set ? "set" : "not set");
    } else {
        printf("password: not set\n");
    }

    hwc_print_info("coproc_fw=%s", wifi_hosted_fw_version());

    printf("checks:");
    bool any = false;
#if CONFIG_HWC_CHECK_STORAGE
    printf(" storage");
    any = true;
#endif
#if CONFIG_HWC_CHECK_WIFI
    printf(" wifi");
    any = true;
#endif
#if CONFIG_HWC_CHECK_AUDIO
    printf(" audio");
    any = true;
#endif
    if (!any) {
        printf(" none");
    }
    printf("\n");

    const hwc_run_t *last = hwc_last_run();
    if (last != NULL) {
        hwc_print_summary(last);
    } else {
        printf("no run yet\n");
    }

    hwc_print_ready();
    return 0;
}

static int cmd_wifi_set(int argc, char **argv)
{
    char err[96] = {0};
    if (argc < 1 ||
        hwc_console_parse_no_args("wifi_set", argc - 1, argv + 1, err, sizeof(err)) != 0) {
        printf("%s\n", err);
        hwc_print_ready();
        return 1;
    }

    cred_status_t status = {0};
    if (cred_store_status(&status) != CRED_OK || status.state == CRED_STATE_UNAVAILABLE) {
        printf("secure credential storage unavailable: %s\n",
               cred_unavailable_cause_text(status.cause));
        hwc_print_ready();
        return 1;
    }

    char ssid[CRED_SSID_MAX + 1] = {0};
    size_t ssid_len = 0;
    printf("network name: ");
    fflush(stdout);
    hwc_line_status_t line = hwc_line_edit(ssid, sizeof(ssid), &ssid_len, false, stdin_read_char,
                                           stdout_write_text, NULL);
    if (line == HWC_LINE_ABORTED) {
        printf("cancelled\n");
        hwc_print_ready();
        return 1;
    }
    cred_error_t verr =
        (line == HWC_LINE_TOO_LONG) ? CRED_E_SSID_LONG : cred_validate_ssid(ssid, ssid_len);
    if (verr != CRED_OK) {
        printf("%s\n", cred_strerror(verr));
        hwc_secure_wipe(ssid, sizeof(ssid));
        hwc_print_ready();
        return 1;
    }

    char pass[CRED_PASS_MAX + 1] = {0};
    size_t pass_len = 0;
    printf("password: ");
    fflush(stdout);
    line = hwc_line_edit(pass, sizeof(pass), &pass_len, true, stdin_read_char, stdout_write_text,
                         NULL);
    if (line == HWC_LINE_ABORTED) {
        printf("cancelled\n");
        hwc_secure_wipe(ssid, sizeof(ssid));
        hwc_secure_wipe(pass, sizeof(pass));
        hwc_print_ready();
        return 1;
    }
    verr = (line == HWC_LINE_TOO_LONG) ? CRED_E_PASS_LONG : cred_validate_pass(pass, pass_len);
    if (verr != CRED_OK) {
        printf("%s\n", cred_strerror(verr));
        hwc_secure_wipe(ssid, sizeof(ssid));
        hwc_secure_wipe(pass, sizeof(pass));
        hwc_print_ready();
        return 1;
    }

    cred_error_t stored = cred_store_set(ssid, ssid_len, pass);
    if (stored == CRED_OK) {
        printf("credentials stored for \"%s\"\n", ssid);
    } else {
        printf("%s\n", cred_strerror(stored));
    }

    hwc_secure_wipe(pass, sizeof(pass));
    hwc_secure_wipe(ssid, sizeof(ssid));
    hwc_print_ready();
    return stored == CRED_OK ? 0 : 1;
}

static int cmd_wifi_erase(int argc, char **argv)
{
    char err[96] = {0};
    if (argc < 1 ||
        hwc_console_parse_no_args("wifi_erase", argc - 1, argv + 1, err, sizeof(err)) != 0) {
        printf("%s\n", err);
        hwc_print_ready();
        return 1;
    }

    cred_status_t status = {0};
    if (cred_store_status(&status) != CRED_OK || status.state == CRED_STATE_UNAVAILABLE) {
        printf("secure credential storage unavailable: %s\n",
               cred_unavailable_cause_text(status.cause));
        hwc_print_ready();
        return 1;
    }
    if (status.state != CRED_STATE_PROVISIONED) {
        printf("credentials not provisioned\n");
        hwc_print_ready();
        return 1;
    }

    printf("erase credentials for \"%s\"? [y/N] ", status.ssid);
    fflush(stdout);
    char answer[8] = {0};
    size_t answer_len = 0;
    hwc_line_status_t line = hwc_line_edit(answer, sizeof(answer), &answer_len, false,
                                           stdin_read_char, stdout_write_text, NULL);
    if (line != HWC_LINE_OK || answer_len == 0 || (answer[0] != 'y' && answer[0] != 'Y')) {
        printf("cancelled\n");
        hwc_print_ready();
        return 1;
    }

    cred_error_t erased = cred_store_erase();
    if (erased == CRED_OK) {
        printf("credentials erased\n");
    } else {
        printf("%s\n", cred_strerror(erased));
    }
    hwc_print_ready();
    return erased == CRED_OK ? 0 : 1;
}

static int cmd_help(int argc, char **argv)
{
    (void)argc;
    (void)argv;
    printf("run [storage|wifi|audio]  Run all enabled checks, or one check\n");
    printf("status                    Show credential state and the last run\n");
    printf("wifi_set                  Store Wi-Fi credentials (human only)\n");
    printf("wifi_erase                Erase stored credentials (human only)\n");
    printf("help                      Show this help\n");
    hwc_print_ready();
    return 0;
}

static void register_command(const char *name, const char *help, esp_console_cmd_func_t func)
{
    esp_console_cmd_t cmd = {
        .command = name,
        .help = help,
        .hint = NULL,
        .func = func,
    };
    ESP_ERROR_CHECK(esp_console_cmd_register(&cmd));
}

void hwc_console_start(void)
{
    esp_console_repl_t *repl = NULL;
    esp_console_repl_config_t repl_config = ESP_CONSOLE_REPL_CONFIG_DEFAULT();
    repl_config.prompt = "hwc> ";
    // IDF 6.1 linenoise rejects 0 (minimum 1). The single remembered entry is
    // the previous command word; wifi_set/wifi_erase take no arguments, so no
    // network name or password can ever enter the history.
    repl_config.max_history_len = 1;
    repl_config.history_save_path = NULL;
    repl_config.max_cmdline_length = 256;
    repl_config.task_stack_size = REPL_STACK_SIZE; // documented: 8 KiB
    repl_config.task_priority = REPL_PRIORITY;     // documented: prio 2
    repl_config.task_core_id = REPL_CORE;          // documented: CPU0

    register_command("run", "Run all checks, or one check", cmd_run);
    register_command("status", "Show credential state and last run", cmd_status);
    register_command("wifi_set", "Store Wi-Fi credentials (human only)", cmd_wifi_set);
    register_command("wifi_erase", "Erase stored credentials (human only)", cmd_wifi_erase);
    register_command("help", "Show this help", cmd_help);

    esp_console_dev_uart_config_t uart_config = ESP_CONSOLE_DEV_UART_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_console_new_repl_uart(&uart_config, &repl_config, &repl));
    ESP_LOGI(TAG, "REPL task: %d bytes, prio %d, core %d; history length 1 (command word only)",
             REPL_STACK_SIZE, REPL_PRIORITY, REPL_CORE);
    // UART is installed now: this is the first safe moment to advertise READY.
    hwc_print_ready();
    ESP_ERROR_CHECK(esp_console_start_repl(repl));
}
