CC = gcc
CFLAGS = -Wall -Wextra -g -O0 -Iinclude

SRC_DIR = src
OBJ_DIR = obj

COMMON_SRCS = $(SRC_DIR)/bmp.c \
              $(SRC_DIR)/huffman.c

COMPRESS_MAIN = $(SRC_DIR)/compress_main.c
DECOMPRESS_MAIN = $(SRC_DIR)/decompress_main.c

COMMON_OBJS = $(OBJ_DIR)/bmp.o \
              $(OBJ_DIR)/huffman.o

COMPRESS_OBJS = $(OBJ_DIR)/compress_main.o $(COMMON_OBJS)
DECOMPRESS_OBJS = $(OBJ_DIR)/decompress_main.o $(COMMON_OBJS)

COMPRESS_BIN = compress
DECOMPRESS_BIN = decompress

ALL = $(COMPRESS_BIN) $(DECOMPRESS_BIN)

all: $(ALL)

$(COMPRESS_BIN): $(COMPRESS_OBJS)
	$(CC) $(CFLAGS) -o $@ $^

$(DECOMPRESS_BIN): $(DECOMPRESS_OBJS)
	$(CC) $(CFLAGS) -o $@ $^

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c
	mkdir -p $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -rf $(OBJ_DIR) $(ALL)

.PHONY: all clean
