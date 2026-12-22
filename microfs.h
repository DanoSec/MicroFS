#ifndef MICROFS_H
#define MICROFS_H

#define SIZE_BLOQUE 512                 // Tamaño de cada bloque en bytes
#define MAX_INODOS 24                   // Número total de inodos de la partición
#define MAX_FICHEROS 20                 // Número máximo de entradas del directorio
#define MAX_BLOQUES_DATOS 96            // Número total de bloques destinados a datos

// ### DISTRIBUCIÓN DE LOS BLOQUES DE LA PARTICIÓN ### //
#define BLOQUE_SUPERBLOQUE 0            // Identificador del bloque del superbloque
#define BLOQUE_BYTEMAPS 1               // Identificador del bloque de los bytemaps
#define BLOQUE_INODOS 2                 // Identificador del bloque de la tabla de inodos
#define BLOQUE_DIRECTORIO 3             // Identificador del bloque del directorio raíz
#define PRIM_BLOQUE_DATOS 4             // Identificador del primer bloque de datos

// Número total de bloques de la partición (metadatos + datos)
// Superbloque + bytemaps + tabla de inodos + directorio + bloques de datos
#define MAX_BLOQUES_PARTICION (MAX_BLOQUES_DATOS + PRIM_BLOQUE_DATOS)

#define MAX_IDENTIFICADORES_BLOQUE 7    // Número máximo de identificadores de bloque por inodo
#define LEN_NOMBRE_ARCHIVO 17           // Tamaño del array del nombre (16 bytes + carácter nulo)
#define NULL_INODO 0xFFFF               // Valor que indica que no hay un inodo asignado
#define NULL_BLOQUE 0xFFFF              // Valor que indica que no hay un bloque asignado

// ### LOS DISTINTOS COMANDOS DEL SIMULADOR ### //
typedef enum {
  INVALIDO, INFO, BYTEMAPS, DIR, RENAME, IMPRIMIR, REMOVE, COPY, SALIR, CLEAR
} COMANDO;

// ### RESULTADOS DE LAS OPERACIONES DEL SIMULADOR ### //
typedef enum {
  OPERACION_OK,
  ERROR_FICHERO_NO_ENCONTRADO,
  ERROR_FICHERO_YA_EXISTE,
  ERROR_NOMBRE_RESERVADO,
  ERROR_MEMORIA,
  ERROR_SIN_INODOS,
  ERROR_SIN_BLOQUES,
  ERROR_DIRECTORIO_LLENO
} RESULTADO;

// ### INSTRUCCIÓN INTRODUCIDA POR EL USUARIO ### //
typedef struct {
  COMANDO orden;
  char argumento1[LEN_NOMBRE_ARCHIVO];
  char argumento2[LEN_NOMBRE_ARCHIVO];
} INSTRUCCION;

// ### ESTRUCTURA DEL SUPERBLOQUE, OCUPA UN BLOQUE COMPLETO ### //
typedef struct {
  unsigned int s_inodes_count;          // Inodos de la partición
  unsigned int s_blocks_count;          // Bloques de la partición
  unsigned int s_free_blocks_count;     // Bloques libres
  unsigned int s_free_inodes_count;     // Inodos libres
  unsigned int s_first_data_block;      // Primer bloque de datos
  unsigned int s_block_size;            // Tamaño del bloque en bytes
  unsigned char s_relleno[SIZE_BLOQUE   // Relleno extra para que la estructura
  - 6 * sizeof(unsigned int)];          // ocupe los 512 Bytes que ocupa el bloque
} EXT_SIMPLE_SUPERBLOCK;

// ### BYTEMAPS, OCUPA UN BLOQUE COMPLETO ### //
typedef struct {
  unsigned char bmap_bloques[MAX_BLOQUES_PARTICION];
  unsigned char bmap_inodos[MAX_INODOS];  // inodos 0 y 1 reservados, inodo 2 directorio raíz
  unsigned char bmap_relleno[SIZE_BLOQUE
  - (MAX_BLOQUES_PARTICION + MAX_INODOS) * sizeof(char)];
} EXT_BYTE_MAPS;

// ### INODO ### //
typedef struct {
  unsigned int size_fichero;
  unsigned short int i_nbloque[MAX_IDENTIFICADORES_BLOQUE];
} EXT_SIMPLE_INODE;

// ### LISTA DE INODOS, OCUPA UN BLOQUE COMPLETO ### //
typedef struct {
  EXT_SIMPLE_INODE blq_inodos[MAX_INODOS];
  unsigned char blq_relleno[SIZE_BLOQUE - MAX_INODOS*sizeof(EXT_SIMPLE_INODE)];
} EXT_BLQ_INODOS;

// ### ENTRADA INDIVIDUAL DEL DIRECTORIO ### //
typedef struct {
  char dir_nfich[LEN_NOMBRE_ARCHIVO];
  unsigned short int dir_inodo;
} EXT_ENTRADA_DIR;

// ### BLOQUE DE DATOS ### //
typedef struct{
  unsigned char dato[SIZE_BLOQUE];
} EXT_DATOS;

#endif // MICROFS_H
