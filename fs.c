#include "fs.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static size_t blocks_needed(size_t size_bytes) {
    return size_bytes / BLOCK_SIZE + (size_bytes % BLOCK_SIZE != 0);
}

static int valid_name(const char *name) {
    size_t length;
    if (name == NULL || name[0] == '\0') return 0;
    length = strlen(name);
    return length < FS_NAME_LENGTH;
}

static void clear_file(FSFile *file) {
    if (file == NULL) return;
    free(file->blocks);
    memset(file, 0, sizeof(*file));
}

int fs_init(FileSystem *fs, Disk *disk) {
    if (fs == NULL || disk == NULL || disk->bitmap == NULL || disk->data == NULL ||
        disk->total_blocks == 0) {
        return 0;
    }

    memset(fs, 0, sizeof(*fs));
    fs->disk = disk;
    fs->initialized = 1;
    return 1;
}

void fs_destroy(FileSystem *fs) {
    size_t i;
    if (fs == NULL || !fs->initialized) return;

    for (i = 0; i < FS_MAX_FILES; i++) {
        FSFile *file = &fs->files[i];
        size_t j;
        if (!file->active) continue;
        for (j = 0; j < file->block_count; j++) {
            (void)disk_free_block(fs->disk, file->blocks[j]);
        }
        clear_file(file);
    }

    memset(fs, 0, sizeof(*fs));
}

int fs_find(const FileSystem *fs, const char *name) {
    size_t i;
    if (fs == NULL || !fs->initialized || !valid_name(name)) return -1;

    for (i = 0; i < FS_MAX_FILES; i++) {
        if (fs->files[i].active && strcmp(fs->files[i].name, name) == 0)
            return (int)i;
    }
    return -1;
}

int fs_create(FileSystem *fs, const char *name, size_t size_bytes) {
    size_t i, needed, allocated = 0;
    FSFile *file = NULL;
    long *blocks = NULL;

    if (fs == NULL || !fs->initialized || !valid_name(name)) return 0;
    if (fs_find(fs, name) >= 0) return 0;

    for (i = 0; i < FS_MAX_FILES; i++) {
        if (!fs->files[i].active) {
            file = &fs->files[i];
            break;
        }
    }
    if (file == NULL) return 0;

    needed = blocks_needed(size_bytes);
    if (needed > fs->disk->free_blocks) return 0;

    if (needed > 0) {
        if (needed > (size_t)-1 / sizeof(*blocks)) return 0;
        blocks = malloc(needed * sizeof(*blocks));
        if (blocks == NULL) return 0;

        while (allocated < needed) {
            long block = disk_alloc_block(fs->disk);
            if (block < 0) {
                while (allocated > 0) {
                    --allocated;
                    (void)disk_free_block(fs->disk, blocks[allocated]);
                }
                free(blocks);
                return 0;
            }
            blocks[allocated++] = block;
        }
    }

    memset(file, 0, sizeof(*file));
    strcpy(file->name, name);
    file->size = size_bytes;
    file->blocks = blocks;
    file->block_count = needed;
    file->active = 1;
    fs->file_count++;
    return 1;
}

int fs_delete(FileSystem *fs, const char *name) {
    int index = fs_find(fs, name);
    size_t j;
    FSFile *file;
    if (index < 0) return 0;

    file = &fs->files[index];
    for (j = 0; j < file->block_count; j++) {
        if (!disk_free_block(fs->disk, file->blocks[j])) return 0;
    }
    clear_file(file);
    if (fs->file_count > 0) fs->file_count--;
    return 1;
}

void fs_list(const FileSystem *fs) {
    size_t i;
    if (fs == NULL || !fs->initialized) {
        printf("Sistema de archivos no inicializado.\n");
        return;
    }

    printf("\nARCHIVOS REGISTRADOS\n");
    printf("%-20s %-12s %-12s %s\n", "Nombre", "Tamano(bytes)", "Bloques", "Indices");
    printf("----------------------------------------------------------------\n");
    for (i = 0; i < FS_MAX_FILES; i++) {
        const FSFile *file = &fs->files[i];
        size_t j;
        if (!file->active) continue;
        printf("%-20s %-12zu %-12zu ", file->name, file->size, file->block_count);
        for (j = 0; j < file->block_count; j++) {
            printf("%s%ld", j == 0 ? "" : ",", file->blocks[j]);
        }
        printf("\n");
    }
    if (fs->file_count == 0) printf("(sin archivos)\n");
}

static int transfer(FileSystem *fs, const FSFile *file, size_t offset,
                    void *buffer, size_t length, int writing) {
    unsigned char *bytes = (unsigned char *)buffer;
    size_t completed = 0;

    if (length == 0) return 1;
    if (buffer == NULL || offset > file->size || length > file->size - offset)
        return 0;

    while (completed < length) {
        size_t position = offset + completed;
        size_t block_index = position / BLOCK_SIZE;
        size_t block_offset = position % BLOCK_SIZE;
        size_t chunk = BLOCK_SIZE - block_offset;
        unsigned char block_buffer[BLOCK_SIZE];

        if (chunk > length - completed) chunk = length - completed;
        if (block_index >= file->block_count) return 0;

        if (writing) {
            /* Preserva los bytes del bloque que no forman parte de esta escritura. */
            if (!disk_read_block(fs->disk, file->blocks[block_index],
                                 block_buffer, BLOCK_SIZE)) return 0;
            memcpy(block_buffer + block_offset, bytes + completed, chunk);
            if (!disk_write_block(fs->disk, file->blocks[block_index],
                                  block_buffer, BLOCK_SIZE)) return 0;
        } else {
            if (!disk_read_block(fs->disk, file->blocks[block_index],
                                 block_buffer, BLOCK_SIZE)) return 0;
            memcpy(bytes + completed, block_buffer + block_offset, chunk);
        }
        completed += chunk;
    }
    return 1;
}

int fs_read(const FileSystem *fs, const char *name, size_t offset,
            void *buffer, size_t length) {
    int index = fs_find(fs, name);
    if (index < 0) return 0;
    return transfer((FileSystem *)fs, &fs->files[index], offset, buffer, length, 0);
}

int fs_write(FileSystem *fs, const char *name, size_t offset,
             const void *buffer, size_t length) {
    int index = fs_find(fs, name);
    if (index < 0) return 0;
    return transfer(fs, &fs->files[index], offset, (void *)buffer, length, 1);
}
