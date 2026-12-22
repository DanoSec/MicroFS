#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "microfs.h"

// Longitud del comando que puede
// introducir el usuario por el prompt
#define LONGITUD_COMANDO 100

// Prototipos de funciones
INSTRUCCION interpretar_comando(char *strcomando);
void mostrar_bytemaps(const EXT_BYTE_MAPS *ext_bytemaps);
void mostrar_superbloque(const EXT_SIMPLE_SUPERBLOCK *psup);
void listar_ficheros(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos);
int buscar_ficheros(const EXT_ENTRADA_DIR *directorio, const char *nombre);
RESULTADO renombrar_fichero(EXT_ENTRADA_DIR *directorio, const char *nombreantiguo, const char *nombrenuevo);

RESULTADO mostrar_contenido_fichero(const EXT_ENTRADA_DIR *directorio, const EXT_BLQ_INODOS *inodos,
                               const EXT_DATOS *memdatos, const char *nombre);

RESULTADO borrar_fichero(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, EXT_BYTE_MAPS *ext_bytemaps,
                    EXT_SIMPLE_SUPERBLOCK *ext_superblock, const char *nombre);

RESULTADO copiar_fichero(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, EXT_BYTE_MAPS *ext_bytemaps,
                    EXT_SIMPLE_SUPERBLOCK *ext_superblock, EXT_DATOS *memdatos, 
                    const char *nombreorigen, const char *nombredestino);

bool guardar_superbloque(const EXT_SIMPLE_SUPERBLOCK *ext_superblock, FILE *fich);
bool guardar_bytemaps(const EXT_BYTE_MAPS *ext_bytemaps, FILE *fich);
bool guardar_inodos_directorio(const EXT_ENTRADA_DIR *directorio, const EXT_BLQ_INODOS *inodos, FILE *fich);
bool guardar_datos(const EXT_DATOS *memdatos, FILE *fich);

// Función que se encarga de mostrar el error correpondiente al tipo del enum
void mostrar_error(RESULTADO resultado, const char *nombreorigen, const char *nombredestino);

void limpiar_pantalla(void);   // Función que limpia la terminal/consola como el comando clear en linux
                           // mediante secuencias de control ANSI construidas con caracteres ASCII

void mostrar_bienvenida(void); // Función que imprimir un arte Ascii con el título

