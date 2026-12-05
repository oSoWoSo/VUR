/* Exercise Ladybird's RTLD_LOCAL loader without linking any FFmpeg library. */
#include <dlfcn.h>
#include <stdio.h>
#include <libavcodec/version.h>
#include <libavutil/version.h>
#include <libswresample/version.h>

#define STRINGIFY_(x) #x
#define STRINGIFY(x) STRINGIFY_(x)

/* Ladybird 2026.48.1: FFMPEG_ENUMERATE_FUNCTIONS in FFmpegFunctions.h.
 * Utility functions must resolve through libavcodec's dependency closure. */
static const char *const codec_symbols[] = {
	"avcodec_version", "avutil_version", "avcodec_find_decoder", "avcodec_find_decoder_by_name",
	"avcodec_find_encoder", "avcodec_descriptor_get", "avcodec_descriptor_get_by_name",
	"avcodec_alloc_context3", "avcodec_free_context", "avcodec_open2", "avcodec_send_packet",
	"avcodec_receive_frame", "avcodec_send_frame", "avcodec_receive_packet", "avcodec_flush_buffers",
	"avcodec_get_hw_config", "avcodec_get_hw_frames_parameters", "avcodec_default_get_buffer2",
	"avcodec_default_get_format", "avcodec_parameters_alloc", "avcodec_parameters_free",
	"avcodec_parameters_to_context", "av_packet_alloc", "av_packet_free", "av_packet_unref",
	"av_new_packet", "av_packet_free_side_data", "av_packet_new_side_data", "av_frame_alloc",
	"av_frame_free", "av_frame_unref", "av_frame_ref", "av_frame_move_ref", "av_frame_get_buffer",
	"av_buffer_ref", "av_buffer_unref", "av_hwdevice_ctx_alloc", "av_hwdevice_ctx_init",
	"av_hwframe_ctx_alloc", "av_hwframe_ctx_init", "av_hwframe_get_buffer", "av_malloc",
	"av_opt_set_int", "av_opt_set_chlayout", "av_opt_get_int", "av_opt_get_chlayout",
	"av_channel_layout_copy", "av_channel_layout_channel_from_index", "av_channel_layout_uninit",
	"av_sample_fmt_is_planar", "av_get_planar_sample_fmt", "av_rescale_q", "av_rescale_rnd"
};
static const char *const resampler_symbols[] = {
	"swr_alloc_set_opts2", "swr_init", "swr_free", "swr_get_delay", "swr_get_out_samples", "swr_convert"
};

static int check_symbols(void *handle, const char *const *symbols, size_t count)
{
	for (size_t i = 0; i < count; ++i) {
		if (!dlsym(handle, symbols[i])) {
			fprintf(stderr, "Missing dynamically loaded symbol %s: %s\n", symbols[i], dlerror());
			return 1;
		}
	}
	return 0;
}

static int check_version(void *handle, const char *name, unsigned expected)
{
	unsigned (*version)(void) = (unsigned (*)(void))dlsym(handle, name);
	if (!version || version() != expected) {
		fprintf(stderr, "Dynamically loaded %s does not match the headers\n", name);
		return 1;
	}
	return 0;
}

int main(void)
{
	void *codec = dlopen("libavcodec-ladybird.so." STRINGIFY(LIBAVCODEC_VERSION_MAJOR), RTLD_NOW | RTLD_LOCAL);
	if (!codec) {
		fprintf(stderr, "Could not load private libavcodec: %s\n", dlerror());
		return 1;
	}
	void *resampler = dlopen("libswresample-ladybird.so." STRINGIFY(LIBSWRESAMPLE_VERSION_MAJOR), RTLD_NOW | RTLD_LOCAL);
	if (!resampler) {
		fprintf(stderr, "Could not load private libswresample: %s\n", dlerror());
		dlclose(codec);
		return 1;
	}
	int failed = check_symbols(codec, codec_symbols, sizeof(codec_symbols) / sizeof(*codec_symbols)) ||
		check_symbols(resampler, resampler_symbols, sizeof(resampler_symbols) / sizeof(*resampler_symbols)) ||
		check_version(codec, "avcodec_version", LIBAVCODEC_VERSION_INT) ||
		check_version(codec, "avutil_version", LIBAVUTIL_VERSION_INT) ||
		check_version(resampler, "swresample_version", LIBSWRESAMPLE_VERSION_INT);
	if (dlsym(RTLD_DEFAULT, "avcodec_version") || dlsym(RTLD_DEFAULT, "avutil_version") ||
	    dlsym(RTLD_DEFAULT, "swr_init")) {
		fputs("Private FFmpeg symbols leaked into the global scope\n", stderr);
		failed = 1;
	}
	dlclose(resampler);
	dlclose(codec);
	if (!failed)
		puts("Ladybird FFmpeg RTLD_LOCAL loader checks passed");
	return failed;
}
