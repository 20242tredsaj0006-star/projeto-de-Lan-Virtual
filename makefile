# Nome do executável final
TARGET = lan_virtual

# Diretórios
SRC_DIR = src
INC_DIR = include
BUILD_DIR = build

# Compilador e flags
CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -I$(INC_DIR)
DEBUG_FLAGS = -g -O0
RELEASE_FLAGS = -O2

# Arquivos fonte e objetos
SRCS = $(wildcard $(SRC_DIR)/*.c)
OBJS = $(patsubst $(SRC_DIR)/%.c, $(BUILD_DIR)/%.o, $(SRCS))

# --------- Regras ---------

all: release

# Compilação em modo debug
debug: CFLAGS += $(DEBUG_FLAGS)
debug: $(TARGET)

# Compilação em modo release
release: CFLAGS += $(RELEASE_FLAGS)
release: $(TARGET)

# Link final
$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^

# Compilar cada .c em .o (no diretório build)
$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

# Criar diretório build se não existir
$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

# Executar o programa
run: $(TARGET)
	./$(TARGET)

# Limpar objetos e binário
clean:
	rm -rf $(BUILD_DIR) $(TARGET)

.PHONY: all debug release run clean

