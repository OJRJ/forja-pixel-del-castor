#pragma once
#include "engine.h"

// Sprite-only shading. All positions, UVs and piece IDs stay on the same grid
// used for picking, painting and exporting.
namespace Wildlife {
inline QRgb mix(QRgb from, QRgb to, int percent) {
    auto lerp = [percent](int a, int b) { return (a * (100 - percent) + b * percent + 50) / 100; };
    return qRgb(lerp(qRed(from), qRed(to)), lerp(qGreen(from), qGreen(to)),
                lerp(qBlue(from), qBlue(to)));
}
inline int byte(float value) { return qBound(0, qRound(value), 255); }

struct Swatches {
    QRgb edge, deep, shade, base, light, glint;
    QRgb tone(int level) const {
        switch (level) {
        case 0:
            return deep;
        case 1:
            return shade;
        case 2:
            return base;
        case 3:
            return light;
        default:
            return glint;
        }
    }
};

// Short ramps follow the material hue. Ochres get hand-tuned warm transitions
// instead of looking up unrelated greens or greys in a global palette.
inline Swatches ramp(QRgb src, bool earth) {
    int r = qRed(src), g = qGreen(src), b = qBlue(src);
    const int hi = qMax(r, qMax(g, b)), lo = qMin(r, qMin(g, b));
    if (hi <= 55 && hi - lo <= 38) {
        if (hi <= 32)
            return {0xff2d1c23, 0xff1d121a, 0xff241518, 0xff29191d, 0xff2c171c, 0xff311c1d};
        return {0xff3c2123, 0xff381f23, 0xff452527, 0xff512d2c, 0xff633a32, 0xff815041};
    }
    if (r >= g && g >= b && r - b >= 25 && g - b >= (r - b) * .14 && g - b <= (r - b) * .85) {
        if (r > 239 && g >= 202) {
            if (earth)
                return {0xff673731, 0xffa3614e, 0xffce8d69, 0xffebba8e, 0xffffdcab, 0xffffebc9};
            return {0xff77412b, 0xffba7944, 0xffe2a960, 0xffffd889, 0xffffe8af, 0xfffff0c4};
        }
        if (earth) {
            if (r < 110)
                return {0xff432027, 0xff51272a, 0xff62322d, 0xff7e4032, 0xff99543f, 0xffb87452};
            if (r < 175)
                return {0xff512829, 0xff60312d, 0xff793e32, 0xff94523e, 0xffb77151, 0xffce8c66};
            if (r < 214)
                return {0xff572c2a, 0xff753a30, 0xff904c3c, 0xffa9644e, 0xffbd7f60, 0xffd49872};
            return {0xff6c372b, 0xff99553a, 0xffbb7452, 0xffdb9568, 0xffefb580, 0xffffd6a0};
        }
        if (r < 110)
            return {0xff482629, 0xff582d27, 0xff6b3b2e, 0xff81452f, 0xffa25c37, 0xffb57346};
        if (r < 175)
            return {0xff572f28, 0xff713d2c, 0xff8b4d30, 0xffa56539, 0xffc78848, 0xffdc9c56};
        if (r < 214)
            return {0xff65362a, 0xff8e4f2f, 0xffb57241, 0xffd59050, 0xffecaf63, 0xfff7c978};
        return {0xff76402c, 0xffa36439, 0xffd48c45, 0xffefac59, 0xffffc975, 0xffffdf90};
    }
    if (lo > 215)
        return {0xff774839, 0xffc69474, 0xffeac8aa, 0xfffff4d7, 0xfffff9e8, 0xffffffee};
    auto shift = [&](float l, int dr, int dg, int db) {
        return qRgb(byte(r * l + dr), byte(g * l + dg), byte(b * l + db));
    };
    return {shift(.31, 19, 9, 19), shift(.52, 16, 6, 17), shift(.73, 9, 1, 9),
            shift(.96, 4, 2, 1),   shift(1.06, 13, 7, 1), shift(1.08, 29, 22, 9)};
}

struct Floor {
    QList<V> vertices;
    QList<int> indices;
    float level = 1e30;
    void append(const QList<V> &points, const QList<int> &ix) {
        const int offset = vertices.size();
        for (auto p : points) {
            level = qMin(level, p.y());
            vertices.append(p);
        }
        for (int i : ix)
            indices.append(offset + i);
    }
    void draw(QImage &img, const Scene &s, const M &camera, int opacity) const {
        if (vertices.empty() || opacity <= 0)
            return;
        const int n = img.width();
        QImage mask(n, n, QImage::Format_ARGB32);
        mask.fill(0);
        QPainter painter(&mask);
        painter.setCompositionMode(QPainter::CompositionMode_Source);
        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(51, 32, 40, qRound(2.55 * opacity)));
        QList<QPointF> plane;
        plane.reserve(vertices.size());
        float dx = -.43f * sin(qDegreesToRadians(float(s.light)));
        float dz = .21f;
        for (V p : vertices) {
            float h = p.y() - level;
            p[1] = level;
            auto q = camera.map(p).toPointF();
            q += QPointF(dx, dz * std::abs(sin(qDegreesToRadians(s.pitch)))) * (n * .213 * s.zoom * h);
            plane.append(q);
        }
        for (int i = 0; i + 2 < indices.size(); i += 3) {
            QPointF tri[3] = {plane.at(indices[i]), plane.at(indices[i + 1]), plane.at(indices[i + 2])};
            painter.drawConvexPolygon(tri, 3);
        }
        painter.end();
        auto dst = reinterpret_cast<QRgb *>(img.bits());
        auto src = reinterpret_cast<const QRgb *>(mask.constBits());
        for (int i = 0; i < n * n; i++)
            if (!dst[i])
                dst[i] = src[i];
    }
};

