/*
 * tests.c - Persona C
 * Casos de prueba (incluye escenarios limite) del modulo de disco (A)
 * y del sistema de archivos (B).
 * Cada prueba imprime: descripcion | esperado | obtenido | OK/FALLO.
 * Esa tabla se puede copiar directo al informe (salida esperada vs obtenida).
 *
 * Compilar:  gcc -std=c11 -Wall -Wextra -g tests.c disk.c fs.c -o tests
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "disk.h"
#include "fs.h"

static int total = 0, fallos = 0;

/* Compara un valor esperado con el obtenido y lo registra. */
static void check(const char *desc, long esperado, long obtenido) {
    int ok = (esperado == obtenido);
    total++;
    if (!ok) fallos++;
    printf("%-58s | %6ld | %6ld | %s\n", desc, esperado, obtenido,
           ok ? "OK" : "FALLO");
}

static void titulo(const char *t) {
    printf("\n== %s ==\n", t);
    printf("%-58s | %6s | %6s | %s\n", "Prueba", "Esper.", "Obten.", "Res.");
    printf("----------------------------------------------------------"
           "-+--------+--------+------\n");
}

/* ---------- 1. Inicializacion ---------- */
static void test_init(void) {
    Disk d;
    titulo("Inicializacion y destruccion");
    check("init con puntero NULL", 0, disk_init(NULL, 64));
    check("init con 0 bloques", 0, disk_init(&d, 0));
    check("init con tamano absurdo (SIZE_MAX)", 0, disk_init(&d, (size_t)-1));
    check("init con 64 bloques", 1, disk_init(&d, 64));
    check("  free_blocks inicial = 64", 64, (long)d.free_blocks);
    check("  bitmap_bytes = 8", 8, (long)d.bitmap_bytes);
    disk_destroy(&d);
    check("destroy deja bitmap en NULL", 1, d.bitmap == NULL);
    check("destroy deja data en NULL", 1, d.data == NULL);
    disk_destroy(NULL);                       /* no debe romper */
    check("destroy(NULL) no se cae", 1, 1);
    disk_destroy(&d);                         /* doble destroy */
    check("doble destroy no se cae", 1, 1);
}

/* ---------- 2. Asignacion y liberacion ---------- */
static void test_alloc_free(void) {
    Disk d;
    titulo("Asignacion y liberacion de bloques");
    disk_init(&d, 64);
    check("primer alloc devuelve bloque 0", 0, disk_alloc_block(&d));
    check("segundo alloc devuelve bloque 1", 1, disk_alloc_block(&d));
    check("is_used(0) tras asignar", 1, disk_is_used(&d, 0));
    check("is_used(5) bloque libre", 0, disk_is_used(&d, 5));
    check("is_used(-1) fuera de rango", 0, disk_is_used(&d, -1));
    check("is_used(64) fuera de rango", 0, disk_is_used(&d, 64));
    check("is_used(NULL)", 0, disk_is_used(NULL, 0));
    check("free_blocks tras 2 alloc = 62", 62, (long)d.free_blocks);
    check("free_block(0) valido", 1, disk_free_block(&d, 0));
    check("doble liberacion de 0 se rechaza", 0, disk_free_block(&d, 0));
    check("free_block(-1) se rechaza", 0, disk_free_block(&d, -1));
    check("free_block(100) se rechaza", 0, disk_free_block(&d, 100));
    check("free_block de bloque nunca asignado", 0, disk_free_block(&d, 30));
    check("alloc reutiliza el bloque liberado (0)", 0, disk_alloc_block(&d));
    check("alloc con NULL devuelve -1", -1, disk_alloc_block(NULL));
    disk_destroy(&d);
}

/* ---------- 3. Disco lleno ---------- */
static void test_disco_lleno(void) {
    Disk d;
    long ultimo = -2;
    titulo("Disco lleno y tamanos no multiplos de 8");

    disk_init(&d, 64);
    for (int i = 0; i < 64; i++) ultimo = disk_alloc_block(&d);
    check("64 alloc seguidos: el ultimo es el bloque 63", 63, ultimo);
    check("free_blocks = 0 con disco lleno", 0, (long)d.free_blocks);
    check("alloc con disco lleno devuelve -1", -1, disk_alloc_block(&d));
    check("free_block(40) en disco lleno", 1, disk_free_block(&d, 40));
    check("alloc tras liberar 40 devuelve 40", 40, disk_alloc_block(&d));
    disk_destroy(&d);

    disk_init(&d, 13);                        /* ultimo byte incompleto */
    for (int i = 0; i < 13; i++) ultimo = disk_alloc_block(&d);
    check("disco de 13 bloques: ultimo alloc es 12", 12, ultimo);
    check("disco de 13 bloques: el 14.o alloc falla", -1, disk_alloc_block(&d));
    disk_destroy(&d);

    disk_init(&d, 1);
    check("disco de 1 bloque: alloc devuelve 0", 0, disk_alloc_block(&d));
    check("disco de 1 bloque: segundo alloc falla", -1, disk_alloc_block(&d));
    disk_destroy(&d);
}