int main(void) {
  const char *nombre_fichero = "microfs.bin"; // Nombre del fichero binario que vamos a interpretar
  char comando[LONGITUD_COMANDO];               // Instrucción completa introducida por el usuario

  INSTRUCCION instruccion;                      // Guardamos en ella la orden, el primer y el segundo arg.
  EXT_SIMPLE_SUPERBLOCK ext_superblock;         // Toda la info del supeprbloque (Bloque 0)
  EXT_BYTE_MAPS ext_bytemaps;                   // Los bytemaps de bloques e inodos
  EXT_BLQ_INODOS ext_blq_inodos;                // Tabla de todos los Inodos (Bloque 2)
  EXT_ENTRADA_DIR directorio[MAX_FICHEROS];     // Un array de entradas del directorio raíz
  EXT_DATOS datosfich[MAX_BLOQUES_PARTICION];   // El fichero binario completo, todos los bloques
  EXT_DATOS memdatos[MAX_BLOQUES_DATOS];        // Todos los bloque de datos del fichero
  RESULTADO resultado;                          // Variable que guarda el resultado de una operación

  // Lectura del fichero completo de una sola vez
  FILE *file = fopen(nombre_fichero,"r+b");

  if (file == NULL) {
    fprintf(stderr, "Error: No se ha podido abrir el fichero\n");
    return EXIT_FAILURE;
  }

  // Leo el fichero binario completo y luego guardo en datosfich (Datos del fiherco)
  if (fread(datosfich, SIZE_BLOQUE, MAX_BLOQUES_PARTICION, file) != MAX_BLOQUES_PARTICION) {
    fprintf(stderr, "Error: No se ha leído la particion completa\n");
    fclose(file);
    return EXIT_FAILURE;
  }

  /* ESTRUCTURA DE BLOQUES DEL FICHERO 'particion.bin'
   * - Bloque 0 -> Superbloque
   * - Bloque 1 -> Bytemaps de bloques e inodos
   * - Bloque 2 -> Tabla de inodos
   * - Bloque 3 -> Entradas del directorio raíz
   * - Bloque 4 - 99 -> Los bloques de datos
  */

  memcpy(&ext_superblock, &datosfich[BLOQUE_SUPERBLOQUE], sizeof(ext_superblock));
  memcpy(&ext_bytemaps, &datosfich[BLOQUE_BYTEMAPS], sizeof(ext_bytemaps));
  memcpy(&ext_blq_inodos, &datosfich[BLOQUE_INODOS], sizeof(ext_blq_inodos));
  memcpy(directorio, &datosfich[BLOQUE_DIRECTORIO], sizeof(directorio));
  memcpy(memdatos, &datosfich[PRIM_BLOQUE_DATOS], sizeof(memdatos));

  // Limpio la consola y muestro el texto de bienvenida
  limpiar_pantalla();
  mostrar_bienvenida();

  // Buce de tratamiento de comandos

  bool continuar = true;
  int estado = EXIT_SUCCESS;

  while (continuar) {

    // Muestro el prompt
    printf(">> ");
    fflush(stdout);

    // Leo la instrucción del usuario
    // fgets devolverá NULL si hay un error o EOF antes de leer nada
    if (fgets(comando, sizeof(comando), stdin) == NULL) {

      if (ferror(stdin)) { // Compruebo si hay algún error en el flujo de entrada
        fprintf(stderr, "Error leyendo el comando\n");
        estado = EXIT_FAILURE;
      }

      break;
    }

    // Interpreto  y valido la instrucción
    instruccion = interpretar_comando(comando);

    switch (instruccion.orden) {
      case INFO:
        mostrar_superbloque(&ext_superblock);
        break;

      case BYTEMAPS:
        mostrar_bytemaps(&ext_bytemaps);
        break;

      case DIR:
        listar_ficheros(directorio, &ext_blq_inodos);
        break;

      case IMPRIMIR:
        resultado = mostrar_contenido_fichero(directorio, &ext_blq_inodos, memdatos, instruccion.argumento1);

        if (resultado != OPERACION_OK) {
          mostrar_error(resultado, instruccion.argumento1, NULL);
        }
        break;

      case RENAME:
        resultado = renombrar_fichero(directorio, instruccion.argumento1, instruccion.argumento2);

        if (resultado != OPERACION_OK) {
          mostrar_error(resultado, instruccion.argumento1, instruccion.argumento2);
        } else if (!guardar_inodos_directorio(directorio, &ext_blq_inodos, file) || fflush(file) != 0) {
          fprintf(stderr, "Error al guardar los cambios en la partición\n");
          estado = EXIT_FAILURE;
          continuar = false;
        }
        break;

      case REMOVE:
        resultado = borrar_fichero(directorio, &ext_blq_inodos, &ext_bytemaps, &ext_superblock, instruccion.argumento1);

        if (resultado != OPERACION_OK) {
          mostrar_error(resultado, instruccion.argumento1, NULL);
        } else if (!guardar_inodos_directorio(directorio, &ext_blq_inodos, file) ||
                   !guardar_superbloque(&ext_superblock, file) ||
                   !guardar_bytemaps(&ext_bytemaps, file) || fflush(file) != 0) {

          fprintf(stderr, "Error al guardar los cambios en la partición\n");
          estado = EXIT_FAILURE;
          continuar = false;
        }
        break;

      case COPY:
        resultado = copiar_fichero(directorio, &ext_blq_inodos, &ext_bytemaps, &ext_superblock, memdatos, instruccion.argumento1, instruccion.argumento2);

        if (resultado != OPERACION_OK) {
          mostrar_error(resultado, instruccion.argumento1, instruccion.argumento2);
        } else if (!guardar_inodos_directorio(directorio, &ext_blq_inodos, file) ||
                   !guardar_superbloque(&ext_superblock, file) ||
                   !guardar_bytemaps(&ext_bytemaps, file) ||
                   !guardar_datos(memdatos, file) || fflush(file) != 0) {

          fprintf(stderr, "Error al guardar los cambios en la partición\n");
          estado = EXIT_FAILURE;
          continuar = false;
        }
        break;

      case CLEAR:
        limpiar_pantalla();
        break;

      case SALIR:
        continuar = false;
        break;

      case INVALIDO:
        fprintf(stderr, "ERROR: Comando ilegal [bytemaps,copy,dir,info,imprimir,rename,remove,salir,clear]\n");
        break;
    }
  }

  // Cierro el fichero
  if (fclose(file) != 0) {
    fprintf(stderr, "Error cerrando el fichero\n");
    return EXIT_FAILURE;
  }

  return estado;
}

