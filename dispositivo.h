#ifndef DISPOSITIVO_H
#define DISPOSITIVO_H

#include <stdbool.h>  // bool
#include <stddef.h>   // size_t (se precisar em outros .c)

#ifdef __cplusplus
extern "C" {
#endif

typedef enum { ROUTER, SWITCH, HOST } DeviceType;

/* Lista de adjacência: ligações para outros dispositivos */
typedef struct Connection {
    int target_id;
    struct Connection* next;
} Connection;

/* Nó da lista de dispositivos */
typedef struct Device {
    int id;
    char* name;             /* alocada dinamicamente */
    DeviceType type;
    bool active;
    Connection* adj_list;   /* lista de conexões (pode ser NULL) */
    struct Device* next;    /* para lista encadeada de dispositivos */
} Device;

/* Cria um dispositivo (copia 'name') */
Device* createDevice(int id, const char* name, DeviceType type, bool active);

/* Insere no início de uma lista de dispositivos; retorna true se OK */
bool insertDevice(Device** head, Device* newDevice);

/* Validação básica de campos (id >= 0, name != NULL etc.) */
bool validateDevice(const Device* dev);

/* Libera somente um dispositivo (inclui adj_list e name) */
void freeDevice(Device* dev);

/* Libera a lista inteira de dispositivos */
void freeDevices(Device* head);

#ifdef __cplusplus
}
#endif

#endif /* DISPOSITIVO_H */

