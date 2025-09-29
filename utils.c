#include "utils.h"
#include "conexao.h"       /* addConnection */
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <stdint.h>

/* ------------- Helpers internos ------------- */

static Device* findById(Device* head, int id) {
    for (Device* it = head; it; it = it->next) if (it->id == id) return it;
    return NULL;
}

static int countDevices(Device* head) {
    int n = 0; for (Device* it = head; it; it = it->next) n++; return n;
}

/* Evita contar aresta duas vezes: só considera (u,v) com u.id < v.id */
static int isNeighbor(Connection* adj, int target_id) {
    for (Connection* c = adj; c; c = c->next) if (c->target_id == target_id) return 1;
    return 0;
}

/* ------------- API ------------- */

int getDegree(const Device* dev) {
    int d = 0;
    for (const Connection* c = dev ? dev->adj_list : NULL; c; c = c->next) d++;
    return d;
}

void generateStats(Device* head) {
    int n = 0, n_active = 0;
    int deg_min = 0, deg_max = 0;
    long long deg_sum = 0;
    long long edges_twice = 0; /* soma dos graus */

    for (Device* it = head; it; it = it->next) {
        n++;
        if (it->active) n_active++;
        int d = getDegree(it);
        if (n == 1) { deg_min = deg_max = d; }
        else {
            if (d < deg_min) deg_min = d;
            if (d > deg_max) deg_max = d;
        }
        deg_sum += d;
        edges_twice += d;
    }

    long long edges = edges_twice / 2; /* não direcionado */
    double deg_avg = (n > 0) ? (double)deg_sum / (double)n : 0.0;

    printf("=== Estatísticas da Topologia ===\n");
    printf("Nós total      : %d\n", n);
    printf("Nós ativos     : %d\n", n_active);
    printf("Arestas (est.) : %lld\n", edges);
    printf("Grau médio     : %.2f\n", deg_avg);
    if (n > 0) {
        printf("Grau mínimo    : %d\n", deg_min);
        printf("Grau máximo    : %d\n", deg_max);
    }
}

void logMessage(FILE* log_file, const char* format, ...) {
    va_list ap;
    va_start(ap, format);
    /* imprime no stdout */
    vprintf(format, ap);
    printf("\n");
    va_end(ap);

    if (log_file) {
        va_start(ap, format);
        vfprintf(log_file, format, ap);
        fputc('\n', log_file);
        fflush(log_file);
        va_end(ap);
    }
}

/* ---------- Persistência em TEXTO ---------- */

void saveTopologyText(Device* head, const char* filename) {
    FILE* f = fopen(filename, "w");
    if (!f) {
        fprintf(stderr, "Erro: não foi possível abrir '%s' para escrita.\n", filename);
        return;
    }

    /* Dispositivos */
    for (Device* d = head; d; d = d->next) {
        /* name pode conter ';'? Mantemos simples: se tiver ';', substitui por ',' na escrita */
        const char* name = d->name ? d->name : "";
        char* tmp = NULL;
        if (strchr(name, ';')) {
            tmp = strdup(name);
            if (tmp) {
                for (char* p = tmp; *p; ++p) if (*p == ';') *p = ',';
                name = tmp;
            }
        }
        fprintf(f, "D;%d;%d;%d;%s\n", d->id, (int)d->type, d->active ? 1 : 0, name);
        free(tmp);
    }

    /* Arestas (somente uma vez por par) */
    for (Device* u = head; u; u = u->next) {
        for (Connection* c = u->adj_list; c; c = c->next) {
            if (u->id < c->target_id) {
                fprintf(f, "E;%d;%d\n", u->id, c->target_id);
            }
        }
    }

    fclose(f);
}

void loadTopologyText(Device** headPtr, const char* filename) {
    if (!headPtr) return;
    /* Limpa a lista atual? Nesta implementação, vamos ACRESCENTAR ao que já existe. */

    FILE* f = fopen(filename, "r");
    if (!f) {
        fprintf(stderr, "Erro: não foi possível abrir '%s' para leitura.\n", filename);
        return;
    }

    /* Guardar arestas para criar depois dos dispositivos */
    typedef struct { int a, b; } Edge;
    size_t cap = 64, len = 0;
    Edge* edges = (Edge*)malloc(cap * sizeof(Edge));

    char line[2048];
    while (fgets(line, sizeof(line), f)) {
        if (line[0] == '#' || line[0] == '\n' || line[0] == '\r') continue;

        if (line[0] == 'D' && line[1] == ';') {
            /* D;id;type;active;name */
            char* save = NULL;
            char* tok = strtok_r(line, ";\r\n", &save); /* "D" */
            tok = strtok_r(NULL, ";\r\n", &save); if (!tok) continue;
            int id = atoi(tok);
            tok = strtok_r(NULL, ";\r\n", &save); if (!tok) continue;
            int type = atoi(tok);
            tok = strtok_r(NULL, ";\r\n", &save); if (!tok) continue;
            int active = atoi(tok);
            tok = strtok_r(NULL, "\r\n", &save); /* resto da linha é o nome (sem ;) */
            const char* name = tok ? tok : "";

            if (!findById(*headPtr, id)) {
                Device* d = createDevice(id, name, (DeviceType)type, active != 0);
                if (d) insertDevice(headPtr, d);
            }
        } else if (line[0] == 'E' && line[1] == ';') {
            /* E;id1;id2 */
            char* save = NULL;
            strtok_r(line, ";\r\n", &save); /* "E" */
            char* t1 = strtok_r(NULL, ";\r\n", &save);
            char* t2 = strtok_r(NULL, ";\r\n", &save);
            if (!t1 || !t2) continue;
            int a = atoi(t1), b = atoi(t2);
            if (a != b) {
                if (len == cap) {
                    cap *= 2;
                    edges = (Edge*)realloc(edges, cap * sizeof(Edge));
                }
                edges[len++] = (Edge){a, b};
            }
        }
    }
    fclose(f);

    /* Criar arestas (evita duplicatas porque addConnection checa) */
    for (size_t i = 0; i < len; ++i) {
        addConnection(headPtr, edges[i].a, edges[i].b);
    }
    free(edges);
}

