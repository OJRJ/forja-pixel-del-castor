#pragma once
#include "engine.h"

// Retain only the last projection. A stroke changes colors, not coverage,
// projected triangle IDs, UV coordinates or lighting.
struct PaintCache {
    struct Surface {
        QUuid id;
        Mesh mesh;
        M matrix;
        V scale;
        bool visible;
        int size, projection;
        QHash<quint64, QRgb> legacy;
        bool operator==(const Surface &) const = default;
    };
    struct Appearance {
        QRgb color;
        QList<qint64> layers;
        bool operator==(const Appearance &) const = default;
    };
    QImage image;
    QList<Surface> geometry;
    QList<Appearance> colors;
    QList<QList<int>> pixels;
    QList<float> intensity;
    M camera;
    Rig lastRig;
    QString lastClip;
    int lastFrame = -1;
    int light = 0, strength = 0, side = 0;
    void clear() { *this = PaintCache{}; }
    QImage draw(const Scene &s, int frame, const QList<M> &world, QList<int> &ids,
                QList<quint64> &cells) {
        QList<Surface> current;
        QList<Appearance> appearance;
        current.reserve(s.parts.size());
        appearance.reserve(s.parts.size());
        for (int i = 0; i < s.parts.size(); i++) {
            const auto &p = s.parts[i];
            current.append(Surface{p.uid, p.mesh, world[i], s.pose(i, frame).size, p.visible,
                                   p.texture.size, p.texture.projection, p.paint3d});
            Appearance a{p.color.rgb(), p.texture.visibleLayers()};
            appearance.append(std::move(a));
        }
        // Legacy paint uses triangle barycentrics unavailable in the UV buffer.
        bool legacyChanged = false;
        for (int i = 0; i < current.size() && i < colors.size(); ++i)
            if (!current.at(i).legacy.isEmpty() && appearance.at(i) != colors.at(i))
                legacyChanged = true;
        M view = s.camera(s.res, s.angle);
        if ((s.rig != lastRig || (!s.rig.skins.empty() && (lastFrame != frame || lastClip != s.clip))) ||
            side != s.res || camera != view || light != s.light || strength != s.strength ||
            legacyChanged || current != geometry) {
            lastRig = s.rig;
            lastFrame = frame;
            lastClip = s.clip;
            camera = view;
            side = s.res;
            light = s.light;
            strength = s.strength;
            geometry = std::move(current);
            image = s.render(frame, s.angle, &ids, true, &cells, &intensity);
            pixels.clear();
            pixels.resize(s.parts.size());
            auto lists = pixels.data();
            auto owners = ids.constData();
            for (int j = 0; j < ids.size(); j++)
                if (owners[j] >= 0)
                    lists[owners[j]].append(j);
        } else {
            QRgb *data = nullptr;
            for (int i = 0; i < appearance.size(); i++) {
                if (appearance.at(i) == colors.at(i))
                    continue;
                if (!data)
                    data = reinterpret_cast<QRgb *>(image.bits());
                const auto &p = s.parts[i];
                for (int j : pixels.at(i)) {
                    QRgb rgb = p.texture.sample(quint32(cells.at(j)), p.color.rgb());
                    float f = intensity.at(j);
                    data[j] = qRgb(qMin(255, int(qRed(rgb) * f)), qMin(255, int(qGreen(rgb) * f)),
                                   qMin(255, int(qBlue(rgb) * f)));
                }
            }
        }
        colors = std::move(appearance);
        return image;
    }
};
