#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include "simulacao.h"
#include "dispositivo.h"
#include "conexao.h"
#include "utils.h"

#define FILE_LOG_TXT     "log.txt"
#define FILE_TOPO_TXT    "topology.txt"
#define FILE_TOPO_BIN    "topology.bin"
#define NAME_MAX_LEN     128

/* ---------- Helpers de entrada ---------- */

/* consome resto da linha do stdin */
static void drainLine(void) {
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF) { /* nada */ }
}

/* lê uma linha (sem \n final). Retorna 1 se ok, 0 se erro/EOF */
static int readLine(char *buf, size_t cap) {
    if (!fgets(buf, (int)cap, stdin)) return 0;
    size_t n = strlen(buf);
    if (n && buf[n-1] == '\n') buf[n-1] = '\0';
    return 1;
}

/* lê int com prompt; retorna 1 se OK, 0 se inválido/EOF */
static int readInt(const char *prompt, int *out) {
    char line[64];
    printf("%s", prompt);
    if (!readLine(line, sizeof(line))) return 0;

    char *end = NULL;
    long v = strtol(line, &end, 10);
    if (end == line || *end != '\0') return 0;          /* não numérico */
    if (v < INT_MIN || v > INT_MAX) return 0;           /* fora do int */
    *out = (int)v;
    return 1;
}

/* lê string (com espaços), obrigatório não-vazia */
static int readName(const char *prompt, char *dst, size_t cap) {
    printf("%s", prompt);
    if (!readLine(dst, cap)) return 0;
    /* trim simples à esquerda/direita */
    char *s = dst;
    while (isspace((unsigned char)*s)) s++;
    size_t n = strlen(s);
    while (n && isspace((unsigned char)s[n-1])) s[--n] = '\0';
    if (s != dst) memmove(dst, s, n + 1);
    return dst[0] != '\0';
}

/* valida DeviceType [0..2] */
static int readDeviceType(DeviceType *out) {
    int t;
    if (!readInt("Tipo (0=ROUTER, 1=SWITCH, 2=HOST): ", &t)) return 0;
    if (t < ROUTER || t > HOST) return 0;
    *out = (DeviceType)t;
    return 1;
}

/* lê bool 0/1 */
static int readBool(const char *prompt, int *out01) {
    int v;
    if (!readInt(prompt, &v)) return 0;
    if (v != 0 && v != 1) return 0;
    *out01 = v;
    return 1;
}

/* ---------- Programa ---------- */

int main(void) {
    Device* head = NULL;

    FILE* log_file = fopen(FILE_LOG_TXT, "a");
    if (!log_file) {
        fprintf(stderr, "Falha ao abrir %s\n", FILE_LOG_TXT);
        drainLine();
        return 1;
    }
    logMessage(log_file, "Sistema LAN Virtual iniciado.");

    int choice = -1;
    do {
        printf("\n=== Menu LAN Virtual ===\n");
        printf("1. Cadastrar Dispositivo\n");
        printf("2. Adicionar Conexao\n");
        printf("3. Simular Trafego (Pacote entre Hosts)\n");
        printf("4. Marcar Dispositivo como Inativo\n");
        printf("5. Gerar Relatorios Estatisticos\n");
        printf("6. Salvar Topologia (Texto)\n");
        printf("7. Carregar Topologia (Texto)\n");
        printf("8. Salvar Topologia (Binario)\n");
        printf("9. Carregar Topologia (Binario)\n");
        printf("10. Exibir Rede\n");
        printf("0. Sair\n");

        if (!readInt("Escolha: ", &choice)) {
            printf("Entrada invalida. Tente novamente.\n");
            continue;
        }

        switch (choice) {
            case 1: { /* Cadastrar Dispositivo */
                int id, active01;
                DeviceType type;
                char name[NAME_MAX_LEN];

                if (!readInt("ID (>0): ", &id) || id <= 0) {
                    printf("ID invalido.\n");
                    break;
                }
                if (!readName("Nome: ", name, sizeof(name))) {
                    printf("Nome invalido.\n");
                    break;
                }
                if (!readDeviceType(&type)) {
                    printf("Tipo invalido.\n");
                    break;
                }
                if (!readBool("Ativo (1=Sim, 0=Nao): ", &active01)) {
                    printf("Valor invalido para ativo.\n");
                    break;
                }

                Device* dev = createDevice(id, name, type, active01 != 0);
                if (!dev) {
                    printf("Falha: sem memoria ao criar dispositivo.\n");
                    break;
                }
                if (!validateDevice(dev)) {
                    printf("Dispositivo invalido.\n");
                    freeDevice(dev);
                    break;
                }
                if (!insertDevice(&head, dev)) {
                    printf("Falha no cadastro (ID duplicado?).\n");
                    freeDevice(dev);
                    break;
                }

                printf("Dispositivo cadastrado.\n");
                logMessage(log_file, "Dispositivo cadastrado: ID %d, nome '%s'", id, name);
                break;
            }

            case 2: { /* Adicionar Conexao */
                int id1, id2;
                if (!readInt("ID1: ", &id1) || !readInt("ID2: ", &id2)) {
                    printf("IDs invalidos.\n"); break;
                }
                addConnection(&head, id1, id2);
                printf("Conexao processada.\n");
                logMessage(log_file, "Conexao adicionada: %d - %d", id1, id2);
                break;
            }

            case 3: { /* Simular Tráfego */
                int src, dest;
                if (!readInt("ID Host Origem: ", &src) ||
                    !readInt("ID Host Destino: ", &dest)) {
                    printf("IDs invalidos.\n"); break;
                }
                findPathAndSimulate(&head, src, dest, log_file);
                break;
            }

            case 4: { /* Inativar Dispositivo */
                int id;
                if (!readInt("ID para inativar: ", &id)) {
                    printf("ID invalido.\n"); break;
                }
                setDeviceInactive(&head, id);
                printf("Dispositivo %d marcado como inativo.\n", id);
                logMessage(log_file, "Dispositivo inativado: %d", id);
                break;
            }

            case 5: /* Estatísticas */
                generateStats(head);
                break;

            case 6: /* Salvar TXT */
                saveTopologyText(head, FILE_TOPO_TXT);
                printf("Salvo em %s\n", FILE_TOPO_TXT);
                break;

            case 7: /* Carregar TXT */
                loadTopologyText(&head, FILE_TOPO_TXT);
                printf("Carregado de %s\n", FILE_TOPO_TXT);
                break;

            case 8: /* Salvar BIN */
                saveTopologyBinary(head, FILE_TOPO_BIN);
                printf("Salvo em %s\n", FILE_TOPO_BIN);
                break;

            case 9: /* Carregar BIN */
                loadTopologyBinary(&head, FILE_TOPO_BIN);
                printf("Carregado de %s\n", FILE_TOPO_BIN);
                break;

            case 10: /* Exibir Rede */
                printNetwork(head);
                break;

            case 0:
                printf("Saindo...\n");
                break;

            default:
                printf("Opcao invalida.\n");
        }
    } while (choice != 0);

    freeDevices(head);
    logMessage(log_file, "Encerrando sistema.");
    fclose(log_file);

    /* Também informa no stdout, sem log. */
    logMessage(NULL, "Sistema encerrado.");
    return 0;
}
