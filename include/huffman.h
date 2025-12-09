#pragma once

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <stdbool.h>
#include "typedefs.h"
#include "bmp.h"

struct ValueFrequency {
	int value;
	int frequency;
	struct Node *node;
};

struct Node {
	struct ValueFrequency *value_frequency;
	struct Node *left;
	struct Node *right;
};

struct ZapHeader {
	LONG bit_count_blue;
	LONG bit_count_green;
	LONG bit_count_red;
	WORD compression_factor;
};

struct DecodingInfo {
        BYTE *bit_array;
        enum Color color; 
        int compression_factor; 
        struct Node *tree_root; 
};

void fill_histogram(struct Image *image, unsigned int histogram[MAX_COLOR_VALUE], enum Color color);

void frequency_table_fill(const unsigned int histogram[MAX_COLOR_VALUE], struct ValueFrequency *table[MAX_COLOR_VALUE],
                          int *n_elements);

struct Node *huffman_tree(struct ValueFrequency *table[MAX_COLOR_VALUE], int n_elements);

void code_table_fill(char *code_table[MAX_COLOR_VALUE], struct Node *root);

void compress_bitmap(BYTE *bit_array, size_t *p_bit_count, struct Image *image, char *code_table[MAX_COLOR_VALUE],
                         enum Color color);

void write_zap_file(char *filename, struct ZapHeader *zih, struct Image *image, struct Node *root_blue,
                        struct Node *root_green, struct Node *root_red, BYTE *bit_array_blue, BYTE *bit_array_green,
                        BYTE *bit_array_red);

void read_zap_file(char *filename, struct ZapHeader *zih, struct Image *image, struct Node **root_blue,
                   struct Node **root_green, struct Node **root_red, BYTE **bit_array_blue, BYTE **bit_array_green,
                   BYTE **bit_array_red);

void decode(struct Image *image, struct DecodingInfo *decoding_info);