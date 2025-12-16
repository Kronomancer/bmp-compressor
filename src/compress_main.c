#include <compress_main.h>
#include <bmp.h>
#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include <stdlib.h>
#include "huffman.h"

const int FILENAME_MAX_LENGTH = 1000;
const char COMPRESSED_EXTENSION[] = ".zap";

void quantize_bits(struct Image *image, const int compression_factor) {
        for (size_t i = 0; i < image->info.biSizeImage; i++)
                image->bitmap[i] /= compression_factor;
}

int main(int argc, char **argv)
{
        (void) argc;

        const char *filename = argv[1];
	const int quality = atoi(argv[2]);

        const int compression_factor = 11 - quality;

	struct Image image;
	read_bmp(filename, &image); 

        quantize_bits(&image, compression_factor);

        unsigned int histogram_blue[256] = {0};
        unsigned int histogram_green[256] = {0};
        unsigned int histogram_red[256] = {0};
        fill_histogram(&image, histogram_blue, BLUE);
        fill_histogram(&image, histogram_green, GREEN);
        fill_histogram(&image, histogram_red, RED);

        struct ValueFrequency *table_blue[256];
        struct ValueFrequency *table_green[256];
        struct ValueFrequency *table_red[256];
        int n_elements_blue;
        int n_elements_green;
        int n_elements_red;
        frequency_table_fill(histogram_blue, table_blue, &n_elements_blue);
        frequency_table_fill(histogram_green, table_green, &n_elements_green);
        frequency_table_fill(histogram_red, table_red, &n_elements_red);

        struct Node *root_red = huffman_tree(table_red, n_elements_red);
        struct Node *root_green = huffman_tree(table_green, n_elements_green);
        struct Node *root_blue = huffman_tree(table_blue, n_elements_blue);
        
        char *code_table_red[MAX_COLOR_VALUE] = {NULL};
        char *code_table_green[MAX_COLOR_VALUE] = {NULL};
        char *code_table_blue[MAX_COLOR_VALUE] = {NULL};
        code_table_fill(code_table_red, root_red); 
        code_table_fill(code_table_green, root_green); 
        code_table_fill(code_table_blue, root_blue); 

        BYTE compressed_red[image.info.biSizeImage + 1000];
        size_t bit_count_red;

        BYTE compressed_blue[image.info.biSizeImage + 1000];
        size_t bit_count_blue;

        BYTE compressed_green[image.info.biSizeImage + 1000];
        size_t bit_count_green;

        memset(compressed_red,   0, image.info.biSizeImage + 1000);
        memset(compressed_green, 0, image.info.biSizeImage + 1000);
        memset(compressed_blue,  0, image.info.biSizeImage + 1000);

        compress_bitmap(compressed_red, &bit_count_red, &image, code_table_red, RED);
        compress_bitmap(compressed_blue, &bit_count_blue, &image, code_table_blue, BLUE);
        compress_bitmap(compressed_green, &bit_count_green, &image, code_table_green, GREEN);

        
        struct ZapHeader zih;
        zih.bit_count_blue = bit_count_blue;
        zih.bit_count_green = bit_count_green;
        zih.bit_count_red = bit_count_red;
        zih.compression_factor = compression_factor;

        char base_filename[1000];
        remove_extension(filename, base_filename, sizeof(base_filename));

        char zap_filename[1000];
        strcpy(zap_filename, base_filename);
        strcat(zap_filename, ".zap");

        write_zap_file(zap_filename, &zih, &image, root_blue, root_green, root_red, compressed_blue, compressed_green, compressed_red);
}