/* ---------- Persistência em BINÁRIO ---------- */

void saveTopologyBinary(Device* head, const char* filename) {
    FILE* f = fopen(filename, "wb");
    if (!f) {
        fprintf(stderr, "Erro: não foi possível abrir '%s' para escrita binária.\n", filename);
        return;
    }

    /* magic */
    const char magic[4] = {'T','L','G','1'};
    fwrite(magic, 1, 4, f);

    /* Dispositivos */
    uint32_t n = (uint32_t)countDevices(head);
    fwrite(&n, sizeof(uint32_t), 1, f);

    for (Device* d = head; d; d = d->next) {
        int32_t id = (int32_t)d->id;
        int32_t type = (int32_t)d->type;
        int32_t active = d->active ? 1 : 0;
        const char* name = d->name ? d->name : "";
        uint32_t name_len = (uint32_t)strlen(name);

        fwrite(&id, sizeof(int32_t), 1, f);
        fwrite(&type, sizeof(int32_t), 1, f);
        fwrite(&active, sizeof(int32_t), 1, f);
        fwrite(&name_len, sizeof(uint32_t), 1, f);
        if (name_len) fwrite(name, 1, name_len, f);
    }

    /* Arestas: calcular únicas (u.id < v.id) */
    /* Para não gastar RAM, vamos apenas varrer e contar/gravar em duas passadas. */
    /* 1) contar */
    uint32_t m = 0;
    for (Device* u = head; u; u = u->next)
        for (Connection* c = u->adj_list; c; c = c->next)
            if (u->id < c->target_id) m++;

    fwrite(&m, sizeof(uint32_t), 1, f);

    /* 2) gravar */
    for (Device* u = head; u; u = u->next) {
        for (Connection* c = u->adj_list; c; c = c->next) {
            if (u->id < c->target_id) {
                int32_t a = (int32_t)u->id;
                int32_t b = (int32_t)c->target_id;
                fwrite(&a, sizeof(int32_t), 1, f);
                fwrite(&b, sizeof(int32_t), 1, f);
            }
        }
    }

    fclose(f);
}

void loadTopologyBinary(Device** headPtr, const char* filename) {
    if (!headPtr) return;

    FILE* f = fopen(filename, "rb");
    if (!f) {
        fprintf(stderr, "Erro: não foi possível abrir '%s' para leitura binária.\n", filename);
        return;
    }

    char magic[4];
    if (fread(magic, 1, 4, f) != 4 || memcmp(magic, "TLG1", 4) != 0) {
        fprintf(stderr, "Erro: arquivo '%s' não possui cabeçalho TLG1.\n", filename);
        fclose(f); return;
    }

    uint32_t n = 0;
    if (fread(&n, sizeof(uint32_t), 1, f) != 1) { fclose(f); return; }

    /* Carregar dispositivos */
    for (uint32_t i = 0; i < n; ++i) {
        int32_t id, type, active;
        uint32_t name_len;
        if (fread(&id, sizeof(int32_t), 1, f) != 1) break;
        if (fread(&type, sizeof(int32_t), 1, f) != 1) break;
        if (fread(&active, sizeof(int32_t), 1, f) != 1) break;
        if (fread(&name_len, sizeof(uint32_t), 1, f) != 1) break;

        char* name = NULL;
        if (name_len > 0) {
            name = (char*)malloc(name_len + 1);
            if (!name) { fclose(f); return; }
            if (fread(name, 1, name_len, f) != name_len) { free(name); fclose(f); return; }
            name[name_len] = '\0';
        } else {
            name = strdup("");
        }

        if (!findById(*headPtr, id)) {
            Device* d = createDevice((int)id, name, (DeviceType)type, active != 0);
            if (d) insertDevice(headPtr, d);
        }
        free(name);
    }

    /* Carregar arestas */
    uint32_t m = 0;
    if (fread(&m, sizeof(uint32_t), 1, f) != 1) { fclose(f); return; }
    for (uint32_t i = 0; i < m; ++i) {
        int32_t a, b;
        if (fread(&a, sizeof(int32_t), 1, f) != 1) break;
        if (fread(&b, sizeof(int32_t), 1, f) != 1) break;
        if (a != b) addConnection(headPtr, (int)a, (int)b);
    }

    fclose(f);
}