INSTRUCCION interpretar_comando(char *strcomando) {
  INSTRUCCION instruccion = {0};
  const char *delimitadores = " \t\n\r";

  // Hago uso de strtok para dividir la instrucción del usuario
  // Uso varios delimitadores para que sea más robusto.
  // El de salto de línea será necesario porque el fgets lo deja al leer una línea
  char *orden = strtok(strcomando, delimitadores);

  if (orden == NULL) {
    return instruccion;
  }

  char *argumento1 = strtok(NULL, delimitadores);
  char *argumento2 = strtok(NULL, delimitadores);
  char *extra = strtok(NULL, delimitadores);

  // Compruebo la orden para mapear el comando correspondiente
  if (strcmp(orden, "info") == 0) instruccion.orden = INFO;
  else if (strcmp(orden, "bytemaps") == 0) instruccion.orden = BYTEMAPS;
  else if (strcmp(orden, "dir") == 0 || strcmp(orden, "ls") == 0) instruccion.orden = DIR;
  else if (strcmp(orden, "rename") == 0 || strcmp(orden, "mv") == 0) instruccion.orden = RENAME;
  else if (strcmp(orden, "imprimir") == 0 || strcmp(orden, "cat") == 0) instruccion.orden = IMPRIMIR;
  else if (strcmp(orden, "remove") == 0 || strcmp(orden, "rm") == 0) instruccion.orden = REMOVE;
  else if (strcmp(orden, "copy") == 0 || strcmp(orden, "cp") == 0) instruccion.orden = COPY;
  else if (strcmp(orden, "salir") == 0 || strcmp(orden, "exit") == 0) instruccion.orden = SALIR;
  else if (strcmp(orden, "limpiar") == 0 || strcmp(orden, "clear") == 0) instruccion.orden = CLEAR;
  else instruccion.orden = INVALIDO; // No sería necesario porque ya es inválido por defecto

  // Me aseguro dependiendo del comando si tiene el número correcto de argumentos
  switch (instruccion.orden) {
    // Comandos sin argumentos
    case INFO:
    case BYTEMAPS:
    case DIR:
    case SALIR:
    case CLEAR:
      if (argumento1 != NULL) instruccion.orden = INVALIDO;
      break;

    // Comandos con un argumento
    case IMPRIMIR:
    case REMOVE:
      if (argumento1 == NULL || argumento2 != NULL) instruccion.orden = INVALIDO;
      break;

    // Comandos con dos argumentos
    case RENAME:
    case COPY:
      if (argumento1 == NULL || argumento2 == NULL || extra != NULL) instruccion.orden = INVALIDO;
      break;
    case INVALIDO:
      break;
  }

  if (instruccion.orden != INVALIDO) {

    // Si el nombre pasado como argumento supera en caracteres
    // al tamaño permitido se tomará como inválido

    if (argumento1 != NULL && strlen(argumento1) >= sizeof(instruccion.argumento1)) {
      instruccion.orden = INVALIDO;
      return instruccion;
    }

    if (argumento2 != NULL && strlen(argumento2) >= sizeof(instruccion.argumento2)) {
      instruccion.orden = INVALIDO;
      return instruccion;
    }

    // Copio los argumentos ahora que ya están validados
    if (argumento1 != NULL) strcpy(instruccion.argumento1, argumento1);
    if (argumento2 != NULL) strcpy(instruccion.argumento2, argumento2);

  }

  // Devuelvo la estructura
  return instruccion;
}

