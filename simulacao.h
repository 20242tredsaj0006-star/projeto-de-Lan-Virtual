#ifndef SIMULACAO_H
#define SIMULACAO_H

#include "dispositivo.h"
#include <stdio.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Encontra um caminho de src_id até dest_id (apenas por dispositivos ativos)
   e escreve logs em log_file (se não for NULL). */
void findPathAndSimulate(Device** head, int src_id, int dest_id, FILE* log_file);

/* Marca o dispositivo com 'id' como inativo (active=false). */
void setDeviceInactive(Device** head, int id);

#ifdef __cplusplus
}
#endif

#endif /* SIMULACAO_H */