inline QList<V> vertexNormals(const QList<V> &p, const QList<int> &ix) {
    QList<V> result(p.size());
    auto data = result.data();
    for (int j = 0; j + 2 < ix.size(); j += 3) {
        int a = ix[j], b = ix[j + 1], c = ix[j + 2];
        V normal = V::crossProduct(p[b] - p[a], p[c] - p[a]);
        data[a] += normal;
        data[b] += normal;
        data[c] += normal;
    }
    for (auto &v : result)
        v.normalize();
    return result;
}
// Snap fine details to one pixel instead of averaging colours across a face.
// Retain the same winning sample for texture picking, depth, and material ID.
inline void resolve(QImage &image, int count, QList<int> &ids, QList<float> &depth, QList<float> &lum,
                    QList<quint64> *cells, QList<float> *lightMap) {
    int w = image.width(), n = w / 3;
    struct Coverage {
        int total = 0, x = 0, y = 0;
    };
    QList<Coverage> coverage(count);
    auto stats = coverage.data();
    auto owners = ids.constData();
    for (int y = 0; y < w; y++)
        for (int x = 0; x < w; x++) {
            int id = owners[y * w + x];
            if (id < 0)
                continue;
            auto &v = stats[id];
            ++v.total;
            v.x += x;
            v.y += y;
        }
    QImage small(n, n, QImage::Format_ARGB32);
    auto target = reinterpret_cast<QRgb *>(small.bits());
    auto source = reinterpret_cast<const QRgb *>(image.constBits());
    auto index = ids.data();
    auto light = lum.data();
    auto z = depth.data();
    auto uv = cells ? cells->data() : nullptr;
    auto intensity = lightMap ? lightMap->data() : nullptr;
    for (int y = 0; y < n; y++)
        for (int x = 0; x < n; x++) {
            int k = y * n + x, mid = (3 * y + 1) * w + 3 * x + 1, choice = mid;
            int detail = -1, filled = 0;
            float best = 1e6;
            for (int v = -1; v <= 1; v++)
                for (int u = -1; u <= 1; u++) {
                    int q = mid + v * w + u, id = index[q];
                    if (id < 0)
                        continue;
                    auto &s = stats[id];
                    if (s.total <= 12) {
                        if (s.total >= 2 && s.x / (3 * s.total) == x && s.y / (3 * s.total) == y) {
                            float dx = q % w - float(s.x) / s.total, dy = q / w - float(s.y) / s.total;
                            float dist = dx * dx + dy * dy;
                            if (dist < best) {
                                best = dist;
                                detail = q;
                            }
                        }
                        continue;
                    }
                    ++filled;
                    if (index[choice] < 0 || stats[index[choice]].total <= 12)
                        choice = q;
                }
            if (detail >= 0)
                choice = detail;
            else if (filled < 4)
                choice = -1;
            if (choice < 0) {
                target[k] = 0;
                index[k] = -1;
                z[k] = -1e30f;
                light[k] = 0;
                if (uv)
                    uv[k] = 0;
                if (intensity)
                    intensity[k] = 0;
            } else {
                target[k] = source[choice];
                index[k] = index[choice];
                light[k] = light[choice];
                z[k] = z[choice];
                if (uv)
                    uv[k] = uv[choice];
                if (intensity)
                    intensity[k] = intensity[choice];
            }
        }
    ids.resize(n * n);
    depth.resize(n * n);
    lum.resize(n * n);
    image = small;
    if (cells)
        cells->resize(n * n);
    if (lightMap)
        lightMap->resize(n * n);
}

