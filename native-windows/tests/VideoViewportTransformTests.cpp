#include "VideoViewportTransform.h"

#include <cstdio>

static int fail(int code, const char *message) {
    std::fprintf(stderr, "VideoViewportTransformTests: %s (exit %d)\n", message, code);
    return code;
}

int main() {
    const QSize viewport(1920, 1080);
    if (VideoViewportTransform::geometry(viewport, 0, 0, 0, 0, 0) != QRect(0, 0, 1920, 1080))
        return fail(1, "default fit did not preserve the viewport geometry");

    if (VideoViewportTransform::geometry(viewport, 200, 0, 0, 0, 0) != QRect(-960, -540, 3840, 2160))
        return fail(2, "2x zoom did not scale around the viewport centre");

    if (VideoViewportTransform::geometry(viewport, 100, 0, 0, 10, 0) != QRect(-202, 0, 2112, 1080))
        return fail(3, "left-edge stretch did not scale and translate independently");

    if (VideoViewportTransform::geometry(viewport, 100, 0, 0, 10, 20) != QRect(-163, 0, 2496, 1080))
        return fail(4, "asymmetric horizontal stretch did not preserve the requested offset");

    if (VideoViewportTransform::geometry(viewport, 100, 100, 100, 0, 0) != QRect(0, -1080, 1920, 3240))
        return fail(5, "top and bottom edge stretch did not expand vertically");

    if (VideoViewportTransform::geometry(viewport, 100, 200, -200, 200, -200) != QRect(-2640, -1485, 2880, 1620))
        return fail(6, "edge values were not clamped to the supported range");

    if (!VideoViewportTransform::geometry(QSize(), 100, 0, 0, 0, 0).isEmpty())
        return fail(7, "an empty viewport should not create a drawable video rectangle");

    std::puts("VideoViewportTransform tests passed");
    return 0;
}
