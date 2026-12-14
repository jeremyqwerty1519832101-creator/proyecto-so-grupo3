PERSONA B - MODULO DE SISTEMA DE ARCHIVOS

Archivos:
- fs.h: estructuras y declaraciones publicas del modulo.
- fs.c: implementacion de creacion, busqueda, eliminacion, listado y transferencia de datos.
- test_fs.c: pruebas independientes del modulo Persona B.

Dependencia:
El modulo utiliza disk.h y las funciones implementadas en disk.c por Persona A.
BLOCK_SIZE es 512 bytes, segun disk.h.

COMPILAR (GCC / MinGW, desde la carpeta del proyecto):
    gcc -std=c11 -Wall -Wextra -pedantic disk.c fs.c test_fs.c -o test_fs.exe

EJECUTAR EN WINDOWS:
    .\test_fs.exe

INTEGRACION:
- Copiar fs.h y fs.c a la carpeta compartida del proyecto.
- Mantener disk.h y disk.c de Persona A.
- No compilar test_disk.c y test_fs.c juntos porque ambos contienen main().
- Para la integracion final, Persona C debe usar un unico main.c y compilarlo junto con disk.c y fs.c.

DECISIONES DE DISENO:
- Se admiten hasta 100 archivos activos.
- Cada nombre admite hasta 49 caracteres mas el terminador nulo.
- El tamano se expresa en bytes y los bloques se calculan con BLOCK_SIZE.
- La asignacion se solicita a disk_alloc_block() y la liberacion a disk_free_block().
- Si la creacion no consigue todos los bloques, se liberan los que ya se habian reservado.
- FileSystem no es propietario del Disk: fs_destroy libera los bloques de sus archivos,
  pero disk_destroy debe llamarse por separado cuando el programa termine.