inline void shade(const Scene &s, QImage &img, const QList<int> &owner, const QList<float> &z,
                  const QList<float> &lum, const QList<QRgb> &strokes) {
    int n = img.width();
    const bool earth = s.look == 2;
    auto data = reinterpret_cast<QRgb *>(img.bits());
    auto ids = owner.constData();
    const float dz = 1.f / (n * .213f * s.zoom);
    QHash<QRgb, Swatches> colors;
    auto swatches = [&](QRgb base) {
        auto hit = colors.constFind(base);
        if (hit != colors.cend())
            return hit.value();
        auto c = ramp(base, earth);
        if (colors.size() < 4096)
            colors.insert(base, c);
        return c;
    };
    auto adjust = [&](QRgb c) {
        int l = qGray(c);
        auto channel = [&](int v) {
            return byte(((v - l) * s.saturation * .01f + l - 128) * s.contrast * .01f + 128 +
                        s.brightness);
        };
        return qRgb(channel(qRed(c)), channel(qGreen(c)), channel(qBlue(c)));
    };
    auto tone = [&](int k) {
        float value = lum[k];
        const int x = k % n, y = k / n;
        int neighbors = 0, occlusion = 0;
        bool seam = false;
        for (int d : {-1, -n, 1, n}) {
            if ((d == -1 && !x) || (d == 1 && x == n - 1) || k + d < 0 || k + d >= n * n)
                continue;
            int q = k + d;
            if (ids[q] == ids[k]) {
                value += lum[q] * .35f;
                neighbors++;
                continue;
            }
            if (ids[q] < 0)
                continue;
            float gap = (z[q] - z[k]) / dz;
            if (gap > .45f) {
                occlusion += d < 0 ? 2 : 1;
                if (gap > 1.0f || s.internal)
                    seam = true;
            }
        }
        value /= (1 + .35f * neighbors);
        if (occlusion)
            value -= qMin(.7f, .20f * occlusion);
        value = .27f + (value - .27f) * s.strength * .01f;
        if (s.dither)
            value += (((s.pattern ? x : x + y) & 1) ? 1 : -1) * s.noise * .007f;
        int band = value < -.47                     ? 0
                   : value < (earth ? .04f : -.12f) ? 1
                   : value < (earth ? .53f : .72f)  ? 2
                   : value < (earth ? .87f : .96f)  ? 3
                                                    : 4;
        if (s.shades == 2)
            band = value < .18 ? 1 : 3;
        if (s.shades == 3)
            band = std::clamp(band, 1, 3);
        if (s.shades == 4)
            band = qMin(3, band);
        auto c = swatches(data[k]);
        auto result = c.tone(band);
        if (s.shades > 5) {
            const float level = qBound(0.f, (value + .68f) * 2.3f, 4.f);
            float quantized = qRound(level * .25f * (s.shades - 1)) * 4.f / (s.shades - 1);
            int index = qMin(3, int(quantized));
            result = mix(c.tone(index), c.tone(index + 1), qRound((quantized - index) * 100));
        }
        if (seam && qBlue(data[k]) < 210 && !strokes.empty() && strokes.at(ids[k]) &&
            qGray(data[k]) > 57) {
            int weight = s.internal ? 100 : (earth ? 86 : 79);
            QRgb ink = s.internal || s.parts.at(ids[k]).outlineOverride.isValid() || !s.adaptiveInk
                           ? strokes.at(ids[k])
                           : c.edge;
            result = mix(result, ink, weight);
        }
        return adjust(result);
    };
    QList<QRgb> buffer(n * n, 0);
    auto dst = buffer.data();
    for (int k = 0; k < n * n; k++)
        if (ids[k] >= 0)
            dst[k] = tone(k);
    // Remove isolated shading specks without touching eye glints, painted marks,
    // silhouettes, ID boundaries or intentionally dithered pixels.
    if (!s.dither)
        for (int y = 1; y < n - 1; y++)
            for (int x = 1; x < n - 1; x++) {
                int k = y * n + x;
                if (ids[k] < 0)
                    continue;
                auto same = [&](int j) { return ids[j] == ids[k] && data[j] == data[k]; };
                if (!same(k - 1) || !same(k + 1) || !same(k - n) || !same(k + n))
                    continue;
                auto a = dst[k - 1], b = dst[k + 1], c = dst[k - n], d = dst[k + n];
                if (a == b && (a == c || a == d))
                    dst[k] = a;
                else if (c == d && (c == a || c == b))
                    dst[k] = c;
            }
    if (!strokes.empty()) {
        for (int y = 0; y < n; y++)
            for (int x = 0; x < n; x++) {
                int k = y * n + x;
                if (ids[k] >= 0)
                    continue;
                int at = -1;
                for (int j = 1; j <= s.width && at < 0; j++) {
                    auto adjacent = [&](int i) {
                        if (ids[i] < 0 || !strokes.at(ids[i]))
                            return false;
                        at = i;
                        return true;
                    };
                    if ((x >= j && adjacent(k - j)) || (y >= j && adjacent(k - j * n)) ||
                        (x + j < n && adjacent(k + j)) || (y + j < n && adjacent(k + j * n)))
                        break;
                }
                if (at < 0)
                    continue;
                auto &part = s.parts.at(ids[at]);
                if (!s.adaptiveInk || part.outlineOverride.isValid()) {
                    dst[k] = strokes.at(ids[at]);
                    continue;
                }
                auto c = swatches(data[at]);
                dst[k] = adjust(mix(c.edge, c.shade, lum[at] > .55f ? 37 : lum[at] > .15f ? 15 : 0));
            }
    }
    std::copy(buffer.cbegin(), buffer.cend(), data);
}
} // namespace Wildlife
