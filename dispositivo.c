#include "dispositivo.h"
#include <stdlib.h>
#include <string.h>

/* strdup não é padrão C11 em todos os compiladores: implemento um clone seguro */
static char* dupstr(const char* s) {
    if (!s) return NULL;
    size_t n = strlen(s) + 1;
    char* p = (char*)malloc(n);
    if (p) memcpy(p, s, n);
    return p;
}

/* Libera toda a lista de conexões de um dispositivo */
static void freeConnections(Connection* c) {
    while (c) {
        Connection* nxt = c->next;
        free(c);
        c = nxt;
    }
}

Device* createDevice(int id, const char* name, DeviceType type, bool active) {
    Device* dev = (Device*)malloc(sizeof(Device));
    if (!dev) return NULL;

    dev->id = id;
    dev->name = dupstr(name);
    dev->type = type;
    dev->active = active;
    dev->adj_list = NULL;
    dev->next = NULL;

    if (!dev->name) { /* falhou copiar o nome */
        free(dev);
        return NULL;
    }
    return dev;
}

bool insertDevice(Device** head, Device* newDevice) {
    if (!head || !newDevice) return false;
    /* Evitar IDs duplicados (opcional) */
    for (Device* it = *head; it; it = it->next) {
        if (it->id == newDevice->id) return false;
    }
    newDevice->next = *head;
    *head = newDevice;
    return true;
}

bool validateDevice(const Device* dev) {
    if (!dev) return false;
    if (dev->id < 0) return false;
    if (!dev->name || dev->name[0] == '\0') return false;
    if (dev->type < ROUTER || dev->type > HOST) return false;
    return true;
}

void freeDevice(Device* dev) {
    if (!dev) return;
    freeConnections(dev->adj_list);
    free(dev->name);
    free(dev);
}

void freeDevices(Device* head) {
    while (head) {
        Device* nxt = head->next;
        freeDevice(head);
        head = nxt;
    }
}

