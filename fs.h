#ifndef FS_H
#define FS_H

#include <stddef.h>
#include "disk.h"

#define FS_MAX_FILES 100
#define FS_NAME_LENGTH 50

/* Metadatos de un archivo dentro del sistema de archivos simulado. */
typedef struct {
    char name[FS_NAME_LENGTH];
    size_t size;             /* Tamano en bytes. */
    long *blocks;             /* Indices de bloques reservados en Disk. */
    size_t block_count;
    int active;
} FSFile;

/* El disco es externo: FS lo utiliza, pero no es su propietario. */
typedef struct {
    Disk *disk;
    FSFile files[FS_MAX_FILES];
    size_t file_count;
    int initialized;
} FileSystem;

/* Inicializa el modulo y lo vincula con un disco ya inicializado. */
int fs_init(FileSystem *fs, Disk *disk);

/* Libera los bloques de los archivos y la memoria del modulo.
   No destruye el objeto Disk. */
void fs_destroy(FileSystem *fs);

/* Crea un archivo de tamano size_bytes. Devuelve 1 si tiene exito. */
int fs_create(FileSystem *fs, const char *name, size_t size_bytes);

/* Elimina un archivo y libera sus bloques. */
int fs_delete(FileSystem *fs, const char *name);

/* Devuelve el indice del archivo o -1 si no existe. */
int fs_find(const FileSystem *fs, const char *name);

/* Imprime los archivos registrados y sus bloques. */
void fs_list(const FileSystem *fs);

/* Lee/escribe bytes desde offset. Devuelve 1 si toda la operacion tiene exito.
   No permite leer ni escribir fuera del tamano declarado del archivo. */
int fs_read(const FileSystem *fs, const char *name, size_t offset,
            void *buffer, size_t length);
int fs_write(FileSystem *fs, const char *name, size_t offset,
             const void *buffer, size_t length);

#endif
