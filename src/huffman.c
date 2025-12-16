#include "huffman.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

void fill_histogram(struct Image *image, unsigned int histogram[MAX_COLOR_VALUE], enum Color color)
{
        for (size_t y = 0; y < image->info.biHeight; y++) {
                for (size_t x = 0; x < image->info.biWidth; x++) {
			BYTE color_value = image->bitmap[x * BMP_BYTES_PER_PIXEL + y * image->stride + color];
			histogram[color_value]++;
		}
	}
}

static struct Node *new_node(struct ValueFrequency *value_frequency, struct Node *left, struct Node *right)
{
	struct Node *ptr = malloc(sizeof(struct Node));
	ptr->value_frequency = value_frequency;
	ptr->left = left;
	ptr->right = right;

	return ptr;
}

static struct ValueFrequency *new_value_frequency(int value, int frequency)
{
	struct ValueFrequency *ptr = malloc(sizeof(struct ValueFrequency));
	ptr->value = value;
	ptr->frequency = frequency;
	ptr->node = new_node(ptr, NULL, NULL);

	return ptr;
}

void frequency_table_fill(const unsigned int histogram[MAX_COLOR_VALUE], struct ValueFrequency *table[MAX_COLOR_VALUE],
			  int *n_elements)
{
	*n_elements = 0;
	for (int value = 0; value < MAX_COLOR_VALUE; value++) {
		int frequency = histogram[value];
		if (frequency != 0) {
			table[*n_elements] = new_value_frequency(value, frequency);
			(*n_elements)++;
		}
	}
}

/* A comparator receives a pointer to an element of the array, which itself is a pointer */
int value_frequency_compare(const void *a, const void *b)
{
	const struct ValueFrequency *va = *((const struct ValueFrequency *const *)a);
	const struct ValueFrequency *vb = *((const struct ValueFrequency *const *)b);

	// push all empty pointers to the end
	if (va == NULL) {
		return 1;
	}
	if (vb == NULL) {
		return -1;
	}

	return va->frequency - vb->frequency;
}

void frequency_table_sort(struct ValueFrequency *table[MAX_COLOR_VALUE], int n_elements)
{
	qsort(table, n_elements, sizeof(struct ValueFrequency *), value_frequency_compare);
}

bool is_leaf(struct Node *node)
{
	return (node->left == NULL) && (node->right == NULL);
}

struct Node *huffman_tree(struct ValueFrequency *table[MAX_COLOR_VALUE], int n_elements)
{
	struct Node *root;

	frequency_table_sort(table, n_elements);

	static const int internal_value = -1; // value is irrelevant for non-leaf nodes
	while (n_elements >= 2) {
		int combined_frequency = table[0]->frequency + table[1]->frequency;

		struct ValueFrequency *internal_value_frequency =
			new_value_frequency(internal_value, combined_frequency);

		struct Node *internal_node = internal_value_frequency->node;
		// since table is ascending, the left is smaller than right

		struct Node *child1 = table[0]->node;
		struct Node *child2 = table[1]->node;

		if (is_leaf(child1)) {
			internal_node->left = child1;
			internal_node->right = child2;
		} else {
			internal_node->left = child2;
			internal_node->right = child1;
		}

		table[0] = internal_value_frequency;
		table[1] = NULL;

		frequency_table_sort(table,
				     n_elements--); // sort, pushing the NULL to the end, then decrement # elements
	}
	root = table[0]->node;
	return root;
}

static void traverse(char *code_table[MAX_COLOR_VALUE], struct Node *node, char *code)
{
	if (is_leaf(node)) {
		int value = node->value_frequency->value;
		code_table[value] = (char *)malloc(strlen(code) + 1);

		strcpy(code_table[value], code);

		return;
	}
	char left_code[MAX_COLOR_VALUE];
	char right_code[MAX_COLOR_VALUE];
	strcpy(left_code, code);
	strcpy(right_code, code);

	strcat(left_code, "0");
	strcat(right_code, "1");

	traverse(code_table, node->left, left_code);
	traverse(code_table, node->right, right_code);
}

