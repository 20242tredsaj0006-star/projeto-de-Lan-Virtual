#include "conexao.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* --------- Helpers internos --------- */

static Device* findById(Device* head, int id) {
    for (Device* it = head; it; it = it->next) {
        if (it->id == id) return it;
    }
    return NULL;
}

static int countDevices(Device* head) {
    int n = 0;
    for (Device* it = head; it; it = it->next) n++;
    return n;
}

static int indexOf(Device** vec, int n, int id) {
    for (int i = 0; i < n; i++) if (vec[i]->id == id) return i;
    return -1;
}

static void fillVector(Device* head, Device** vec, int n) {
    int i = 0;
    for (Device* it = head; it && i < n; it = it->next) vec[i++] = it;
}

static int hasNeighbor(Connection* adj, int target_id) {
    for (const Connection* c = adj; c; c = c->next) {
        if (c->target_id == target_id) return 1;
    }
    return 0;
}

static void pushNeighbor(Device* d, int target_id) {
    Connection* c = (Connection*)malloc(sizeof(Connection));
    if (!c) return;
    c->target_id = target_id;
    c->next = d->adj_list;
    d->adj_list = c;
}

static void removeNeighbor(Device* d, int target_id) {
    Connection** pp = &d->adj_list;
    while (*pp) {
        if ((*pp)->target_id == target_id) {
            Connection* del = *pp;
            *pp = del->next;
            free(del);
            return;
        }
        pp = &((*pp)->next);
    }
}

/* --------- API --------- */

void addConnection(Device** headPtr, int id1, int id2) {
    if (!headPtr || id1 == id2) return;
    Device* head = *headPtr;

    Device* a = findById(head, id1);
    Device* b = findById(head, id2);
    if (!a || !b) return;           /* ids inexistentes */
    if (!a->active || !b->active) return; /* só liga ativos (ajuste se quiser) */

    /* Evitar duplicatas */
    if (!hasNeighbor(a->adj_list, id2)) pushNeighbor(a, id2);
    if (!hasNeighbor(b->adj_list, id1)) pushNeighbor(b, id1);
}

void removeConnection(Device** headPtr, int id1, int id2) {
    if (!headPtr || id1 == id2) return;
    Device* head = *headPtr;

    Device* a = findById(head, id1);
    Device* b = findById(head, id2);
    if (!a || !b) return;

    removeNeighbor(a, id2);
    removeNeighbor(b, id1);
}

void printNetwork(Device* head) {
    for (Device* d = head; d; d = d->next) {
        printf("[%d] %s (%s, %s): ",
               d->id,
               d->name ? d->name : "(sem nome)",
               d->type == ROUTER ? "ROUTER" :
               d->type == SWITCH ? "SWITCH" : "HOST",
               d->active ? "ativo" : "inativo");
        int first = 1;
        for (Connection* c = d->adj_list; c; c = c->next) {
            if (!first) printf(", ");
            printf("%d", c->target_id);
            first = 0;
        }
        if (first) printf("(sem vizinhos)");
        putchar('\n');
    }
}

/* Busca por BFS passando apenas por nós ativos.
   Nota: o parâmetro 'visited' não é necessário; mantemos na assinatura por compatibilidade. */
bool hasPath(Device* start, int target_id, bool* visited /*unused*/, Device** devices_head) {
    (void)visited; /* compatibilidade */
    if (!start || !devices_head || !*devices_head) return false;
    if (!start->active) return false;
    if (start->id == target_id) return true;

    Device* head = *devices_head;
    int n = countDevices(head);
    if (n == 0) return false;

    Device** nodes = (Device**)malloc(sizeof(Device*) * n);
    int* seen = (int*)calloc(n, sizeof(int));
    int* queue = (int*)malloc(sizeof(int) * n);
    if (!nodes || !seen || !queue) {
        free(nodes); free(seen); free(queue);
        return false;
    }
    fillVector(head, nodes, n);

    int s = indexOf(nodes, n, start->id);
    int targetIdx = indexOf(nodes, n, target_id);
    if (s == -1 || targetIdx == -1) {
        free(nodes); free(seen); free(queue);
        return false;
    }

    int qh = 0, qt = 0;
    seen[s] = 1;
    queue[qt++] = s;

    while (qh < qt) {
        int u = queue[qh++];
        if (u == targetIdx) { free(nodes); free(seen); free(queue); return true; }
        if (!nodes[u]->active) continue;

        for (Connection* c = nodes[u]->adj_list; c; c = c->next) {
            int v = indexOf(nodes, n, c->target_id);
            if (v == -1) continue;
            if (!nodes[v]->active) continue;
            if (seen[v]) continue;
            seen[v] = 1;
            queue[qt++] = v;
        }
    }

    free(nodes); free(seen); free(queue);
    return false;
}
