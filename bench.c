/*
 * bench.c - Persona C
 * Benchmark 1: asignacion de bloques, v1 (bit a bit) vs v2 (optimizada).
 *   Mide el llenado completo de un disco vacio con clock(), repitiendo cada
 *   medicion al menos 0.5 s por tamano y sacando el promedio.
 * Benchmark 2: operaciones del sistema de archivos (crear/borrar y
 *   escribir/leer), con la misma metodologia.
 *
 * Compilar:  gcc -std=c11 -O2 -Wall -Wextra bench.c disk.c fs.c -o bench
 */
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <stdlib.h>
#include "disk.h"
#include "fs.h"

typedef long (*alloc_fn)(Disk *);

/* Deja el disco vacio sin volver a reservar memoria (disk_init no se mide). */
static void vaciar(Disk *d) {
    memset(d->bitmap, 0, d->bitmap_bytes);
    d->free_blocks = d->total_blocks;
    d->hint = 0;
}

/* Devuelve el tiempo promedio (ms) de llenar el disco con la funcion dada. */
static double medir(Disk *d, alloc_fn f) {
    const double MIN_SEG = 0.5;
    long reps = 0;
    clock_t ini = clock(), fin;
    do {
        vaciar(d);
        while (f(d) >= 0) { /* llena hasta que devuelve -1 */ }
        reps++;
        fin = clock();
    } while ((double)(fin - ini) / CLOCKS_PER_SEC < MIN_SEG);
    return ((double)(fin - ini) / CLOCKS_PER_SEC) * 1000.0 / (double)reps;
}

/* ---------- Benchmark 2: sistema de archivos ---------- */

/* Ciclo: crear 100 archivos de 4 KiB y borrarlos todos. Devuelve ms por ciclo. */
static double medir_crear_borrar(void) {
    const double MIN_SEG = 0.5;
    Disk d;
    FileSystem fs;
    char nombre[16];
    long reps = 0;
    clock_t ini, fin;

    if (!disk_init(&d, 2048) || !fs_init(&fs, &d)) return -1;
    ini = clock();
    do {
        for (int i = 0; i < FS_MAX_FILES; i++) {
            snprintf(nombre, sizeof(nombre), "f%03d", i);
            fs_create(&fs, nombre, 4096);
        }
        for (int i = 0; i < FS_MAX_FILES; i++) {
            snprintf(nombre, sizeof(nombre), "f%03d", i);
            fs_delete(&fs, nombre);
        }
        reps++;
        fin = clock();
    } while ((double)(fin - ini) / CLOCKS_PER_SEC < MIN_SEG);
    fs_destroy(&fs);
    disk_destroy(&d);
    return ((double)(fin - ini) / CLOCKS_PER_SEC) * 1000.0 / (double)reps;
}

/* Escribe y lee un archivo completo de 64 KiB. Devuelve ms por ciclo. */
static double medir_leer_escribir(size_t tam) {
    const double MIN_SEG = 0.5;
    Disk d;
    FileSystem fs;
    unsigned char *buf = malloc(tam);
    long reps = 0;
    clock_t ini, fin;

    if (buf == NULL) return -1;
    memset(buf, 'k', tam);
    if (!disk_init(&d, 1024) || !fs_init(&fs, &d) || !fs_create(&fs, "datos", tam)) {
        free(buf);
        return -1;
    }
    ini = clock();
    do {
        fs_write(&fs, "datos", 0, buf, tam);
        fs_read(&fs, "datos", 0, buf, tam);
        reps++;
        fin = clock();
    } while ((double)(fin - ini) / CLOCKS_PER_SEC < MIN_SEG);
    fs_destroy(&fs);
    disk_destroy(&d);
    free(buf);
    return ((double)(fin - ini) / CLOCKS_PER_SEC) * 1000.0 / (double)reps;
}

static void benchmark_fs(void) {
    const size_t tam = 64 * 1024;
    double t1 = medir_crear_borrar();
    double t2 = medir_leer_escribir(tam);

    printf("\nBENCHMARK 2: sistema de archivos (promedio por ciclo)\n\n");
    printf("%-52s | %s\n", "Operacion", "Tiempo (ms)");
    printf("-----------------------------------------------------+------------\n");
    printf("%-52s | %11.3f\n", "Crear 100 archivos de 4 KiB y borrarlos", t1);
    printf("%-52s | %11.3f\n", "Escribir y leer un archivo de 64 KiB completo", t2);
    if (t2 > 0)
        printf("\nRendimiento de lectura+escritura: %.1f MiB/s\n", 2.0 * (double)tam / (1024.0 * 1024.0) / (t2 / 1000.0));
}

int main(void) {
    const size_t tamanos[] = {4096, 8192, 16384, 32768, 65536};
    const size_t n = sizeof(tamanos) / sizeof(tamanos[0]);

    printf("BENCHMARK: llenado completo del disco (promedio por llenado)\n\n");
    printf("%-10s | %-14s | %-14s | %s\n", "Bloques", "Version 1 (ms)",
           "Version 2 (ms)", "Aceleracion");
    printf("-----------+----------------+----------------+------------\n");

    for (size_t i = 0; i < n; i++) {
        Disk d;
        if (!disk_init(&d, tamanos[i])) {
            fprintf(stderr, "No se pudo crear el disco de %zu bloques\n",
                    tamanos[i]);
            return 1;
        }
        double t1 = medir(&d, disk_alloc_block_v1);
        double t2 = medir(&d, disk_alloc_block_v2);
        printf("%-10zu | %14.3f | %14.3f | %.0f veces\n", tamanos[i], t1, t2,
               t2 > 0 ? t1 / t2 : 0.0);
        disk_destroy(&d);
    }

    printf("\nNota: los valores dependen del equipo; lo importante es la "
           "tendencia\n(v1 crece x4 al duplicar bloques, v2 crece x2).\n");
    benchmark_fs();
    return 0;
}
