#include <bmp.h>
#include <stdio.h>
#include <sys/mman.h>
#include <unistd.h>
#include <sys/wait.h>
#include <stdlib.h>
#include <string.h>


int padding(int width)
{
	if (width % 4 == 0)
		return 0;

	return 4 - (width % 4);
}

int calculate_stride(int width)
{
	int byte_width = width * BMP_BYTES_PER_PIXEL;
	return byte_width + padding(byte_width);
}

void read_bmp(const char *filename, struct Image *image)
{
	FILE *file = fopen(filename, "rb");

	fread(&(image->header.bfType), 2, 1, file);
	fread(&(image->header.bfSize), 4, 1, file);
	fread(&(image->header.bfReserved1), 2, 1, file);
	fread(&(image->header.bfReserved2), 2, 1, file);
	fread(&(image->header.bfOffBits), 4, 1, file);

	fread(&(image->info), sizeof(struct tagBITMAPINFOHEADER), 1, file);

	image->stride = calculate_stride(image->info.biWidth);

	image->bitmap =
		(BYTE *)mmap(NULL, image->info.biSizeImage, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);

	fread(image->bitmap, image->info.biSizeImage, 1, file);
}

void write_bmp(char *filename, const struct Image *const image)
{
	FILE *file = fopen(filename, "wb");

	fwrite(&(image->header.bfType), 2, 1, file);
	fwrite(&(image->header.bfSize), 4, 1, file);
	fwrite(&(image->header.bfReserved1), 2, 1, file);
	fwrite(&(image->header.bfReserved2), 2, 1, file);
	fwrite(&(image->header.bfOffBits), 4, 1, file);

	fwrite(&(image->info), sizeof(struct tagBITMAPINFOHEADER), 1, file);

	fwrite(image->bitmap, image->info.biSizeImage, 1, file);
}

void compare_images(struct Image *image1, struct Image *image2, struct Image **bigger, struct Image **smaller,
		    float *blend_ratio)
{
	if (image1->info.biSizeImage >= image2->info.biSizeImage) {
		*bigger = image1;
		*smaller = image2;
	} else {
		*bigger = image2;
		*smaller = image1;
		*blend_ratio = 1 - *blend_ratio;
	}
}

void unpack_image_data(struct Image *image, int *height, int *width)
{
	*height = image->info.biHeight;
	*width = image->info.biWidth;
}

void clamp(struct Image *image, unsigned int *x, unsigned int *y)
{
	if (*x <= 0)
		*x = 0;
	else if (*x >= image->info.biWidth)
		*x = image->info.biWidth - 1;

	if (*y <= 0)
		*y = 0;
	else if (*y >= image->info.biHeight)
		*y = image->info.biHeight - 1;
}

BYTE get_color(struct Image *image, int x, int y, enum Color color)
{
	int offset = y * image->stride + x * BMP_BYTES_PER_PIXEL;
	return image->bitmap[offset + color];
}

void remove_extension(const char *src, char *dst, size_t dst_size) {
        const char *dot = strrchr(src, '.');
        size_t stripped_length = dot ? (size_t)(dot - src) : strlen(src);

        if (stripped_length >= dst_size)
                stripped_length = dst_size - 1; // reserve one for \0

        memcpy(dst, src, stripped_length);
        dst[stripped_length] = '\0';
}
