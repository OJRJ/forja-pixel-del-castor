#pragma once
#include "wildlife.h"
namespace Illustration {
using Wildlife::mix;
enum Role {
    Other,
    Head,
    Chest,
    Body,
    Eye,
    Spark,
    Muzzle,
    Nose,
    Foot,
    Tail,
    Ear,
    Arm,
    Paw,
    Tooth,
    Inner
};
inline Role role(const QString &name) {
    static const QHash<QString, Role> parts = {
        {"cabeza", Head},   {"head", Head},    {"pecho", Chest},    {"chest", Chest},
        {"torso", Body},    {"body", Body},    {"cuerpo", Body},    {"ojo", Eye},
        {"eye", Eye},       {"brillo", Spark}, {"mejilla", Muzzle}, {"hocico", Muzzle},
        {"muzzle", Muzzle}, {"nariz", Nose},   {"nose", Nose},      {"pie", Foot},
        {"foot", Foot},     {"pata", Foot},    {"cola", Tail},      {"tail", Tail},
        {"oreja", Ear},     {"ear", Ear},      {"interior", Inner}, {"brazo", Arm},
        {"arm", Arm},       {"mano", Paw},     {"paw", Paw},        {"diente", Tooth}};
    static const QRegularExpression separator("[ ._:-]");
    return parts.value(name.toLower().section(separator, 0, 0), Other);
}
// Offsets operate on a transient copy of the posed mesh. Use character axes,
// so the far foot and the near paw exchange naturally on the return walk.
inline void pose(QList<V> &points, const Part &p, const InkSettings &a, float yaw) {
    if (points.isEmpty())
        return;
    Role r = role(p.name);
    if (r == Other) {
        // Untagged imports keep their joints together. A common shear moves
        // the upper silhouette forward without offsets between material groups.
        float amount = a.amount * .0001f * a.simplify;
        float lean = std::array<float, 5>{0, .024f, .075f, .035f, .055f}[a.pose];
        for (auto &v : points) {
            v[2] += lean * amount * v.y();
            v[1] *= 1 - .045f * amount;
        }
        return;
    }
    V center;
    for (auto v : points)
        center += v;
    center /= points.size();
    int side = p.pos.x() < 0 ? -1 : 1;
    if (p.name.endsWith(" I"))
        side = -1;
    const float factor = a.amount * .01f * (.35f + .0065f * a.simplify);
    float turn = std::abs(sin(qDegreesToRadians(yaw)));
    float lean = std::array<float, 5>{0, .04, .13, .07, .09}[a.pose];
    V scale(1, 1, 1), delta;
    switch (r) {
    case Body:
        scale = {.91f, .90f, .94f};
        delta = {0, .04f, 0};
        break;
    case Chest:
        scale = {.84f, .87f, .94f};
        break;
    case Head:
        scale = {1.01f, .91f, .97f};
        break;
    case Ear:
        scale = {1.12f, 1.11f, 1};
        delta = {side * .035f, .03f, .04f};
        break;
    case Inner:
        delta = {side * .035f, .03f, .065f};
        break;
    case Foot:
        scale = {1.11f, 1, 1.16f};
        delta = {side * (.055f + lean * .4f), 0, .15f + side * lean};
        break;
    case Arm:
        scale = {1.12f, .83f, 1.06f};
        delta = {-side * .015f, 0, .145f};
        break;
    case Paw:
        scale = {1.13f, 1, 1};
        delta = {-side * .05f, .055f, .21f};
        break;
    case Tail:
        scale = {.88f, 1.15f, 1.12f};
        delta = {0, .055f, -.115f};
        break;
    case Eye:
        scale = {1.13f, 1.06f, 1.12f};
        delta = {0, -.01f, .07f};
        break;
    case Spark:
        delta = {0, -.01f, .07f};
        break;
    case Muzzle:
        scale = {.96f, .88f, 1};
        delta = {0, .024f, .035f};
        break;
    case Tooth:
        scale = {.96f, .95f, 1};
        delta = {0, .03f, .05f};
        break;
    case Nose:
        delta = {0, .015f, .065f};
        break;
    default:
        break;
    }
    bool face = r == Head || r == Ear || r == Inner || r == Eye || r == Spark || r == Muzzle ||
                r == Tooth || r == Nose;
    if (face)
        delta += V(0, -.045f, lean + .035f * turn);
    for (auto &v : points) {
        V d = v - center;
        V offset = delta + d * scale - d;
        if (r == Head)
            offset[0] -= d.x() * d.y() * .145f;
        if (r == Body)
            offset[0] -= d.x() * d.y() * .12f;
        v += offset * factor;
    }
}
struct Ramp {
    QRgb shadow, base, light, ink;
};
inline Ramp colors(const Scene &s, QRgb c) {
    auto &a = s.art;
    auto w = Wildlife::ramp(c, false);
    Ramp out = {w.shade, w.base, w.light, w.edge};
    int red = qRed(c), g = qGreen(c), b = qBlue(c);
    if (red > g && g >= b && red - b >= 20) {
        if (red < 85)
            out = {0xff482331, 0xff683335, 0xff995047, 0xff301c29};
        else if (red < 143)
            out = {0xff613037, 0xff904735, 0xffbd6940, 0xff40212a};
        else if (red < 198)
            out = {0xff884030, 0xffbf6836, 0xffed9948, 0xff512531};
        else if (g < 188)
            out = {0xffaa5132, 0xffdb873e, 0xffffc660, 0xff612b2c};
        else if (g < 233)
            out = {0xffd88a4d, 0xffffd58a, 0xffffe9af, 0xff843e2f};
        else
            out = {0xffdda774, 0xfffff2cc, 0xfffffae4, 0xff764136};
    }
    if (qGray(c) < 38)
        out = {0xff271521, 0xff321b24, 0xff663039, 0xff281622};
    const bool cool = a.kind == 2 || a.kind == 4 || a.kind == 5;
    auto tune = [&](QRgb color, int level, int sat) {
        QColor h = QColor::fromRgb(color);
        int hue = h.hsvHue();
        if (hue >= 0) {
            int shift = (level == 0 ? (cool ? -36 : -10) : level == 2 ? 8 : 0);
            int offset = std::array<int, 7>{0, 4, -5, 0, 10, -9, 6}[a.kind];
            int value = level == 0 ? (cool ? -20 : 0) : 0;
            if (a.kind == 1 || a.kind == 5)
                value += level == 0 ? 28 : 14;
            h.setHsv(
                (hue + 360 + offset + shift * a.shift / 100) % 360,
                qBound(0, int(h.hsvSaturation() * sat * .0001 * s.saturation), 255),
                qBound(0, int((h.value() - 128) * s.contrast * .01) + 128 + s.brightness + value, 255));
        }
        return h.rgb();
    };
    return {tune(out.shadow, 0, a.shadowSat), tune(out.base, 1, a.midSat),
            tune(out.light, 2, a.lightSat), tune(out.ink, 0, a.shadowSat)};
}
inline void blend(QImage &dst, const QImage &src, int amount) {
    auto d = reinterpret_cast<QRgb *>(dst.bits());
    auto from = reinterpret_cast<const QRgb *>(src.constBits());
    for (int k = 0; k < dst.width() * dst.height(); k++)
        if (d[k] && from[k])
            d[k] = mix(from[k], d[k], amount);
        else if (amount < 50)
            d[k] = from[k];
}
inline void draw(const Scene &s, QImage &img, QList<int> &owners, QList<float> &depth,
                 const QList<float> &lum, const QList<QRgb> &strokes, QList<quint64> *cells,
                 QList<float> *lightMap) {
    const auto &a = s.art;
    const int n = img.width(), size = n * n;
    auto data = reinterpret_cast<QRgb *>(img.bits());
    auto id = owners.data();
    auto z = depth.data();
    QList<Role> roles;
    for (auto &p : s.parts)
        roles.append(role(p.name));
    auto part = roles.constData();
    QList<QRect> bounds(s.parts.size());
    auto hull = bounds.data();
    // Close one-cell notches and remove spurs, never eroding an eye, tooth or painted mark.
    QList<int> repair(size, -1);
    if (a.smooth > 20)
        for (int y = 1; y < n - 1; y++)
            for (int x = 1; x < n - 1; x++) {
                int k = y * n + x;
                int count = 0, src = -1, empty = -1;
                for (int q : {k - 1, k + 1, k - n, k + n}) {
                    if (id[q] >= 0) {
                        count++;
                        src = q;
                    } else
                        empty = q;
                }
                if (id[k] < 0 && count >= (a.smooth >= 60 ? 3 : 4))
                    repair[k] = src;
                if (id[k] >= 0 && count <= 1 && a.smooth >= 65 &&
                    (part[id[k]] == Body || part[id[k]] == Head || part[id[k]] == Other) &&
                    data[k] == s.parts[id[k]].color.rgb() && src >= 0 && id[src] == id[k])
                    repair[k] = empty;
            }
    for (int k = 0; k < size; k++) {
        int q = repair.at(k);
        if (q >= 0) {
            id[k] = id[q];
            z[k] = z[q];
            data[k] = data[q];
            if (cells)
                (*cells)[k] = cells->at(q);
            if (lightMap)
                (*lightMap)[k] = lightMap->at(q);
        }
        if (id[k] >= 0)
            hull[id[k]] |= QRect(k % n, k / n, 1, 1);
    }
    QList<quint8> level(size, 1), marks(size, 0);
    auto tone = level.data(), mark = marks.data();
    float dir = -s.light / 60.f;
    float inv = n * .213f * s.zoom;
    // Shade by local shape and contact. Coordinates move with each visible mass.
    for (int k = 0; k < size; k++) {
        int i = id[k];
        if (i < 0)
            continue;
        Role r = part[i];
        auto box = hull[i];
        int x = k % n, y = k / n;
        float u = (x - box.x() + .5f) / box.width(), v = (y - box.y() + .5f) / box.height();
        float xlight = dir >= 0 ? u : 1 - u;
        float step = .01f + a.block * .00125f;
        float slope = qRound((xlight - .5f) * std::abs(dir) / step) * step;
        float shape = v + slope * .65f;
        int local = x - box.x(), row = y - box.y();
        int unit = qMax(1, n / 64);
        int xx = local / unit, yy = row / unit;
        if (a.noise > 0)
            shape += a.noise * .0014f * ((xx / 3 + yy / 4 + i * 7) % 3 - 1);
        float shadow = .64f + a.simplify * .0015f;
        if (r == Head) {
            shadow = .78f;
            shape += qMax(0.f, xlight - .73f) * 1.35f;
        }
        if (r == Other) {
            // Large single-mesh imports also use relief to break up flat bands.
            float contact = 0;
            for (int q : {k - n, k - 1, k + 1}) {
                if (q < 0 || q >= size || id[q] != i || abs(q % n - x) > 1)
                    continue;
                contact = qMax(contact, (z[q] - z[k]) * inv);
            }
            if (contact > 1.6f)
                shape += .45f;
            shape += .24f * (.42f - lum[k]);
        }
        if (r == Body || r == Arm || r == Foot || r == Paw)
            shape += v < (.27f - slope * .45f) ? .84f : 0;
        if (r == Chest)
            shape = .14f + v * .56f + slope * .27f;
        if (r == Body && xlight > .72f)
            shape += .22f;
        if (r == Head && a.detail > 45) {
            int dx = xx - box.width() / unit * 2 / 3;
            if (dx >= 0 && dx <= 5 && yy > box.height() / unit / 2 && yy % 5 == 1)
                shape -= .14f;
        }
        if (r == Chest || r == Muzzle || r == Tooth)
            shadow = .87f;
        if (r == Tail || r == Paw)
            shadow = .60f;
        float vol = a.volume * .01f * (1 - a.simplify * .003f);
        shape = shape * (1 - vol) + (1 - lum[k]) * vol;
        shape = .44f + (shape - .44f) * s.strength * .01f;
        tone[k] = shape > shadow ? 0 : 1;
        if (a.tones == 3 && shape < .115f && v < .25f && xlight > .13f && xlight < .68f)
            tone[k] = 2;
        if (r == Eye || r == Nose)
            tone[k] = 0;
        if (r == Spark || r == Tooth)
            tone[k] = 1;
        if (a.detail >= 35 && data[k] == s.parts[i].color.rgb()) {

            if (r == Nose && v < .44f && u > .2f && u < .52f)
                mark[k] = 2;
            if (r == Head && a.detail > 58 && box.width() >= 14 * unit) {
                if ((yy == 2 && xx >= box.width() / unit / 3 && xx < box.width() / unit / 3 + 4) ||
                    (yy == 3 && xx == box.width() / unit / 3 - 1))
                    mark[k] = 2;
                if (yy == 4 && xx == box.width() / unit / 3 + 2)
                    mark[k] = 2;
                if (v > .56f && v < .73f && xlight > .7f && xlight < .88f && yy % 5 == 2)
                    mark[k] = 3;
            }
            if (a.detail > 70 && r == Tail && ((xx + yy) % 6 == 0 || (xx - yy + 60) % 6 == 0) &&
                v > .18 && v < .8)
                mark[k] = 3;
            if (a.detail > 65 && (r == Foot || r == Paw) && v > .61 && v < .89 && xx % 3 == 1 &&
                local > 0 && u < .8)
                mark[k] = 4;
            if (a.detail > 80 && r == Muzzle && v > .45 && v < .72 && xx % 4 == 1 && yy % 3 == 1)
                mark[k] = 3;
            if (r == Head && a.detail >= 72 && v > .51f && v < .67f && xlight > .67f && xlight < .82f &&
                yy % 5 == 1 && xx % 4 != 0)
                mark[k] = 2;
            if (r == Chest && v > .74f && u > .52f)
                mark[k] = 3;
            if (r == Other && a.detail >= 60 && v < .24f && xlight > .24f && xlight < .42f && yy == 2)
                mark[k] = 2;
        }
    }
    // Majority on the same material only. Remove small connected islands while retaining accents.
    if (a.clean > 0) {
        QList<quint8> copy = level;
        tone = level.data();
        auto prev = copy.constData();
        for (int y = 1; y < n - 1; y++)
            for (int x = 1; x < n - 1; x++) {
                int k = y * n + x;
                if (id[k] < 0)
                    continue;
                int votes[3] = {};
                for (int q : {k - 1, k + 1, k - n, k + n, k - 1 - n, k + 1 - n, k - 1 + n, k + 1 + n})
                    if (id[q] == id[k] && data[q] == data[k])
                        votes[prev[q]]++;
                for (int t = 0; t < 3; t++)
                    if (votes[t] >= 7 - a.clean / 30 && votes[t] > votes[prev[k]])
                        tone[k] = t;
            }
        QList<quint8> visited(size, 0);
        QList<int> group;
        for (int k = 0; k < size; k++) {
            if (id[k] < 0 || visited[k])
                continue;
            int border[3] = {};
            group.clear();
            group.append(k);
            visited[k] = 1;
            for (int j = 0; j < group.size(); j++) {
                int h = group.at(j);
                for (int q : {h - 1, h + 1, h - n, h + n}) {
                    if (q < 0 || q >= size || abs(q % n - h % n) > 1 || id[q] != id[k] ||
                        data[q] != data[k])
                        continue;
                    if (tone[q] != tone[k])
                        border[tone[q]]++;
                    else if (!visited[q]) {
                        visited[q] = 1;
                        group.append(q);
                    }
                }
            }
            if (group.size() <= a.clean / 24 * qMax(1, n / 64)) {
                int t = std::max_element(border, border + 3) - border;
                if (border[t])
                    for (int h : group)
                        tone[h] = t;
            }
        }
    }
    QHash<QRgb, Ramp> cache;
    auto get = [&](QRgb c) {
        auto f = cache.constFind(c);
        if (f != cache.cend())
            return f.value();
        auto ramp = colors(s, c);
        if (cache.size() < 4096)
            cache.insert(c, ramp);
        return ramp;
    };
    bool lined = !strokes.empty() && a.edge != 3 && a.line;
    QImage result(n, n, QImage::Format_ARGB32);
    result.fill(0);
    auto out = reinterpret_cast<QRgb *>(result.bits());
    for (int k = 0; k < size; k++) {
        int i = id[k], x = k % n, y = k / n;
        if (i < 0) {
            if (!lined)
                continue;
            for (int d = 1; d <= s.width && !out[k]; d++) {
                for (int q : {k + n * d, k + d, k - d, k - n * d}) {
                    if (q < 0 || q >= size || abs(q % n - x) > d || id[q] < 0 || !strokes[id[q]])
                        continue;
                    int j = id[q];
                    auto c = get(data[q]);
                    bool lit = q > k && q - k >= n ? true
                                                   : (q == k + d   ? dir >= 0
                                                      : q == k - d ? dir < 0
                                                                   : false);
                    if (a.edge == 2 && lit && a.selective > 0 && tone[q] > 0 && part[j] != Muzzle &&
                        part[j] != Eye && part[j] != Ear &&
                        (q - k >= n && x > hull[j].left() + hull[j].width() / 4 &&
                         x < hull[j].right() - hull[j].width() / 4))
                        continue;
                    bool custom = s.parts[j].outlineOverride.isValid() || !s.adaptiveInk;
                    QRgb ink = custom ? strokes[j] : c.ink;
                    int strength = a.edge == 1 ? 70 : 100;
                    if (lit && !custom)
                        strength -= a.selective * (a.edge == 0 ? 1 : 2) / 4;
                    out[k] = mix(c.base, ink, strength * a.line / 100);
                    break;
                }
            }
            continue;
        }
        auto c = get(data[k]);
        if (part[i] == Chest && data[k] == 0xfff7b965)
            c = get(0xffffd790);
        QRgb color = tone[k] == 0 ? c.shadow : tone[k] == 1 ? c.base : c.light;
        if (mark[k] == 1)
            color = 0xfffff5cf;
        if (mark[k] == 2)
            color = a.tones == 3 ? c.light : c.base;
        if (mark[k] == 3)
            color = c.shadow;
        if (mark[k] == 4)
            color = c.ink;
        if (part[i] == Tooth && x > 0 && id[k - 1] != i && id[k - 1] >= 0 && part[id[k - 1]] == Tooth)
            color = c.shadow;
        if (part[i] == Muzzle && y < n - 1 && id[k + n] >= 0 && part[id[k + n]] == Tooth)
            color = c.ink;
        if (part[i] == Spark && a.detail >= 35 && s.parts[i].parent >= 0 &&
            part[s.parts[i].parent] == Eye)
            color = get(s.parts[s.parts[i].parent].color.rgb()).shadow;
        if (lined && s.internal && strokes[i]) {
            for (int q : {k - 1, k + 1, k - n, k + n}) {
                if (q < 0 || q >= size || abs(q % n - x) > 1 || id[q] < 0 || id[q] == i)
                    continue;
                Role r = part[i], other = part[id[q]];
                if (r == Eye || r == Spark || r == Nose || r == Inner || r == Tooth || r == Muzzle ||
                    other == Spark ||
                    (r == Head && (other == Eye || other == Muzzle || other == Nose)) ||
                    (r == Body && other == Chest) || (r == Chest && other == Body))
                    continue;
                if ((z[q] - z[k]) * inv > .66f) {
                    auto ink =
                        s.parts[i].outlineOverride.isValid() || !s.adaptiveInk ? strokes[i] : c.ink;
                    color = mix(c.shadow, ink,
                                a.line *
                                    (a.edge == 0   ? 94
                                     : a.edge == 1 ? 33
                                                   : 68) /
                                    100);
                    break;
                }
            }
        }
        out[k] = color;
    }
    // One glint on each visible eye, even when its small 3D highlight is occluded.
    if (a.detail >= 35)
        for (int i = 0; i < s.parts.size(); i++)
            if (part[i] == Eye) {
                auto b = hull[i];
                if (b.width() < 2 || b.height() < 2)
                    continue;
                // Anchor the highlight to the nearest visible eye cell, not an
                // arbitrary subpixel triangle. Short eyebrows follow that same anchor.
                int x = b.left() + (b.width() - 1) / 3, y = b.top() + b.height() / 4;
                int best = -1, bestDistance = INT_MAX;
                for (int yy = b.top(); yy <= b.bottom(); yy++)
                    for (int xx = b.left(); xx <= b.right(); xx++) {
                        int k = yy * n + xx;
                        if (id[k] != i &&
                            !(id[k] >= 0 && part[id[k]] == Spark && s.parts[id[k]].parent == i))
                            continue;
                        int d = (xx - x) * (xx - x) + (yy - y) * (yy - y);
                        if (d < bestDistance) {
                            best = k;
                            bestDistance = d;
                        }
                    }
                if (best < 0)
                    continue;
                x = best % n;
                y = best / n;
                int unit = qMax(1, n / 64);
                if (a.detail >= 75 && b.width() >= 3 * unit && b.top() >= 2 * unit) {
                    for (int j = 0; j < 2 * unit; j++) {
                        int k = (b.top() - 2 * unit) * n + b.left() + j;
                        if (id[k] >= 0 && part[id[k]] == Head && data[k] == s.parts[id[k]].color.rgb())
                            out[k] = get(data[k]).shadow;
                    }
                }
                for (int dy = 0; dy < qMax(1, n / 64); dy++)
                    for (int dx = 0; dx < qMax(1, n / 64); dx++) {
                        if (x + dx >= n || y + dy >= n)
                            continue;
                        int k = (y + dy) * n + x + dx;
                        if ((id[k] == i || (id[k] >= 0 && part[id[k]] == Spark)) &&
                            data[k] == s.parts[id[k]].color.rgb())
                            out[k] = 0xfffff6d6;
                    }
            }
    img = result;
}
} // namespace Illustration
