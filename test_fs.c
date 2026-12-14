#include <stdio.h>
#include <string.h>
#include "disk.h"
#include "fs.h"

static int failures = 0;
static void check(const char *description, int ok) {
    printf("%-48s %s\n", description, ok ? "OK" : "FALLO");
    if (!ok) failures++;
}

int main(void) {
    Disk disk;
    FileSystem fs;
    char received[32] = {0};
    const char message[] = "Prueba del modulo Persona B";

    check("Inicializar disco", disk_init(&disk, 16));
    check("Inicializar sistema de archivos", fs_init(&fs, &disk));
    check("Crear archivo notas.txt (700 bytes)", fs_create(&fs, "notas.txt", 700));
    check("Buscar archivo existente", fs_find(&fs, "notas.txt") >= 0);
    check("Escribir contenido", fs_write(&fs, "notas.txt", 20, message, sizeof(message)));
    check("Leer contenido", fs_read(&fs, "notas.txt", 20, received, sizeof(message)) &&
          memcmp(received, message, sizeof(message)) == 0);
    check("Rechazar nombre duplicado", !fs_create(&fs, "notas.txt", 10));
    check("Rechazar lectura fuera del tamano", !fs_read(&fs, "notas.txt", 699, received, 2));
    check("Crear archivo vacio", fs_create(&fs, "vacio.txt", 0));
    check("Eliminar archivo", fs_delete(&fs, "notas.txt"));
    check("No encontrar archivo eliminado", fs_find(&fs, "notas.txt") == -1);
    check("Bloques liberados y reutilizables", disk.free_blocks == 16);

    fs_list(&fs);
    fs_destroy(&fs);
    disk_destroy(&disk);

    printf("\nFallos: %d\n", failures);
    return failures != 0;
}
