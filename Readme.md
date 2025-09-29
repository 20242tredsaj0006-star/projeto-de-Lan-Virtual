
# Sistema de Gerenciamento de Simulação de Rede Local (LAN Virtual)

## Descrição
Este projeto implementa, em linguagem C, um **sistema de simulação de LAN Virtual**, permitindo o cadastro de dispositivos, gerenciamento de conexões, simulação de tráfego, relatórios estatísticos, persistência em arquivo e tratamento de falhas. O código é totalmente modularizado em múltiplos arquivos `.c` e `.h`, seguindo boas práticas de programação.

## Objetivos do Projeto
- Exercitar **modularização** em múltiplos arquivos.
- Utilizar **listas encadeadas** e **listas de adjacência**.
- Implementar **busca recursiva** para conectividade.
- Explorar **ponteiros e aritmética de ponteiros**.
- Usar **alocação dinâmica de memória** (`malloc`, `realloc`, `free`).
- Realizar **persistência em arquivo** (texto/binário).
- Tratar **falhas de dispositivos** e registrar **logs de eventos**.
- Gerar **estatísticas e relatórios**.

## Compilação
O projeto utiliza **Makefile** para facilitar a compilação:
```bash
make
```
Isso irá gerar o executável `lan_virtual`.

Para limpar os arquivos objeto e o binário:
```bash
make clean
```

## Execução
Após a compilação, execute o programa com:
```bash
./lan_virtual
```

## Funcionalidades
Cadastro de dispositivos** (roteador, switch, host).
Gerenciamento de conexões** (lista de adjacência, conectividade recursiva).
Simulação de tráfego** entre hosts com registro em `log.txt`.
Relatórios estatísticos** (quantidade por tipo, grau de conectividade, mais conectado).
Persistência em arquivos** (`topologia.dat`).
Tratamento de falhas** (marcar dispositivo inativo e registrar falhas).
