#pragma once

#include "typedefs.h"
#include <stdlib.h>


struct tagBITMAPFILEHEADER {
	WORD bfType; //specifies the file type
	DWORD bfSize; //specifies the size in bytes of the bitmap file
	WORD bfReserved1; //reserved; must be 0
	WORD bfReserved2; //reserved; must be 0
	DWORD bfOffBits; //species the offset in bytes from the bitmapfileheader to the bitmap bits
};

struct tagBITMAPINFOHEADER {
	DWORD biSize; //specifies the number of bytes required by the struct
	LONG biWidth; //specifies width in pixels
	LONG biHeight; //species height in pixels
	WORD biPlanes; //specifies the number of color planes, must be 1
	WORD biBitCount; //specifies the number of bit per pixel
	DWORD biCompression; //spcifies the type of compression
	DWORD biSizeImage; //size of image in bytes
	LONG biXPelsPerMeter; //number of pixels per meter in x axis
	LONG biYPelsPerMeter; //number of pixels per meter in y axis
	DWORD biClrUsed; //number of colors used by th ebitmap
	DWORD biClrImportant; //number of colors that are important
};

struct Image {
	struct tagBITMAPFILEHEADER header;
	struct tagBITMAPINFOHEADER info;
	BYTE *bitmap;
	int stride;
};

struct Pixel {
	BYTE blue;
	BYTE green;
	BYTE red;
};

int padding(int width);

int calculate_stride(int width);

void read_bmp(const char *filename, struct Image *image);

void write_bmp(char *filename, const struct Image *const image);

void compare_images(struct Image *image1, struct Image *image2, struct Image **bigger, struct Image **smaller,
		    float *blend_ratio);

void unpack_image_data(struct Image *image, int *height, int *width);

void clamp(struct Image *image, unsigned int *x, unsigned int *y);

BYTE get_color(struct Image *image, int x, int y, enum Color color);

void remove_extension(const char *src, char *dst, size_t dst_size);