/*
 * main.c - Persona C
 * Programa principal: menu de comandos para operar el sistema de archivos
 * simulado (modulo B) sobre el disco simulado (modulo A).
 *
 * Uso:   ./main [bloques]       (por defecto 64 bloques de 512 bytes)
 * Los comandos se leen de la entrada estandar, asi que tambien se puede
 * automatizar:  ./main < comandos.txt
 *
 * Compilar:  gcc -std=c11 -Wall -Wextra -pedantic main.c disk.c fs.c -o main
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <ctype.h>
#include "disk.h"
#include "fs.h"

#define LINE_LEN        512      /* tamano maximo de una linea de comando   */
#define DEFAULT_BLOCKS  64       /* bloques del disco si no se indica otro  */
#define MAX_BLOCKS      65536    /* tope razonable: 32 MiB de disco simulado */
#define READ_MAX        65536    /* maximo de bytes que 'leer' muestra       */

/* Convierte un texto a size_t. Solo acepta digitos (rechaza "-5", "abc",
   "12x", vacio o numeros que no caben). Devuelve 1 si fue valido. */
static int parse_size(const char *s, size_t *out) {
    char *end;
    unsigned long long v;
    const char *p;

    if (s == NULL || *s == '\0') return 0;
    for (p = s; *p != '\0'; p++)
        if (!isdigit((unsigned char)*p)) return 0;

    errno = 0;
    v = strtoull(s, &end, 10);
    if (errno == ERANGE || *end != '\0' || v > (unsigned long long)SIZE_MAX)
        return 0;
    *out = (size_t)v;
    return 1;
}

static void print_help(void) {
    printf("\nCOMANDOS DISPONIBLES\n");
    printf("  crear   <nombre> <bytes>          crea un archivo de ese tamano\n");
    printf("  borrar  <nombre>                  elimina el archivo y libera sus bloques\n");
    printf("  listar                            muestra los archivos y sus bloques\n");
    printf("  escribir <nombre> <offset> <txt>  escribe texto desde el byte offset\n");
    printf("  leer    <nombre> <offset> <largo> muestra bytes del archivo\n");
    printf("  info                              estado del disco\n");
    printf("  ayuda                             muestra este menu\n");
    printf("  salir                             termina el programa\n\n");
}

static void cmd_info(const FileSystem *fs) {
    const Disk *d = fs->disk;
    printf("Disco: %zu bloques de %d bytes | libres: %zu | ocupados: %zu | archivos: %zu\n",
           d->total_blocks, BLOCK_SIZE, d->free_blocks,
           d->total_blocks - d->free_blocks, fs->file_count);
}

static void cmd_crear(FileSystem *fs, const char *name, const char *size_txt) {
    size_t size;
    if (name == NULL || size_txt == NULL) {
        printf("Uso: crear <nombre> <bytes>\n");
        return;
    }
    if (strlen(name) >= FS_NAME_LENGTH) {
        printf("Error: el nombre admite maximo %d caracteres.\n", FS_NAME_LENGTH - 1);
        return;
    }
    if (!parse_size(size_txt, &size)) {
        printf("Error: el tamano debe ser un numero entero positivo.\n");
        return;
    }
    if (fs_create(fs, name, size))
        printf("Archivo '%s' creado (%zu bytes).\n", name, size);
    else
        printf("Error: no se pudo crear '%s' (nombre repetido, sin espacio o limite de archivos).\n", name);
}

static void cmd_borrar(FileSystem *fs, const char *name) {
    if (name == NULL) { printf("Uso: borrar <nombre>\n"); return; }
    if (fs_delete(fs, name))
        printf("Archivo '%s' eliminado.\n", name);
    else
        printf("Error: el archivo '%s' no existe.\n", name);
}

static void cmd_escribir(FileSystem *fs, const char *name, const char *off_txt,
                         const char *text) {
    size_t offset;
    if (name == NULL || off_txt == NULL || text == NULL) {
        printf("Uso: escribir <nombre> <offset> <texto>\n");
        return;
    }
    while (*text == ' ' || *text == '\t') text++;     /* quita espacios previos */
    if (*text == '\0') { printf("Error: el texto esta vacio.\n"); return; }
    if (!parse_size(off_txt, &offset)) {
        printf("Error: el offset debe ser un numero entero positivo.\n");
        return;
    }
    if (fs_write(fs, name, offset, text, strlen(text)))
        printf("Escritos %zu bytes en '%s' desde el byte %zu.\n", strlen(text), name, offset);
    else
        printf("Error: no se pudo escribir (archivo inexistente o fuera del tamano del archivo).\n");
}