void code_table_fill(char *code_table[MAX_COLOR_VALUE], struct Node *root)
{
	char code[MAX_COLOR_VALUE];
	code[0] = '\0';
	traverse(code_table, root, code);
}

void put_bit(BYTE *bit_array, size_t *bit_count, BYTE bit)
{
	int i = *bit_count / 8;
	int bits_set_in_curr_byte = *bit_count % 8;

	int shift_amount = 8 - 1 - bits_set_in_curr_byte;
	bit <<= shift_amount;

	bit_array[i] |= bit;
	(*bit_count)++;
}

void compress_bitmap(BYTE *bit_array, size_t *p_bit_count, struct Image *image, char *code_table[MAX_COLOR_VALUE],
		     enum Color color)
{
	size_t bit_count = 0;

        for (size_t y = 0; y < image->info.biHeight; y++) {
                for (size_t x = 0; x < image->info.biWidth; x++) {
			BYTE color_value = image->bitmap[x * BMP_BYTES_PER_PIXEL + y * image->stride + color];

			char *code = code_table[color_value];

			for (size_t i = 0; i < strlen(code); i++) {
				BYTE bit;
				if (code[i] == '1') {
					bit = 1;
				} else if (code[i] == '0') {
					bit = 0;
				} else {
					return;
				}
				put_bit(bit_array, &bit_count, bit);
			}
		}
	}

	*p_bit_count = bit_count;
}

void serialize_tree(FILE *file, struct Node *node)
{
	BYTE type; // 1 = leaf, 0 = internal
	if (is_leaf(node)) {
		type = 1;
		fwrite(&type, sizeof(BYTE), 1, file);

		BYTE value = (BYTE)node->value_frequency->value;
		fwrite(&value, sizeof(BYTE), 1, file);

		return;
	}

	type = 0;
	fwrite(&type, sizeof(BYTE), 1, file);

	serialize_tree(file, node->left);
	serialize_tree(file, node->right);
}

void write_zap_file(char *filename, struct ZapHeader *zih, struct Image *image, struct Node *root_blue,
		    struct Node *root_green, struct Node *root_red, BYTE *bit_array_blue, BYTE *bit_array_green,
		    BYTE *bit_array_red)
{
	FILE *file = fopen(filename, "wb");

	fwrite(&(zih->bit_count_blue), sizeof(LONG), 1, file);
	fwrite(&(zih->bit_count_green), sizeof(LONG), 1, file);
	fwrite(&(zih->bit_count_red), sizeof(LONG), 1, file);
	fwrite(&(zih->compression_factor), sizeof(WORD), 1, file);

	fwrite(&(image->header.bfType), sizeof(WORD), 1, file);
	fwrite(&(image->header.bfSize), sizeof(DWORD), 1, file);
	fwrite(&(image->header.bfReserved1), sizeof(WORD), 1, file);
	fwrite(&(image->header.bfReserved2), sizeof(WORD), 1, file);
	fwrite(&(image->header.bfOffBits), sizeof(DWORD), 1, file);

	fwrite(&(image->info), sizeof(struct tagBITMAPINFOHEADER), 1, file);

	serialize_tree(file, root_blue);
	serialize_tree(file, root_green);
	serialize_tree(file, root_red);

	int n_bytes_blue = (zih->bit_count_blue + 7) / 8;
	int n_bytes_green = (zih->bit_count_green + 7) / 8;
	int n_bytes_red = (zih->bit_count_red + 7) / 8;

	fwrite(bit_array_blue, sizeof(BYTE), n_bytes_blue, file);
	fwrite(bit_array_green, sizeof(BYTE), n_bytes_green, file);
	fwrite(bit_array_red, sizeof(BYTE), n_bytes_red, file);

	fclose(file);
}

struct Node *reconstruct_tree(FILE *file) {
        BYTE type;
        fread(&type, sizeof(BYTE), 1, file);