/* ---------- 4. Lectura y escritura ---------- */
static void test_lectura_escritura(void) {
    Disk d;
    char buf[BLOCK_SIZE + 1];
    char lleno[BLOCK_SIZE];
    long b;
    titulo("Lectura y escritura de bloques");

    disk_init(&d, 16);
    b = disk_alloc_block(&d);
    check("write 5 bytes en bloque ocupado", 1,
          disk_write_block(&d, b, "hola", 5));
    memset(buf, 'x', sizeof(buf));
    check("read 5 bytes del mismo bloque", 1, disk_read_block(&d, b, buf, 5));
    check("  contenido leido = \"hola\"", 0, strcmp(buf, "hola"));

    memset(lleno, 'A', BLOCK_SIZE);
    check("write de exactamente 512 bytes", 1,
          disk_write_block(&d, b, lleno, BLOCK_SIZE));
    check("write de 513 bytes (mayor que el bloque)", 0,
          disk_write_block(&d, b, lleno, BLOCK_SIZE + 1));
    check("write con src NULL", 0, disk_write_block(&d, b, NULL, 4));
    check("write en bloque libre (7)", 0, disk_write_block(&d, 7, "x", 1));
    check("write en bloque -1", 0, disk_write_block(&d, -1, "x", 1));
    check("write en bloque 16 (fuera de rango)", 0,
          disk_write_block(&d, 16, "x", 1));
    check("read de bloque libre (7)", 0, disk_read_block(&d, 7, buf, 1));
    check("read con dst NULL", 0, disk_read_block(&d, b, NULL, 1));
    check("read de 513 bytes", 0, disk_read_block(&d, b, buf, BLOCK_SIZE + 1));

    /* al liberar, el contenido se borra */
    disk_free_block(&d, b);
    b = disk_alloc_block(&d);
    memset(buf, 'x', sizeof(buf));
    disk_read_block(&d, b, buf, BLOCK_SIZE);
    check("bloque reasignado llega en ceros (sin datos viejos)", 0,
          buf[0] != 0 || buf[BLOCK_SIZE - 1] != 0);
    disk_destroy(&d);
}

/* ---------- 5. v1 y v2 deben dar lo mismo ---------- */
static void test_equivalencia(void) {
    enum { N = 1000, OPS = 20000 };
    Disk a, b;
    long difs = 0;
    titulo("Equivalencia v1 (bit a bit) vs v2 (optimizada)");

    disk_init(&a, N);
    disk_init(&b, N);
    srand(12345);                             /* semilla fija: reproducible */
    for (int i = 0; i < OPS; i++) {
        if (rand() % 3 != 0) {                /* 2/3 alloc, 1/3 free */
            long r1 = disk_alloc_block_v1(&a);
            long r2 = disk_alloc_block_v2(&b);
            if (r1 != r2) difs++;
        } else {
            long victima = rand() % N;
            int r1 = disk_free_block(&a, victima);
            int r2 = disk_free_block(&b, victima);
            if (r1 != r2) difs++;
        }
    }
    check("20000 operaciones aleatorias: 0 diferencias", 0, difs);
    check("free_blocks iguales al final", (long)a.free_blocks,
          (long)b.free_blocks);
    disk_destroy(&a);
    disk_destroy(&b);
}