void mostrar_superbloque(const EXT_SIMPLE_SUPERBLOCK *psup) {
  printf("Bloque %u Bytes\n", psup->s_block_size);
  printf("Inodos particion = %u\n", psup->s_inodes_count);
  printf("Inodos libres = %u\n", psup->s_free_inodes_count);
  printf("Bloques particion = %u\n", psup->s_blocks_count);
  printf("Bloques libres = %u\n", psup->s_free_blocks_count);
  printf("Primer bloque de datos = %u\n", psup->s_first_data_block);
}

void mostrar_bytemaps(const EXT_BYTE_MAPS *ext_bytemaps) {
  printf("Inodos: ");

  for (int i = 0; i < MAX_INODOS; i++) {
    printf("%d ", ext_bytemaps->bmap_inodos[i]);
  }

  // En el enunciado sale [0-25] pero no sería correcto ya que pide
  // Los primeros 25 y empieza en 0 no en 1 por tanto poner [0-25]
  // Sería mostrar los primeros 26
  printf("\nBloques [0-24]: ");

  // Harcodeo el 25 en el código ya que lo pide así expresamente
  // el enunciado.
  for (int i = 0; i < 25; i++) {
    printf("%d ", ext_bytemaps->bmap_bloques[i]);
  }

  printf("\n");
}

void listar_ficheros(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos) {
  for (int i = 0; i < MAX_FICHEROS; i++) {

    // Si, si que hay un número de inodo instanciado
    // Y no es el inodo número 2 correspondiente al directorio raíz:
    if (directorio[i].dir_inodo != NULL_INODO && directorio[i].dir_inodo != 2) {
      printf("%s\t", directorio[i].dir_nfich);
      printf("tamaño: %u\t", inodos->blq_inodos[directorio[i].dir_inodo].size_fichero);
      printf("inodo: %hu\t", directorio[i].dir_inodo);

      // Imprimo los bloques de datos para ese inodo
      printf("bloques: ");
      for (int j = 0; j < MAX_IDENTIFICADORES_BLOQUE; j++) {
        unsigned short int bloque = inodos->blq_inodos[directorio[i].dir_inodo].i_nbloque[j];

        if (bloque != NULL_BLOQUE) {
          printf("%hu ", bloque);
        }
      }

      printf("\n");
    }
  }
}

// Devuelve el índice de la entrada del directorio
// correspondiente al fichero buscado, o -1 si no existe.
int buscar_ficheros(const EXT_ENTRADA_DIR *directorio, const char *nombre) {
  for (int i = 0; i < MAX_FICHEROS; i++) {
    if (directorio[i].dir_inodo != NULL_INODO && directorio[i].dir_inodo != 2) {
      if (strcmp(directorio[i].dir_nfich, nombre) == 0) {
        return i;
      }
    }
  }

  // En caso de no existir el archivo:
  return -1;
}

RESULTADO renombrar_fichero(EXT_ENTRADA_DIR *directorio, const char *nombreantiguo, const char *nombrenuevo) {
  // Compruebo que el fichero original existe
  int indice_dir = buscar_ficheros(directorio, nombreantiguo);

  // Si el fichero al cual se le quiere modificar
  // el nombre no existe, devuelvo el error correspondiente
  if (indice_dir == -1) return ERROR_FICHERO_NO_ENCONTRADO;

  // Compruebo que el nuevo nombre no corresponde con el nombre reservado '.'
  // (directorio actual que es la raíz en este caso)
  if (strcmp(nombrenuevo, ".") == 0) return ERROR_NOMBRE_RESERVADO;

  // Compruebo que el nuevo nombre no está ocupado
  // Esto es un requerimiento específico del profesor, si quisieramos tener un comportamiento
  // parcido al comando mv de unix, si el nombre nuevo existiera el archivo se sobreescribiría

  // Si el nombre de destino ya existe devuelvo el error correspondiente
  if (buscar_ficheros(directorio, nombrenuevo) != -1) return ERROR_FICHERO_YA_EXISTE;

  // Si lo anterior se ha cumplido/no ha dado fallo procedo a cambiar el nombre

  // IMPORTANTE: Doy por hecho que el nombrenuevo tiene como máximo
  // los caracteres permitidos
  strcpy(directorio[indice_dir].dir_nfich, nombrenuevo);

  // Si ha llegado hasta aquí es que el nombre se ha cambiado de manera satisfactoria
  return OPERACION_OK;
}

