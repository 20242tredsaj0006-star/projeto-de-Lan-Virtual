#include "simulacao.h"
#include <stdlib.h>
#include <string.h>

/* ---------- Helpers internos ---------- */

/* Conta quantos nós há na lista de dispositivos */
static int countDevices(Device* head) {
    int n = 0;
    for (Device* it = head; it; it = it->next) n++;
    return n;
}

/* Preenche um vetor com ponteiros para os dispositivos para indexá-los */
static void fillVector(Device* head, Device** vec, int n) {
    int i = 0;
    for (Device* it = head; it && i < n; it = it->next) vec[i++] = it;
}

/* Busca índice no vetor por id (retorna -1 se não achar) */
static int indexOf(Device** vec, int n, int id) {
    for (int i = 0; i < n; i++) {
        if (vec[i]->id == id) return i;
    }
    return -1;
}

/* Imprime (e loga) uma linha */
static void logline(FILE* f, const char* s) {
    fputs(s, stdout);
    fputc('\n', stdout);
    if (f) {
        fputs(s, f);
        fputc('\n', f);
        fflush(f);
    }
}

/* Reconstrói e imprime/loga o caminho usando o vetor parent (índices) */
static void printPath(Device** vec, int* parent, int srcIdx, int destIdx, FILE* log_file) {
    /* Reconstruir ao contrário */
    int pathCap = 64, pathLen = 0;
    int* path = (int*)malloc(sizeof(int) * pathCap);
    int cur = destIdx;
    while (cur != -1) {
        if (pathLen == pathCap) {
            pathCap *= 2;
            path = (int*)realloc(path, sizeof(int) * pathCap);
        }
        path[pathLen++] = cur;
        cur = parent[cur];
    }

    /* Imprimir do src para o dest */
    char buf[256];
    logline(log_file, "Caminho encontrado:");
    for (int i = pathLen - 1; i >= 0; --i) {
        Device* d = vec[path[i]];
        snprintf(buf, sizeof(buf), "  [%d] %s (%s, %s)",
                 d->id,
                 d->name ? d->name : "(sem nome)",
                 (d->type == ROUTER ? "ROUTER" :
                  d->type == SWITCH ? "SWITCH" : "HOST"),
                 d->active ? "ativo" : "inativo");
        logline(log_file, buf);
        if (i > 0) logline(log_file, "   |");
    }

    free(path);
}

/* ---------- API pedida ---------- */

void findPathAndSimulate(Device** headPtr, int src_id, int dest_id, FILE* log_file) {
    Device* head = headPtr ? *headPtr : NULL;

    char buf[256];

    if (!head) {
        logline(log_file, "Erro: lista de dispositivos vazia.");
        return;
    }
    if (src_id == dest_id) {
        snprintf(buf, sizeof(buf), "Origem e destino são o mesmo ID: %d.", src_id);
        logline(log_file, buf);
        /* ainda assim checar se existe e está ativo */
    }

    int n = countDevices(head);
    if (n == 0) {
        logline(log_file, "Erro: nenhum dispositivo na lista.");
        return;
    }

    /* Vetor indexador de nós */
    Device** nodes = (Device**)malloc(sizeof(Device*) * n);
    fillVector(head, nodes, n);

    int srcIdx = indexOf(nodes, n, src_id);
    int dstIdx = indexOf(nodes, n, dest_id);

    if (srcIdx == -1 || dstIdx == -1) {
        snprintf(buf, sizeof(buf), "Erro: %s não encontrado.",
                 srcIdx == -1 ? "origem" : "destino");
        logline(log_file, buf);
        free(nodes);
        return;
    }

    if (!nodes[srcIdx]->active) {
        snprintf(buf, sizeof(buf), "Erro: origem [%d] está inativa.", src_id);
        logline(log_file, buf);
        free(nodes);
        return;
    }
    if (!nodes[dstIdx]->active) {
        snprintf(buf, sizeof(buf), "Aviso: destino [%d] está inativo (tentando assim mesmo).", dest_id);
        logline(log_file, buf);
        /* ainda tentaremos alcançá-lo; você pode bloquear se preferir */
    }

    /* BFS apenas por nós ativos */
    int* visited = (int*)calloc(n, sizeof(int));
    int* parent  = (int*)malloc(sizeof(int) * n);
    for (int i = 0; i < n; i++) parent[i] = -1;

    int* queue = (int*)malloc(sizeof(int) * n);
    int qh = 0, qt = 0;

    visited[srcIdx] = 1;
    queue[qt++] = srcIdx;

    int found = 0;

    while (qh < qt) {
        int u = queue[qh++];
        Device* du = nodes[u];

        if (u == dstIdx) { found = 1; break; }

        for (Connection* c = du->adj_list; c; c = c->next) {
            int v = indexOf(nodes, n, c->target_id);
            if (v == -1) continue;                /* destino não está na lista */
            if (!nodes[v]->active) continue;      /* ignorar inativos */
            if (visited[v]) continue;

            visited[v] = 1;
            parent[v]  = u;
            queue[qt++] = v;
        }
    }

    if (!found) {
        snprintf(buf, sizeof(buf),
                 "Nenhum caminho ativo de %d para %d foi encontrado.", src_id, dest_id);
        logline(log_file, buf);
    } else {
        printPath(nodes, parent, srcIdx, dstIdx, log_file);
        logline(log_file, "Simulação: transmissão pacote -> OK.");
    }

    free(queue);
    free(parent);
    free(visited);
    free(nodes);
}

void setDeviceInactive(Device** headPtr, int id) {
    Device* head = headPtr ? *headPtr : NULL;
    for (Device* it = head; it; it = it->next) {
        if (it->id == id) {
            it->active = false;
            return;
        }
    }
}
