#ifndef COLORS_DB_H
#define COLORS_DB_H

#include <stdint.h>

#define COLORS_MAX 10
#define COLOR_NAME_SIZE 16

typedef struct {
    char name[COLOR_NAME_SIZE];
    uint8_t r;
    uint8_t g;
    uint8_t b;
    uint8_t pad;
} saved_color_t;

typedef struct {
    uint32_t magic;
    uint32_t count;
    saved_color_t colors[COLORS_MAX];
} colors_table_t;

extern colors_table_t g_colors;

enum {
    COLORS_OK,
    COLORS_BAD_NAME,
    COLORS_EXISTS,
    COLORS_FULL,
    COLORS_NOT_FOUND
};

void colors_db_init(void);

int colors_db_add(const char *name, uint8_t r, uint8_t g, uint8_t b);

int colors_db_del(const char *name);

const saved_color_t *colors_db_find(const char *name);

#endif