RESULTADO mostrar_contenido_fichero(const EXT_ENTRADA_DIR *directorio, const EXT_BLQ_INODOS *inodos,
                               const EXT_DATOS *memdatos, const char *nombre) {

  // Busco si el fichero existe
  int indice_dir = buscar_ficheros(directorio, nombre);

  // Si el archivo no existe devuelvo el error correspondiente
  if (indice_dir == -1) return ERROR_FICHERO_NO_ENCONTRADO;

  int num_inodo = directorio[indice_dir].dir_inodo;
  unsigned int size_fichero = inodos->blq_inodos[num_inodo].size_fichero;
  unsigned int bloques_completos = size_fichero / SIZE_BLOQUE;
  unsigned int sobrante = size_fichero % SIZE_BLOQUE;

  int bloques_concatenados = 0;

  // Reservo memoria dinámica para almacenar el contenido del fichero
  // y el carácter nulo de terminación.
  char *contenido = (char *)malloc((size_fichero + 1) * sizeof(char));

  if (contenido == NULL) {
    return ERROR_MEMORIA;
  }

  for (int i = 0; i < MAX_IDENTIFICADORES_BLOQUE; i++) {
    if (inodos->blq_inodos[num_inodo].i_nbloque[i] != NULL_BLOQUE) {
      // Si el bloque contiene información la copio al contenido
      if (bloques_completos != 0) {
        memcpy(contenido + (bloques_concatenados * SIZE_BLOQUE),
               memdatos[inodos->blq_inodos[num_inodo].i_nbloque[i] - PRIM_BLOQUE_DATOS].dato, SIZE_BLOQUE);
        bloques_completos--;
      } else {
        memcpy(contenido + (bloques_concatenados * SIZE_BLOQUE),
               memdatos[inodos->blq_inodos[num_inodo].i_nbloque[i] - PRIM_BLOQUE_DATOS].dato, sobrante);
      }

      // Sumo uno porque ya he copiado un bloque para que el siguiente
      // se copio después y no sobreescriba el bloque que se acaba de copiar
      bloques_concatenados++;
    }
  }

  // Pongo en el último byte después del contenido el caracter nulo
  contenido[size_fichero] = '\0';

  // Ahora que ya tengo todo el contenido concatenado en contenido lo imprimo por pantalla
  printf("%s\n", contenido);

  // Libero memoria
  free(contenido);

  // Si ha llegado hasta aquí es que ha salido todo bien
  return OPERACION_OK;
}

RESULTADO borrar_fichero(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos, EXT_BYTE_MAPS *ext_bytemaps,
                    EXT_SIMPLE_SUPERBLOCK *ext_superblock, const char *nombre) {
  // Compruebo que el fichero existe
  int indice_dir = buscar_ficheros(directorio, nombre);

  // Si el fichero no existe devuelvo el error correspondiente
  if (indice_dir == -1) return ERROR_FICHERO_NO_ENCONTRADO;

  unsigned short int num_inodo = directorio[indice_dir].dir_inodo;

  for (int i = 0; i < MAX_IDENTIFICADORES_BLOQUE; i++) {
    unsigned short int num_bloque = inodos->blq_inodos[num_inodo].i_nbloque[i];

    if (num_bloque != NULL_BLOQUE) {
      // Marco el bloque como libre
      ext_bytemaps->bmap_bloques[num_bloque] = 0;

      // Incremento el contador de bloques libres
      ext_superblock->s_free_blocks_count++;

      // Elimino la referencia al bloque
      inodos->blq_inodos[num_inodo].i_nbloque[i] = NULL_BLOQUE;
    }
  }

  // Marco como libre su inodo
  ext_bytemaps->bmap_inodos[num_inodo] = 0;

  // Incremento el contador de inodos libres
  ext_superblock->s_free_inodes_count++;

  // Pongo el tamaño del fichero a 0 y vaciar el nombre
  directorio[indice_dir].dir_nfich[0] = '\0';
  inodos->blq_inodos[num_inodo].size_fichero = 0;

  directorio[indice_dir].dir_inodo = NULL_INODO;

  return OPERACION_OK;
}

