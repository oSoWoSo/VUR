#include <stdio.h>
#include <libavcodec/avcodec.h>
#include <libavcodec/version.h>
#include <libavutil/avutil.h>
#include <libavutil/version.h>
#include <libswresample/swresample.h>
#include <libswresample/version.h>

int main(void)
{
	const char *const decoders[] = {
		"vp8", "vp9", "av1", "libdav1d", "theora", "vorbis", "opus", "flac", "mp3float",
		"pcm_u8", "pcm_s16le", "pcm_s24le", "pcm_s32le", "pcm_f32le", "pcm_alaw", "pcm_mulaw"
	};
	const char *const system_decoders[] = { "h264", "hevc", "aac" };

	for (unsigned i = 0; i < sizeof(decoders) / sizeof(*decoders); ++i) {
		if (!avcodec_find_decoder_by_name(decoders[i])) {
			fprintf(stderr, "Missing decoder: %s\n", decoders[i]);
			return 1;
		}
	}
	for (unsigned i = 0; i < sizeof(system_decoders) / sizeof(*system_decoders); ++i) {
		if (avcodec_find_decoder_by_name(system_decoders[i])) {
			fprintf(stderr, "Unexpected decoder: %s\n", system_decoders[i]);
			return 1;
		}
	}
	const char *const vulkan_decoders[] = { "av1", "vp9" };
	for (unsigned i = 0; i < sizeof(vulkan_decoders) / sizeof(*vulkan_decoders); ++i) {
		const AVCodec *decoder = avcodec_find_decoder_by_name(vulkan_decoders[i]);
		const AVCodecHWConfig *config;
		int found = 0;
		for (int j = 0; (config = avcodec_get_hw_config(decoder, j)); ++j) {
			if (config->device_type == AV_HWDEVICE_TYPE_VULKAN &&
			    (config->methods & AV_CODEC_HW_CONFIG_METHOD_HW_DEVICE_CTX))
				found = 1;
		}
		if (!found) {
			fprintf(stderr, "Missing Vulkan hardware configuration: %s\n", vulkan_decoders[i]);
			return 1;
		}
	}
	if (!avcodec_find_encoder_by_name("libopus")) {
		fputs("Missing libopus encoder\n", stderr);
		return 1;
	}
	if (avcodec_version() != LIBAVCODEC_VERSION_INT ||
	    avutil_version() != LIBAVUTIL_VERSION_INT ||
	    swresample_version() != LIBSWRESAMPLE_VERSION_INT) {
		fputs("FFmpeg headers do not match the shared libraries\n", stderr);
		return 1;
	}
	puts("Ladybird FFmpeg codec and shared library checks passed");
	return 0;
}
