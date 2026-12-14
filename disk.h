#ifndef DISK_H
#define DISK_H

#include <stddef.h>
#include <stdint.h>

#define BLOCK_SIZE 512          /* bytes por bloque */

typedef struct {
    size_t total_blocks;        /* bloques del disco simulado */
    size_t free_blocks;         /* bloques disponibles */
    size_t bitmap_bytes;        /* tamano del mapa de bits */
    size_t hint;                /* antes de este byte no hay bloques libres */
    uint8_t *bitmap;            /* 1 bit por bloque: 0 libre, 1 ocupado */
    uint8_t *data;              /* contenido de los bloques */
} Disk;

int  disk_init(Disk *d, size_t total_blocks);   /* 1 = ok, 0 = error */
void disk_destroy(Disk *d);
long disk_alloc_block_v1(Disk *d);              /* busqueda bit a bit */
long disk_alloc_block_v2(Disk *d);              /* optimizada */
long disk_alloc_block(Disk *d);                 /* version oficial (v2) */
int  disk_free_block(Disk *d, long block);
int  disk_is_used(const Disk *d, long block);
int  disk_write_block(Disk *d, long block, const void *src, size_t n);
int  disk_read_block(const Disk *d, long block, void *dst, size_t n);

#endif