RESULTADO copiar_fichero(EXT_ENTRADA_DIR *directorio, EXT_BLQ_INODOS *inodos,
                    EXT_BYTE_MAPS *ext_bytemaps, EXT_SIMPLE_SUPERBLOCK *ext_superblock,
                    EXT_DATOS *memdatos, const char *nombreorigen,
                    const char *nombredestino) {

  // Compruebo que el fichero de origen existe
  int indice_dir = buscar_ficheros(directorio, nombreorigen);

  // Si el fichero no existe devuelvo el error correspondiente
  if (indice_dir == -1) return ERROR_FICHERO_NO_ENCONTRADO;

  // Compruebo que el nombre de destino no existe
  // y no es el propio directorio raíz
  if (buscar_ficheros(directorio, nombredestino) != -1) return ERROR_FICHERO_YA_EXISTE;
  if (strcmp(nombredestino, ".") == 0) return ERROR_NOMBRE_RESERVADO;

  // Para poder copiar el fichero necesito una entrada libre en el directorio,
  // un inodo libre y suficientes bloques de datos

  int indice_libre = -1;
  int inodo_libre = -1;
  unsigned int bloques_necesarios = 0;

  unsigned short int num_inodo_original = directorio[indice_dir].dir_inodo;
  unsigned int tam_fichero_original = inodos->blq_inodos[num_inodo_original].size_fichero;

  // Busco cuantos bloques de datos ocupa el fichero original
  for (int i = 0; i < MAX_IDENTIFICADORES_BLOQUE; i++) {
    if (inodos->blq_inodos[num_inodo_original].i_nbloque[i] != NULL_BLOQUE) {
      bloques_necesarios++;
    }
  }

  // Compruebo mediante el superbloque si tengo suficientes recursos libres
  if (ext_superblock->s_free_inodes_count == 0) return ERROR_SIN_INODOS;
  if (ext_superblock->s_free_blocks_count < bloques_necesarios) return ERROR_SIN_BLOQUES;

  // Busco la primera entrada libre en el directorio
  for (int i = 0; i < MAX_FICHEROS; i++) {
    if (directorio[i].dir_inodo == NULL_INODO) {
      indice_libre = i;
      break;
    }
  }

  // Si no hay ninguna entrada libre no puedo copiar el fichero
  if (indice_libre == -1) return ERROR_DIRECTORIO_LLENO;

  // Busco el primer inodo libre
  // Empiezo en el 3 porque los inodos 0, 1 y 2 están reservados
  for (int i = 3; i < MAX_INODOS; i++) {
    if (ext_bytemaps->bmap_inodos[i] == 0) {
      inodo_libre = i;
      break;
    }
  }

  if (inodo_libre == -1) return ERROR_SIN_INODOS;

  // Guardo los identificadores de los bloques libres que voy a necesitar
  unsigned short int bloques_libres[MAX_IDENTIFICADORES_BLOQUE];
  unsigned int bloques_encontrados = 0;

  // Empiezo en el primer bloque de datos
  for (int i = PRIM_BLOQUE_DATOS; i < MAX_BLOQUES_PARTICION && bloques_encontrados < bloques_necesarios; i++) {

    if (ext_bytemaps->bmap_bloques[i] == 0) {
      bloques_libres[bloques_encontrados] = i;
      bloques_encontrados++;
    }
  }

  // Ahora ya empiezo a copiar el fichero
  // Pongo en el nuevo inodo el tamaño del fichero original
  inodos->blq_inodos[inodo_libre].size_fichero = tam_fichero_original;

  // Inicializo todos los identificadores de bloque del nuevo inodo
  for (int i = 0; i < MAX_IDENTIFICADORES_BLOQUE; i++) {
    inodos->blq_inodos[inodo_libre].i_nbloque[i] = NULL_BLOQUE;
  }

  unsigned int bloques_copiados = 0;

  // Recorro los bloques del fichero original para copiar su contenido
  for (int i = 0; i < MAX_IDENTIFICADORES_BLOQUE; i++) {

    unsigned short int bloque_origen = inodos->blq_inodos[num_inodo_original].i_nbloque[i];

    if (bloque_origen != NULL_BLOQUE) {

      // Obtengo el siguiente bloque libre que había encontrado
      unsigned short int bloque_destino = bloques_libres[bloques_copiados];

      // Copio el contenido completo del bloque de origen al de destino
      memcpy(memdatos[bloque_destino - PRIM_BLOQUE_DATOS].dato,
             memdatos[bloque_origen - PRIM_BLOQUE_DATOS].dato,
             SIZE_BLOQUE);

      // Guardo el identificador del nuevo bloque en el inodo
      inodos->blq_inodos[inodo_libre].i_nbloque[bloques_copiados] = bloque_destino;

      // Marco el bloque como ocupado
      ext_bytemaps->bmap_bloques[bloque_destino] = 1;

      // Decremento el contador de bloques libres
      ext_superblock->s_free_blocks_count--;

      bloques_copiados++;
    }
  }

  // Marco el nuevo inodo como ocupado
  ext_bytemaps->bmap_inodos[inodo_libre] = 1;

  // Decremento el contador de inodos libres
  ext_superblock->s_free_inodes_count--;

  // Creo la nueva entrada en el directorio
  strcpy(directorio[indice_libre].dir_nfich, nombredestino);
  directorio[indice_libre].dir_inodo = inodo_libre;

  // Si ha llegado hasta aquí es que el fichero se ha copiado correctamente
  return OPERACION_OK;
}

