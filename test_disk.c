#include <stdio.h>
#include <string.h>
#include "disk.h"

static int fallos = 0;
static void check(const char *nombre, int ok) {
    printf("%-42s %s\n", nombre, ok ? "OK" : "FALLO");
    if (!ok) fallos++;
}

int main(void) {
    Disk d;
    char buf[16] = {0};
    check("Inicializar disco de 10 bloques", disk_init(&d, 10));
    check("Primer bloque asignado es 0", disk_alloc_block(&d) == 0);
    check("Segundo bloque asignado es 1", disk_alloc_block(&d) == 1);
    check("Escribir en bloque ocupado", disk_write_block(&d, 1, "hola", 5));
    check("Leer el mismo contenido",
          disk_read_block(&d, 1, buf, 5) && strcmp(buf, "hola") == 0);
    check("Liberar bloque 0", disk_free_block(&d, 0));
    check("Rechazar doble liberacion", !disk_free_block(&d, 0));
    check("Reutilizar bloque 0", disk_alloc_block(&d) == 0);
    for (int i = 2; i < 10; i++) disk_alloc_block(&d);
    check("Disco lleno devuelve -1", disk_alloc_block(&d) == -1);
    check("Rechazar indice fuera de rango", !disk_free_block(&d, 10));
    disk_destroy(&d);
    printf("Fallos: %d\n", fallos);
    return fallos != 0;
}
