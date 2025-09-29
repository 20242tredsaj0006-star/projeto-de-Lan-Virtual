#ifndef UTILS_H
#define UTILS_H

#include "dispositivo.h"
#include <stdio.h>

#ifdef __cplusplus
extern "C" {
#endif

void generateStats(Device* head);
int  getDegree(const Device* dev);

/* printf-like: escreve em stdout e, se log_file != NULL, também no arquivo */
void logMessage(FILE* log_file, const char* format, ...);

/* Formato texto (humano-legível):
   Linhas começando com:
   D;id;type;active;name
   E;id1;id2            (arestas não direcionadas; gravadas 1 vez por par)
*/
void saveTopologyText(Device* head, const char* filename);
void loadTopologyText(Device** head, const char* filename);

/* Formato binário (v1):
   magic: "TLG1"
   u32: num_devices
   Para cada device:
     i32 id, i32 type, i32 active(0/1), u32 name_len, bytes do nome (sem '\0')
   u32: num_edges
   Para cada aresta: i32 id1, i32 id2   (não direcionadas; 1 por par)
*/
void saveTopologyBinary(Device* head, const char* filename);
void loadTopologyBinary(Device** head, const char* filename);

#ifdef __cplusplus
}
#endif

#endif /* UTILS_H */

