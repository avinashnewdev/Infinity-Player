#pragma once

#include <QRect>
#include <QSize>
#include <QString>
#include <QtMath>
#include <numeric>

namespace VideoViewportTransform {

inline QRect geometry(const QSize &viewport, int zoomPercent,
                      qreal topPercent, qreal bottomPercent,
                      qreal leftPercent, qreal rightPercent) {
    if (viewport.width() <= 0 || viewport.height() <= 0)
        return {};

    const qreal zoom = zoomPercent <= 0
        ? 1.0
        : qBound<qreal>(0.5, static_cast<qreal>(zoomPercent) / 100.0, 4.0);
    const qreal top = qBound<qreal>(-50.0, topPercent, 100.0);
    const qreal bottom = qBound<qreal>(-50.0, bottomPercent, 100.0);
    const qreal left = qBound<qreal>(-50.0, leftPercent, 100.0);
    const qreal right = qBound<qreal>(-50.0, rightPercent, 100.0);

    const qreal scaleX = qMax<qreal>(0.2, zoom * (1.0 + (left + right) / 100.0));
    const qreal scaleY = qMax<qreal>(0.2, zoom * (1.0 + (top + bottom) / 100.0));
    const qreal translateX = zoom * (right - left) / 2.0;
    const qreal translateY = zoom * (bottom - top) / 2.0;

    const int width = qMax(1, qRound(viewport.width() * scaleX));
    const int height = qMax(1, qRound(viewport.height() * scaleY));
    const int x = qRound((viewport.width() - width) / 2.0 + width * translateX / 100.0);
    const int y = qRound((viewport.height() - height) / 2.0 + height * translateY / 100.0);
    return QRect(x, y, width, height);
}

inline QString displayAspectRatio(const QSize &viewport) {
    if (viewport.width() <= 0 || viewport.height() <= 0)
        return {};
    const int divisor = std::gcd(viewport.width(), viewport.height());
    return QStringLiteral("%1:%2")
        .arg(viewport.width() / divisor)
        .arg(viewport.height() / divisor);
}

} // namespace VideoViewportTransform
