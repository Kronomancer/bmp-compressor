#include "huffman.h"
#include <stdio.h>
#include <string.h>

#define MAX_COMPRESSED_BYTES (8 * 1024 * 1024)

int main(int argc, char **argv) {

        (void) argc;        
	char *filename = argv[1];
        char *new_filename = argv[2];
                
        struct ZapHeader zih;
        struct Image image;
        
        struct Node *root_blue;
        struct Node *root_green;
        struct Node *root_red;

        BYTE *bit_array_blue;
        BYTE *bit_array_green;
        BYTE *bit_array_red;
        
        read_zap_file(filename, &zih, &image, &root_blue, &root_green, &root_red, &bit_array_blue, &bit_array_green, &bit_array_red);

        struct DecodingInfo decoding_info_blue = {
                .bit_array = bit_array_blue,
                .color = BLUE,
                .compression_factor = zih.compression_factor,
                .tree_root = root_blue
        };

        struct DecodingInfo decoding_info_green = {
                .bit_array = bit_array_green,
                .color = GREEN,
                .compression_factor = zih.compression_factor,
                .tree_root = root_green
        };

        struct DecodingInfo decoding_info_red = {
                .bit_array = bit_array_red,
                .color = RED,
                .compression_factor = zih.compression_factor,
                .tree_root = root_red
        };

        image.bitmap = (BYTE *)malloc(image.info.biSizeImage);

        decode(&image, &decoding_info_blue);
        decode(&image, &decoding_info_green);
        decode(&image, &decoding_info_red);

        write_bmp(new_filename, &image);

        return 0;
}
