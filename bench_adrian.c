#include <stdio.h>
#include <string.h>
#include <time.h>
#include "disk.h"

/* Tiempo promedio (ms) de llenar el disco. Se repite al menos 0,5 s
   para que la medida sea precisa tambien con el reloj de Windows. */
static double medir(size_t n, long (*alloc)(Disk *)) {
    Disk d;
    if (!disk_init(&d, n)) return -1;
    long veces = 0;
    clock_t t0 = clock(), t;
    do {
        memset(d.bitmap, 0, d.bitmap_bytes);     /* vaciar el disco */
        d.free_blocks = n;
        d.hint = 0;
        while (alloc(&d) >= 0) { }
        veces++;
        t = clock();
    } while (t - t0 < CLOCKS_PER_SEC / 2);
    disk_destroy(&d);
    return 1000.0 * (double)(t - t0) / CLOCKS_PER_SEC / veces;
}

int main(void) {
    size_t tam[] = {4096, 8192, 16384, 32768, 65536};
    printf("bloques,v1_ms,v2_ms\n");
    for (int i = 0; i < 5; i++)
        printf("%zu,%.3f,%.3f\n", tam[i],
               medir(tam[i], disk_alloc_block_v1),
               medir(tam[i], disk_alloc_block_v2));
    return 0;
}
