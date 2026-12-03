#include <stdio.h>
#include <string.h>
#include <png.h>
#include "png-fixtures.h"

#if !defined(PNG_APNG_SUPPORTED) || !defined(PNG_READ_APNG_SUPPORTED)
#error "APNG reading is required"
#endif
#ifndef PNG_PREFIX
#error "Private libpng symbols must be prefixed"
#endif

struct input {
	const unsigned char *data;
	size_t size;
	size_t offset;
};

static void read_bytes(png_structp png, png_bytep bytes, png_size_t size)
{
	struct input *input = png_get_io_ptr(png);
	if (size > input->size - input->offset)
		png_error(png, "Truncated test fixture");
	memcpy(bytes, input->data + input->offset, size);
	input->offset += size;
}

static int check_png(const unsigned char *data, size_t size, int animated)
{
	struct input input = { data, size, 0 };
	png_structp png = png_create_read_struct(PNG_LIBPNG_VER_STRING, NULL, NULL, NULL);
	if (!png)
		return 1;
	png_infop info = png_create_info_struct(png);
	if (!info) {
		png_destroy_read_struct(&png, NULL, NULL);
		return 1;
	}
	if (setjmp(png_jmpbuf(png))) {
		png_destroy_read_struct(&png, &info, NULL);
		return 1;
	}
	png_set_read_fn(png, &input, read_bytes);
	png_read_info(png, info);
	if (png_get_image_width(png, info) != 2 || png_get_image_height(png, info) != 1 ||
	    png_get_bit_depth(png, info) != 8 || png_get_color_type(png, info) != PNG_COLOR_TYPE_RGBA)
		png_error(png, "Incorrect PNG canvas metadata");

	png_uint_32 frames = 0, plays = 0;
	if (animated) {
		if (!png_get_acTL(png, info, &frames, &plays) || frames != 2 || plays != 3 ||
		    png_get_first_frame_is_hidden(png, info))
			png_error(png, "Incorrect APNG animation metadata");
	} else if (png_get_acTL(png, info, &frames, &plays)) {
		png_error(png, "Ordinary PNG unexpectedly has animation metadata");
	}

	png_read_update_info(png, info);
	for (unsigned frame = 0; frame < (animated ? 2U : 1U); ++frame) {
		if (animated) {
			png_uint_32 width, height, x, y;
			png_uint_16 delay_num, delay_den;
			png_byte dispose, blend;
			png_read_frame_head(png, info);
			if (!png_get_next_frame_fcTL(png, info, &width, &height, &x, &y,
			    &delay_num, &delay_den, &dispose, &blend) ||
			    width != (frame ? 1U : 2U) || height != 1 || x != frame || y != 0 ||
			    delay_num != (frame ? 2 : 1) || delay_den != (frame ? 25 : 10) ||
			    dispose != (frame ? PNG_DISPOSE_OP_BACKGROUND : PNG_DISPOSE_OP_NONE) ||
			    blend != (frame ? PNG_BLEND_OP_OVER : PNG_BLEND_OP_SOURCE))
				png_error(png, "Incorrect APNG frame metadata");
		}
		const unsigned char expected[][8] = {
			{ 255, 0, 0, 255, 0, 255, 0, 255 },
			{ 0, 0, 255, 128 }
		};
		unsigned char pixels[8] = { 0 };
		png_bytep rows[] = { pixels };
		png_read_image(png, rows);
		if (memcmp(pixels, expected[frame], frame ? 4 : 8))
			png_error(png, "Incorrect decoded PNG pixels");
	}
	png_read_end(png, info);
	png_destroy_read_struct(&png, &info, NULL);
	return 0;
}

int main(void)
{
	if (check_png(plain_png, sizeof(plain_png), 0) ||
	    check_png(animated_png, sizeof(animated_png), 1))
		return 1;
	puts("Ladybird PNG and APNG metadata/pixel checks passed");
	return 0;
}