/* ---------- 6. Sistema de archivos: creacion y busqueda ---------- */
static void test_fs_crear(void) {
    Disk d;
    FileSystem fs, vacio;
    char largo[FS_NAME_LENGTH + 10], justo[FS_NAME_LENGTH];
    titulo("Sistema de archivos: inicializacion, creacion y busqueda");

    memset(largo, 'x', sizeof(largo) - 1);  largo[sizeof(largo) - 1] = '\0';
    memset(justo, 'y', FS_NAME_LENGTH - 1); justo[FS_NAME_LENGTH - 1] = '\0';

    check("fs_init con fs NULL", 0, fs_init(NULL, &d));
    check("fs_init con disk NULL", 0, fs_init(&fs, NULL));
    memset(&d, 0, sizeof(d));
    check("fs_init con disco sin inicializar", 0, fs_init(&fs, &d));

    disk_init(&d, 32);
    check("fs_init con disco valido", 1, fs_init(&fs, &d));
    check("crear notas.txt de 700 bytes", 1, fs_create(&fs, "notas.txt", 700));
    check("  usa 2 bloques (700 / 512 redondeado)", 2, (long)(32 - d.free_blocks));
    check("  fs_find lo encuentra (indice 0)", 0, fs_find(&fs, "notas.txt"));
    check("fs_find de archivo inexistente", -1, fs_find(&fs, "nada.txt"));
    check("fs_find con nombre NULL", -1, fs_find(&fs, NULL));
    check("crear con nombre duplicado", 0, fs_create(&fs, "notas.txt", 10));
    check("crear con nombre NULL", 0, fs_create(&fs, NULL, 10));
    check("crear con nombre vacio", 0, fs_create(&fs, "", 10));
    check("crear con nombre de 59 caracteres (muy largo)", 0, fs_create(&fs, largo, 10));
    check("crear con nombre de 49 caracteres (maximo)", 1, fs_create(&fs, justo, 10));
    check("crear archivo de 0 bytes", 1, fs_create(&fs, "vacio.txt", 0));
    check("  un archivo de 0 bytes usa 0 bloques", 3, (long)(32 - d.free_blocks));
    check("crear archivo de exactamente 512 bytes", 1, fs_create(&fs, "uno.bin", 512));
    check("  512 bytes = 1 bloque (4 ocupados)", 4, (long)(32 - d.free_blocks));
    check("crear archivo de 513 bytes", 1, fs_create(&fs, "dos.bin", 513));
    check("  513 bytes = 2 bloques (6 ocupados)", 6, (long)(32 - d.free_blocks));
    check("file_count = 5", 5, (long)fs.file_count);

    /* rollback: pide mas bloques de los que hay libres */
    check("crear mas grande que el disco libre", 0,
          fs_create(&fs, "enorme.bin", (size_t)40 * BLOCK_SIZE));
    check("  tras el fallo, los bloques libres no cambian (26)", 26, (long)d.free_blocks);
    check("  y el archivo fallido no queda registrado", -1, fs_find(&fs, "enorme.bin"));
    check("crear archivo de tamano gigante (SIZE_MAX)", 0,
          fs_create(&fs, "gigante", (size_t)-1));

    memset(&vacio, 0, sizeof(vacio));
    check("crear en fs no inicializado", 0, fs_create(&vacio, "a", 1));
    check("fs_find en fs no inicializado", -1, fs_find(&vacio, "a"));

    fs_destroy(&fs);
    check("fs_destroy devuelve todos los bloques", 32, (long)d.free_blocks);
    fs_destroy(NULL);
    check("fs_destroy(NULL) no se cae", 1, 1);
    disk_destroy(&d);
}

/* ---------- 7. Sistema de archivos: limite de archivos y borrado ---------- */
static void test_fs_limites(void) {
    Disk d;
    FileSystem fs;
    char nombre[32];
    int creados = 0;
    titulo("Sistema de archivos: limite de archivos y borrado");

    disk_init(&d, 200);
    fs_init(&fs, &d);
    for (int i = 0; i < FS_MAX_FILES; i++) {
        snprintf(nombre, sizeof(nombre), "f%03d", i);
        creados += fs_create(&fs, nombre, 1);
    }
    check("crear 100 archivos (el maximo)", 100, creados);
    check("el archivo 101 se rechaza", 0, fs_create(&fs, "f_extra", 1));
    check("  los bloques usados siguen siendo 100", 100, (long)(200 - d.free_blocks));

    check("borrar f050", 1, fs_delete(&fs, "f050"));
    check("  libera 1 bloque (101 libres)", 101, (long)d.free_blocks);
    check("  f050 ya no se encuentra", -1, fs_find(&fs, "f050"));
    check("  ahora si cabe un archivo nuevo", 1, fs_create(&fs, "f_extra", 1));
    check("borrar f050 otra vez (ya no existe)", 0, fs_delete(&fs, "f050"));
    check("borrar con nombre NULL", 0, fs_delete(&fs, NULL));
    check("borrar archivo que nunca existio", 0, fs_delete(&fs, "fantasma"));

    fs_destroy(&fs);
    check("destroy con 100 archivos: 0 bloques perdidos", 200, (long)d.free_blocks);
    disk_destroy(&d);

    /* Reutilizacion de bloques tras borrar */
    disk_init(&d, 8);
    fs_init(&fs, &d);
    fs_create(&fs, "a", 512);
    int antes = fs.files[0].blocks[0] >= 0 ? (int)fs.files[0].blocks[0] : -1;
    fs_delete(&fs, "a");
    fs_create(&fs, "b", 512);
    check("el bloque liberado se reutiliza", antes, (int)fs.files[0].blocks[0]);
    fs_destroy(&fs);
    disk_destroy(&d);
}

