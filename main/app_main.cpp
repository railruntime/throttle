// SPDX-License-Identifier: GPL-3.0-only
#include "profile_console.hpp"
#include "esp_mac.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs_flash.h"
#include <unistd.h>

namespace {
using namespace railruntime::throttle;

struct Profiles {
    nvs_handle_t handle{};
    bool load(Saved& saved) const {
        char line[96];
        size_t size = sizeof line;
        const auto status = nvs_get_str(handle, "inputs", line, &size);
        if (status == ESP_ERR_NVS_NOT_FOUND) {
            saved = Saved{};
            return true;
        }
        return status == ESP_OK && size > 1 && decode({line, size-1}, saved) && saved.revision;
    }
    bool save(const Saved& saved) const {
        return nvs_set_str(handle, "inputs", encode(saved).c_str()) == ESP_OK &&
            nvs_commit(handle) == ESP_OK;
    }
};
}

// Default simulation only. No radio, driver or active control session.
extern "C" void app_main() {
    Profiles store;
    Saved startup;
    uint8_t mac[6]{};
    if (esp_efuse_mac_get_default(mac) != ESP_OK || nvs_flash_init() != ESP_OK ||
        nvs_open("rr_panel", NVS_READWRITE, &store.handle) != ESP_OK || !store.load(startup)) {
        std::puts("RR STORAGE_ERROR");
        return; // Never erase shared NVS to recover from an error.
    }
    if (!self_test(startup.profile)) {
        std::puts("RR INPUT_TEST_FAILED");
        return;
    }
    char id[13];
    std::snprintf(id, sizeof id, "%02x%02x%02x%02x%02x%02x",
                  mac[0],mac[1],mac[2],mac[3],mac[4],mac[5]);
    std::puts("Simulation passed. Idle USB input setup.");
    char line[128];
    size_t used = 0;
    for (;;) {
        char chunk[64];
        const auto n = read(STDIN_FILENO, chunk, sizeof chunk);
        for (int i = 0; i < n; ++i) {
            const char ch = chunk[i];
            if (ch == '\n' || ch == '\r') {
                if (used && used < sizeof line) {
                    const auto reply = profile_command(store, id, {line, used});
                    if (!reply.empty()) std::puts(reply.c_str());
                }
                used = 0;
            } else if (used < sizeof line) line[used++] = ch;
        }
        vTaskDelay(1);
    }
}