bool guardar_superbloque(const EXT_SIMPLE_SUPERBLOCK *ext_superblock, FILE *fich) {
  // Compruebo que el puntero al archivo no sea nulo, en caso de serlo devuelvo false
  if (fich == NULL) return false;

  // Situo el cursor al principio del archivo (El primer bloque es el supeprbloque)
  // En caso de ocurrir un error termino devolviendo false
  if (fseek(fich, BLOQUE_SUPERBLOQUE * SIZE_BLOQUE, SEEK_SET) != 0) return false;

  // Ahora escribo desde ahí el supeprbloque que tengo guardado en memoria
  // En caso de dar error devuelvo false
  if (fwrite(ext_superblock, sizeof(*ext_superblock), 1, fich) != 1) return false;

  // Si ha llegado hasta aquí es que todo ha salido bien
  return true;
}

bool guardar_bytemaps(const EXT_BYTE_MAPS *ext_bytemaps, FILE *fich) {
  // Compruebo que el puntero al archivo no sea nulo, en caso de serlo devuelvo false
  if (fich == NULL) return false;

  // Situo el cursor al principio del segundo bloque (el de los bytemaps)
  // En caso de ocurrir un error termino devolviendo false
  if (fseek(fich, BLOQUE_BYTEMAPS * SIZE_BLOQUE, SEEK_SET) != 0) return false;

  // Ahora escribo desde ahí los bytemaps que tengo guardados en memoria
  // En caso de dar error devuelvo false
  if (fwrite(ext_bytemaps, sizeof(*ext_bytemaps), 1, fich) != 1) return false;

  // Si ha llegado hasta aquí es que todo ha salido bien
  return true;
}