/* ---------- 8. Sistema de archivos: lectura y escritura ---------- */
static void test_fs_rw(void) {
    Disk d;
    FileSystem fs;
    char buf[2048], esperado[2048];
    titulo("Sistema de archivos: lectura y escritura");

    disk_init(&d, 16);
    fs_init(&fs, &d);
    fs_create(&fs, "datos", 1500);                 /* 3 bloques */

    check("escribir 5 bytes al inicio", 1, fs_write(&fs, "datos", 0, "HOLA!", 5));
    memset(buf, 0, sizeof(buf));
    check("leer los mismos 5 bytes", 1, fs_read(&fs, "datos", 0, buf, 5));
    check("  contenido = \"HOLA!\"", 0, memcmp(buf, "HOLA!", 5));

    /* escritura que cruza la frontera entre el bloque 0 y el 1 */
    check("escribir 20 bytes cruzando el limite de bloque (offset 500)", 1,
          fs_write(&fs, "datos", 500, "AAAAAAAAAAAAAAAAAAAA", 20));
    memset(buf, 0, sizeof(buf));
    check("leer esos 20 bytes cruzando el limite de bloque", 1,
          fs_read(&fs, "datos", 500, buf, 20));
    check("  contenido correcto", 0, memcmp(buf, "AAAAAAAAAAAAAAAAAAAA", 20));
    memset(buf, 0, sizeof(buf));
    fs_read(&fs, "datos", 0, buf, 5);
    check("  la escritura no dano los bytes vecinos (\"HOLA!\")", 0, memcmp(buf, "HOLA!", 5));

    /* escribir y leer el archivo completo */
    for (int i = 0; i < 1500; i++) esperado[i] = (char)('a' + i % 26);
    check("escribir el archivo completo (1500 bytes)", 1,
          fs_write(&fs, "datos", 0, esperado, 1500));
    memset(buf, 0, sizeof(buf));
    check("leer el archivo completo", 1, fs_read(&fs, "datos", 0, buf, 1500));
    check("  coincide byte a byte", 0, memcmp(buf, esperado, 1500));

    /* limites */
    check("leer el ultimo byte (offset 1499)", 1, fs_read(&fs, "datos", 1499, buf, 1));
    check("leer pasando el final (offset 1499, 2 bytes)", 0, fs_read(&fs, "datos", 1499, buf, 2));
    check("leer con offset = tamano y largo 0", 1, fs_read(&fs, "datos", 1500, buf, 0));
    check("leer con offset mayor al tamano", 0, fs_read(&fs, "datos", 1501, buf, 1));
    check("leer mas de lo que mide el archivo", 0, fs_read(&fs, "datos", 0, buf, 1501));
    check("escribir pasando el final", 0, fs_write(&fs, "datos", 1499, "xy", 2));
    check("escribir con offset mayor al tamano", 0, fs_write(&fs, "datos", 9999, "x", 1));
    check("escribir con buffer NULL", 0, fs_write(&fs, "datos", 0, NULL, 4));
    check("leer con buffer NULL", 0, fs_read(&fs, "datos", 0, NULL, 4));
    check("escribir en archivo inexistente", 0, fs_write(&fs, "nada", 0, "x", 1));
    check("leer de archivo inexistente", 0, fs_read(&fs, "nada", 0, buf, 1));

    /* un intento fallido no debe modificar el contenido */
    memset(buf, 0, sizeof(buf));
    fs_read(&fs, "datos", 1495, buf, 5);
    fs_write(&fs, "datos", 1495, "ZZZZZZZZZZ", 10);        /* se pasa del final: debe fallar */
    memset(esperado, 0, sizeof(esperado));
    fs_read(&fs, "datos", 1495, esperado, 5);
    check("escritura rechazada deja el archivo intacto", 0, memcmp(buf, esperado, 5));

    fs_create(&fs, "vacio", 0);
    check("escribir 0 bytes en archivo vacio", 1, fs_write(&fs, "vacio", 0, "x", 0));
    check("escribir 1 byte en archivo de 0 bytes", 0, fs_write(&fs, "vacio", 0, "x", 1));

    fs_destroy(&fs);
    disk_destroy(&d);
}

int main(void) {
    printf("PRUEBAS DE DISCO Y SISTEMA DE ARCHIVOS (BLOCK_SIZE = %d)\n", BLOCK_SIZE);
    test_init();
    test_alloc_free();
    test_disco_lleno();
    test_lectura_escritura();
    test_equivalencia();

    test_fs_crear();
    test_fs_limites();
    test_fs_rw();

    printf("\nRESUMEN: %d pruebas, %d OK, %d FALLO\n", total, total - fallos,
           fallos);
    return fallos == 0 ? 0 : 1;
}