        if (type == 1) {
                BYTE value;
                fread(&value, sizeof(BYTE), 1, file);
                return new_node(new_value_frequency(value, -1), NULL, NULL);
        }

        struct Node *left = reconstruct_tree(file);
        struct Node *right = reconstruct_tree(file);
        struct Node *internal = new_node(new_value_frequency(-1, -1), left, right);

        return internal; 
}

void read_zap_file(char *filename, struct ZapHeader *zih, struct Image *image, struct Node **root_blue,
		   struct Node **root_green, struct Node **root_red, BYTE **bit_array_blue, BYTE **bit_array_green,
		   BYTE **bit_array_red)
{
	FILE *file = fopen(filename, "rb");

	fread(&(zih->bit_count_blue), sizeof(LONG), 1, file);
	fread(&(zih->bit_count_green), sizeof(LONG), 1, file);
	fread(&(zih->bit_count_red), sizeof(LONG), 1, file);
	fread(&(zih->compression_factor), sizeof(WORD), 1, file);

	fread(&(image->header.bfType), sizeof(WORD), 1, file);
	fread(&(image->header.bfSize), sizeof(DWORD), 1, file);
	fread(&(image->header.bfReserved1), sizeof(WORD), 1, file);
	fread(&(image->header.bfReserved2), sizeof(WORD), 1, file);
	fread(&(image->header.bfOffBits), sizeof(DWORD), 1, file);

	fread(&(image->info), sizeof(struct tagBITMAPINFOHEADER), 1, file);

        image->stride = calculate_stride(image->info.biWidth);

	*root_blue = reconstruct_tree(file);
	*root_green = reconstruct_tree(file);
	*root_red = reconstruct_tree(file);

        // ceil(n_bits / 8)
	int n_bytes_blue = (zih->bit_count_blue + 7) / 8;
	int n_bytes_green = (zih->bit_count_green + 7) / 8;
	int n_bytes_red = (zih->bit_count_red + 7) / 8;

        *bit_array_blue = malloc(image->info.biSizeImage + 2000);
        *bit_array_green = malloc(image->info.biSizeImage + 2000);
        *bit_array_red = malloc(image->info.biSizeImage + 2000);
        
	fread(*bit_array_blue, sizeof(BYTE), n_bytes_blue, file);
	fread(*bit_array_green, sizeof(BYTE), n_bytes_green, file);
	fread(*bit_array_red, sizeof(BYTE), n_bytes_red, file);

	fclose(file);
}

BYTE get_bit(BYTE *bit_array, size_t *curr_bit) {
        size_t curr_byte = *curr_bit / 8;
        BYTE bit_position = *curr_bit % 8;      // 0-indexed

        BYTE shift_amount = 7 - bit_position;

        BYTE bit = (bit_array[curr_byte] >> shift_amount) & 00000001;
        (*curr_bit)++;

        return bit;
}

BYTE decode_color_value(struct Node *node, BYTE *bit_array, size_t *curr_bit) {
        
        if (is_leaf(node)) {
                return node->value_frequency->value;
        }
        
        BYTE bit = get_bit(bit_array, curr_bit);

        if (bit == 0) {
                return decode_color_value(
                        node->left,
                        bit_array,
                        curr_bit
                );
        }
        else {
                return decode_color_value(
                        node->right,
                        bit_array,
                        curr_bit
                );
        }
}

void decode(struct Image *image, struct DecodingInfo *decoding_info) {
        size_t curr_bit = 0;

        for (size_t y = 0; y < image->info.biHeight; y++) {
                for (size_t x = 0; x < image->info.biWidth; x++) {
                       int offset = x * BMP_BYTES_PER_PIXEL + y * image->stride + decoding_info->color;

                        BYTE compressed_value = decode_color_value(
                                decoding_info->tree_root,
                                decoding_info->bit_array,
                                &curr_bit
                        );

                        BYTE decompressed_value = compressed_value * decoding_info->compression_factor;

                        image->bitmap[offset] = decompressed_value;
                }
        }
}
