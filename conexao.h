#ifndef CONEXAO_H
#define CONEXAO_H

#include <stdbool.h>
#include "dispositivo.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Cria ligação bidirecional entre id1 e id2 (se ambos existirem e estiverem ativos) */
void addConnection(Device** head, int id1, int id2);

/* Remove a ligação bidirecional entre id1 e id2 (se existir) */
void removeConnection(Device** head, int id1, int id2);

/* Imprime a rede (cada dispositivo e seus vizinhos) */
void printNetwork(Device* head);

/* Verifica se há caminho (via nós ativos) do 'start' até 'target_id'.
   O parâmetro 'visited' pode ser NULL; se for fornecido, será ignorado com segurança.
   'devices_head' é a cabeça da lista para mapear ids durante a busca. */
bool hasPath(Device* start, int target_id, bool* visited, Device** devices_head);

#ifdef __cplusplus
}
#endif

#endif /* CONEXAO_H */