bool guardar_inodos_directorio(const EXT_ENTRADA_DIR *directorio, const EXT_BLQ_INODOS *inodos, FILE *fich) {
  // Compruebo que el puntero al archivo no sea nulo, en caso de serlo devuelvo false
  if (fich == NULL) return false;

  // Situo el cursor al principio del tercer bloque (El de los inodos)
  // En caso de ocurrir un error termino devolviendo false
  if (fseek(fich, BLOQUE_INODOS * SIZE_BLOQUE, SEEK_SET) != 0) return false;

  // Ahora escribo desde ahí los inodos que tengo guardados en memoria
  // En caso de dar error devuelvo false
  if (fwrite(inodos, sizeof(*inodos), 1, fich) != 1) return false;

  // Una vez copiado el bloque para los inodos paso con el directorio
  // Situo el cursor al prinicpio del cuarto bloque (El del directorio)
  // Y lo mismo si da error termino con false
  if (fseek(fich, BLOQUE_DIRECTORIO * SIZE_BLOQUE, SEEK_SET) != 0) return false;

  // Escribo todas las entradas del directorio que tengo guardadas en memoria
  // Si hay error termino con false
  if (fwrite(directorio, sizeof(*directorio), MAX_FICHEROS, fich) != MAX_FICHEROS) return false;

  // Si ha llegado hasta aquí es que todo ha salido bien
  return true;
}

bool guardar_datos(const EXT_DATOS *memdatos, FILE *fich) {
  // Compruebo que el puntero al archivo no sea nulo, en caso de serlo devuelvo false
  if (fich == NULL) return false;

  // Situo el cursor al principio del quinto bloque (El de los datos)
  // En caso de ocurrir un error termino devolviendo false
  if (fseek(fich, PRIM_BLOQUE_DATOS * SIZE_BLOQUE, SEEK_SET) != 0) return false;

  // Ahora escribo desde ahí los bloque de datos que tengo guardados en memoria
  // En caso de dar error devuelvo false
  if (fwrite(memdatos, sizeof(*memdatos), MAX_BLOQUES_DATOS, fich) != MAX_BLOQUES_DATOS) return false;

  // Si ha llegado hasta aquí es que todo ha salido bien
  return true;
}

void mostrar_error(RESULTADO resultado, const char *nombreorigen, const char *nombredestino) {
  switch (resultado) {
    case OPERACION_OK:
      break;

    case ERROR_FICHERO_NO_ENCONTRADO:
      fprintf(stderr, "ERROR: Fichero %s no encontrado\n", nombreorigen);
      break;

    case ERROR_FICHERO_YA_EXISTE:
      fprintf(stderr, "ERROR: El fichero %s ya existe\n", nombredestino);
      break;

    case ERROR_NOMBRE_RESERVADO:
      fprintf(stderr, "ERROR: El nombre '.' está reservado\n");
      break;

    case ERROR_MEMORIA:
      fprintf(stderr, "ERROR: No se ha podido reservar memoria\n");
      break;

    case ERROR_SIN_INODOS:
      fprintf(stderr, "ERROR: No hay inodos libres\n");
      break;

    case ERROR_SIN_BLOQUES:
      fprintf(stderr, "ERROR: No hay suficientes bloques libres\n");
      break;

    case ERROR_DIRECTORIO_LLENO:
      fprintf(stderr, "ERROR: No hay entradas libres en el directorio\n");
      break;
  }
}

void limpiar_pantalla(void) {
  // Limpio la pantalla mediante una secuencia de escape ANSI
  printf("\033[2J");

  // Sitúo el cursor en la esquina superior izquierda
  printf("\033[H");

  // Vacío el búfer de salida
  fflush(stdout);
}

void mostrar_bienvenida(void) {
  // Activo negrita y amarillo brillante para el logotipo
  printf("\x1b[1;93m"
         "  __  __ _                _____ ____  \n"
         " |  \\/  (_) ___ _ __ ___ |  ___/ ___| \n"
         " | |\\/| | |/ __| '__/ _ \\| |_  \\___ \\ \n"
         " | |  | | | (__| | | (_) |  _|  ___) |\n"
         " |_|  |_|_|\\___|_|  \\___/|_|   |____/ "
         "\x1b[0m\n\n");
}