static void cmd_leer(const FileSystem *fs, const char *name, const char *off_txt,
                     const char *len_txt) {
    size_t offset, length, i;
    unsigned char *buf;

    if (name == NULL || off_txt == NULL || len_txt == NULL) {
        printf("Uso: leer <nombre> <offset> <largo>\n");
        return;
    }
    if (!parse_size(off_txt, &offset) || !parse_size(len_txt, &length)) {
        printf("Error: offset y largo deben ser numeros enteros positivos.\n");
        return;
    }
    if (length == 0 || length > READ_MAX) {
        printf("Error: el largo debe estar entre 1 y %d.\n", READ_MAX);
        return;
    }
    buf = malloc(length + 1);
    if (buf == NULL) { printf("Error: sin memoria.\n"); return; }

    if (fs_read(fs, name, offset, buf, length)) {
        printf("Contenido: ");
        for (i = 0; i < length; i++)                  /* oculta bytes no imprimibles */
            putchar(isprint(buf[i]) ? buf[i] : '.');
        putchar('\n');
    } else {
        printf("Error: no se pudo leer (archivo inexistente o fuera del tamano del archivo).\n");
    }
    free(buf);
}

int main(int argc, char *argv[]) {
    Disk disk;
    FileSystem fs;
    char line[LINE_LEN];
    size_t blocks = DEFAULT_BLOCKS;
    int running = 1;

    if (argc > 1 && (!parse_size(argv[1], &blocks) || blocks == 0 || blocks > MAX_BLOCKS)) {
        fprintf(stderr, "Uso: %s [bloques]   (entre 1 y %d)\n", argv[0], MAX_BLOCKS);
        return 1;
    }
    if (!disk_init(&disk, blocks)) {
        fprintf(stderr, "Error: no se pudo crear el disco.\n");
        return 1;
    }
    if (!fs_init(&fs, &disk)) {
        fprintf(stderr, "Error: no se pudo iniciar el sistema de archivos.\n");
        disk_destroy(&disk);
        return 1;
    }

    printf("SISTEMA DE ARCHIVOS SIMULADO (%zu bloques de %d bytes)\n", blocks, BLOCK_SIZE);
    printf("Escribe 'ayuda' para ver los comandos.\n");

    while (running) {
        char *cmd, *a1, *a2, *a3;

        printf("fs> ");
        fflush(stdout);
        if (fgets(line, sizeof(line), stdin) == NULL) break;       /* fin de entrada */

        if (strchr(line, '\n') == NULL && !feof(stdin)) {          /* linea demasiado larga */
            int c;
            while ((c = getchar()) != '\n' && c != EOF) { }
            printf("Error: linea demasiado larga (maximo %d caracteres).\n", LINE_LEN - 1);
            continue;
        }

        cmd = strtok(line, " \t\r\n");
        if (cmd == NULL) continue;                                  /* linea vacia */

        if (strcmp(cmd, "crear") == 0) {
            a1 = strtok(NULL, " \t\r\n");
            a2 = strtok(NULL, " \t\r\n");
            cmd_crear(&fs, a1, a2);
        } else if (strcmp(cmd, "borrar") == 0) {
            a1 = strtok(NULL, " \t\r\n");
            cmd_borrar(&fs, a1);
        } else if (strcmp(cmd, "listar") == 0) {
            fs_list(&fs);
        } else if (strcmp(cmd, "escribir") == 0) {
            a1 = strtok(NULL, " \t\r\n");
            a2 = strtok(NULL, " \t\r\n");
            a3 = strtok(NULL, "\r\n");                              /* resto de la linea */
            cmd_escribir(&fs, a1, a2, a3);
        } else if (strcmp(cmd, "leer") == 0) {
            a1 = strtok(NULL, " \t\r\n");
            a2 = strtok(NULL, " \t\r\n");
            a3 = strtok(NULL, " \t\r\n");
            cmd_leer(&fs, a1, a2, a3);
        } else if (strcmp(cmd, "info") == 0) {
            cmd_info(&fs);
        } else if (strcmp(cmd, "ayuda") == 0) {
            print_help();
        } else if (strcmp(cmd, "salir") == 0) {
            running = 0;
        } else {
            printf("Comando desconocido: '%s'. Escribe 'ayuda'.\n", cmd);
        }
    }

    /* Orden de limpieza: primero el FS (libera sus bloques y memoria), luego el disco. */
    fs_destroy(&fs);
    disk_destroy(&disk);
    printf("Hasta luego.\n");
    return 0;
}
