#include "colors_db.h"
#include "nvmc_utils.h"
#include "nrfx_nvmc.h"

#include <stdbool.h>
#include <string.h>

#define COLORS_FLASH_ADDR (APP_DATA_START_ADDR + 0x1000)

colors_table_t g_colors;

static bool name_is_valid(const char *name) {
    int len = strlen(name);

    if (len == 0 || len >= COLOR_NAME_SIZE) {
        return false;
    }

    for (int i = 0; i < len; i++) {
        char c = name[i];
        bool ok = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                  (c >= '0' && c <= '9') || c == '_' || c == '-';
        if (!ok) {
            return false;
        }
    }
    return true;
}

static void save_colors(void) {
    g_colors.magic = FLASH_MAGIC;

    nrfx_nvmc_page_erase(COLORS_FLASH_ADDR);
    while(!nrfx_nvmc_write_done_check());

    uint32_t *data = (uint32_t *)&g_colors;
    for (uint32_t i = 0; i < sizeof(g_colors) / 4; i++) {
        nrfx_nvmc_word_write(COLORS_FLASH_ADDR + i * 4, data[i]);
        while(!nrfx_nvmc_write_done_check());
    }
}

void colors_db_init(void) {
    colors_table_t *saved = (colors_table_t *)COLORS_FLASH_ADDR;

    if (saved->magic == FLASH_MAGIC && saved->count <= COLORS_MAX) {
        g_colors = *saved;
    } else {
        g_colors.count = 0;
    }
}

const saved_color_t *colors_db_find(const char *name) {
    for (uint32_t i = 0; i < g_colors.count; i++) {
        if (strcmp(g_colors.colors[i].name, name) == 0) {
            return &g_colors.colors[i];
        }
    }
    return NULL;
}

int colors_db_add(const char *name, uint8_t r, uint8_t g, uint8_t b) {
    if (!name_is_valid(name)) {
        return COLORS_BAD_NAME;
    }
    if (colors_db_find(name) != NULL) {
        return COLORS_EXISTS;
    }
    if (g_colors.count >= COLORS_MAX) {
        return COLORS_FULL;
    }

    saved_color_t *c = &g_colors.colors[g_colors.count];
    strcpy(c->name, name);
    c->r = r;
    c->g = g;
    c->b = b;
    g_colors.count++;

    save_colors();
    return COLORS_OK;
}

int colors_db_del(const char *name) {
    for (uint32_t i = 0; i < g_colors.count; i++) {
        if (strcmp(g_colors.colors[i].name, name) == 0) {
            for (uint32_t j = i; j + 1 < g_colors.count; j++) {
                g_colors.colors[j] = g_colors.colors[j + 1];
            }
            g_colors.count--;

            save_colors();
            return COLORS_OK;
        }
    }
    return COLORS_NOT_FOUND;
}
