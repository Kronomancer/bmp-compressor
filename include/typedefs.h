#pragma once

typedef unsigned char BYTE;
typedef unsigned short WORD;
typedef unsigned int DWORD;
typedef unsigned int LONG;

#define BMP_BYTES_PER_PIXEL 3
#define BMP_BYTES_PER_COLOR 1
#define MAX_COLOR_VALUE 256

enum Color {
	BLUE = 0,
	GREEN = 1,
	RED = 2,
};
