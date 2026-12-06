#include "include/core/SkCanvas.h"
#include "include/core/SkColor.h"
#include "include/core/SkFont.h"
#include "include/core/SkImageInfo.h"
#include "include/core/SkSurface.h"
#include "include/pathops/SkPathOps.h"
#include "include/ports/SkFontMgr_fontconfig.h"
#include "include/private/gpu/vk/SkiaVulkan.h"
#include "modules/skcms/skcms.h"

#include <cstdio>

int main()
{
    SkFont font;
    if (font.isNativeHinting())
        return 1;
    auto original = font;
    font.setNativeHinting(true);
    if (!font.isNativeHinting() || font == original)
        return 1;
    auto copy = font.makeWithSize(24);
    if (!copy.isNativeHinting())
        return 1;
    font.setNativeHinting(false);
    if (font != original)
        return 1;
    auto surface = SkSurfaces::Raster(SkImageInfo::MakeN32Premul(2, 2));
    if (!surface) {
        std::fputs("Cannot create a raster surface\n", stderr);
        return 1;
    }
    surface->getCanvas()->clear(SK_ColorRED);
    unsigned char pixel[4] = {};
    auto info = SkImageInfo::Make(1, 1, kRGBA_8888_SkColorType, kUnpremul_SkAlphaType);
    if (!surface->readPixels(info, pixel, sizeof(pixel), 0, 0) ||
        pixel[0] != 255 || pixel[1] != 0 || pixel[2] != 0 || pixel[3] != 255) {
        std::fputs("Raster pixel readback failed\n", stderr);
        return 1;
    }
    auto path = SkPath::Rect(SkRect::MakeWH(2, 2));
    if (!Op(path, path, kIntersect_SkPathOp) || !skcms_sRGB_profile()) {
        std::fputs("Path operations or color management unavailable\n", stderr);
        return 1;
    }
    std::puts("Skia raster, path operations, color management and public headers: OK");
    return 0;
}
