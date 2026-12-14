#include <stdlib.h>
#include <string.h>
#include "disk.h"

/* Reserva la memoria del disco. calloc deja todos los bloques libres. */
int disk_init(Disk *d, size_t total_blocks) {
    if (d == NULL) return 0;
    memset(d, 0, sizeof(*d));
    if (total_blocks == 0 || total_blocks > SIZE_MAX / BLOCK_SIZE ||
        total_blocks > 0x7FFFFFFFUL) return 0;

    d->bitmap_bytes = (total_blocks + 7) / 8;
    d->bitmap = calloc(d->bitmap_bytes, 1);
    d->data = calloc(total_blocks, BLOCK_SIZE);
    if (d->bitmap == NULL || d->data == NULL) {
        disk_destroy(d);
        return 0;
    }
    d->total_blocks = d->free_blocks = total_blocks;
    return 1;
}

void disk_destroy(Disk *d) {
    if (d == NULL) return;
    free(d->bitmap);
    free(d->data);
    memset(d, 0, sizeof(*d));
}

/* Marca un bloque libre como ocupado. */
static void mark_used(Disk *d, size_t b) {
    d->bitmap[b / 8] |= (uint8_t)(1u << (b % 8));
    d->free_blocks--;
}

int disk_is_used(const Disk *d, long block) {
    if (d == NULL || block < 0 || (size_t)block >= d->total_blocks) return 0;
    return (d->bitmap[block / 8] >> (block % 8)) & 1;
}

/* Version 1: revisa bit por bit desde el bloque 0. */
long disk_alloc_block_v1(Disk *d) {
    if (d == NULL) return -1;
    for (size_t b = 0; b < d->total_blocks; b++) {
        if (!disk_is_used(d, (long)b)) {
            mark_used(d, b);
            return (long)b;
        }
    }
    return -1;                  /* disco lleno */
}

/* Version 2: empieza en hint y salta los bytes llenos (8 bloques a la vez). */
long disk_alloc_block_v2(Disk *d) {
    if (d == NULL || d->free_blocks == 0) return -1;
    for (size_t i = d->hint; i < d->bitmap_bytes; i++) {
        if (d->bitmap[i] == 0xFF) continue;
        size_t b = i * 8;
        while (d->bitmap[i] & (1u << (b % 8))) b++;
        if (b >= d->total_blocks) break;
        mark_used(d, b);
        d->hint = i;
        return (long)b;
    }
    return -1;
}

long disk_alloc_block(Disk *d) {
    return disk_alloc_block_v2(d);
}

/* Libera un bloque; rechaza indices invalidos y dobles liberaciones. */
int disk_free_block(Disk *d, long block) {
    if (!disk_is_used(d, block)) return 0;
    d->bitmap[block / 8] &= (uint8_t)~(1u << (block % 8));
    d->free_blocks++;
    if ((size_t)block / 8 < d->hint) d->hint = (size_t)block / 8;
    memset(d->data + (size_t)block * BLOCK_SIZE, 0, BLOCK_SIZE);
    return 1;
}

/* Solo se puede leer o escribir en bloques ocupados. */
int disk_write_block(Disk *d, long block, const void *src, size_t n) {
    if (!disk_is_used(d, block) || src == NULL || n > BLOCK_SIZE) return 0;
    memcpy(d->data + (size_t)block * BLOCK_SIZE, src, n);
    return 1;
}

int disk_read_block(const Disk *d, long block, void *dst, size_t n) {
    if (!disk_is_used(d, block) || dst == NULL || n > BLOCK_SIZE) return 0;
    memcpy(dst, d->data + (size_t)block * BLOCK_SIZE, n);
    return 1;
}
