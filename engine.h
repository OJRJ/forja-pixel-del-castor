#pragma once
#include "texture.h"
#include <QtGui>
using V = QVector3D;
using M = QMatrix4x4;
using J = QJsonObject;
using A = QJsonArray;
inline A vec(V p) { return {p.x(), p.y(), p.z()}; }
inline V v(QJsonValue a) {
    auto t = a.toArray();
    return V(t.at(0).toDouble(), t.at(1).toDouble(), t.at(2).toDouble());
}
struct Mesh {
    bool operator==(const Mesh &) const = default;
    QList<V> vertices;
    QList<int> indices;
};
struct Pose {
    V pos, rot, size;
    M matrix() const {
        M m;
        m.translate(pos);
        m.rotate(QQuaternion::fromEulerAngles(rot));
        return m;
    }
    A data() const { return {vec(pos), vec(rot), vec(size)}; }
};
#include "rig.h"
struct Part {
    bool operator==(const Part &) const = default;
    QUuid uid = QUuid::createUuid();
    QString name;
    int parent = -1;
    V pos, rot, size = {1, 1, 1};
    QColor color = "#ac6437";
    bool outlineEnabled = true;
    QColor outlineOverride; // Invalid means inherit the scene color.
    bool visible = true, locked = false, group = false;
    Mesh mesh;
    J keys;
    Texture texture;
    int texel(int j, float a, float b) const {
        auto &ix = mesh.indices;
        auto &vs = mesh.vertices;
        V pt = vs[ix[j]] * (1 - a - b) + vs[ix[j + 1]] * a + vs[ix[j + 2]] * b;
        double u = .5 + atan2(pt.x(), pt.z()) / (2 * M_PI),
               v = .5 - atan2(pt.y(), hypot(pt.x(), pt.z())) / M_PI;
        switch (texture.projection) {
        case 1:
            v = .5 - .5 * pt.y();
            break;
        case 2:
            u = .5 + .5 * pt.x();
            v = .5 - .5 * pt.y();
            break;
        case 3: {
            V q(std::abs(pt.x()), std::abs(pt.y()), std::abs(pt.z()));
            int axis = q.x() > q.y() ? (q.x() > q.z() ? 0 : 2) : (q.y() > q.z() ? 1 : 2);
            float n = qMax(.0001f, q[axis]);
            u = (axis + .5 + .499 * pt[(axis + 1) % 3] / n) / 3;
            v = ((pt[axis] < 0) + .5 + .499 * pt[(axis + 2) % 3] / n) / 2;
            break;
        }
        case 4: {
            int cols = ceil(sqrt(ix.size() / 3.));
            int t = j / 3;
            u = (t % cols + a) / cols;
            v = (t / cols + b) / cols;
            break;
        }
        }
        int d = texture.size;
        return qBound(0, int(v * d), d - 1) * d + qBound(0, int(u * d), d - 1);
    }
    // Per-face texture cells indexed by triangle and barycentric coordinates.
    QHash<quint64, QRgb> paint3d;
    int density() const { return mesh.indices.size() < 120 ? 128 : 24; }
    quint64 cell(int triangle, float u, float v) const {
        int d = density();
        return (quint64(triangle) << 16) | (quint64(qBound(0, int(u * d), d - 1)) << 8) |
               qBound(0, int(v * d), d - 1);
    }
};
#include "inksettings.h"
struct Scene {
    InkSettings art;
    void illustrate(int kind) {
        art.preset(kind);
        if (kind) {
            look = 1;
            internal = true;
            lookPalette = false;
            if (outlineColor == QColor("#21151c"))
                adaptiveInk = true;
        }
    }
    void frameSprite(int index) {
        art.pose = qBound(0, index, 4);
        if (art.pose) {
            angle = std::array<int, 5>{0, -31, -63, -24, -45}[art.pose];
            pitch = std::array<int, 5>{0, 15, 17, 39, 30}[art.pose];
        }
    }
    bool operator==(const Scene &) const = default;
    QList<Part> parts;
    Rig rig;
    J rigBackup;
    void generateRig(int type);
    void guided(const QMap<int, V> &points);
    QList<V> bindPoints(int i) const;
    QList<M> objectMatrices(int frame) const;
    int res = 64, frames = 8, fps = 10, dirs = 8;
    float angle = 0, pitch = 30, zoom = 1;
    QColor outlineColor;
    bool outline = true, quant = true, dither = false;
    QString clip = "Walk";
    QList<QColor> palette;
    J paint, clips, styles, markers, variants, locks;
    void replacePalette(QList<QColor> colors) {
        for (auto c : palette)
            if (locks.contains(c.name()) && !colors.contains(c))
                colors.prepend(c);
        palette = colors.mid(0, 256);
    }
    V target;
    float easeIn = 0, easeOut = 1;
    bool smooth = false, internal = false, transpose = false, transparent = true;
    int shades = 4, brightness = 0, contrast = 100, saturation = 100, limit = 256, noise = 8, width = 1,
        light = -30, strength = 100, pattern = 0;
    QStringList names() const;
    static bool safe(QString);
    Pose pose(int i, int frame) const;
    QList<M> matrices(int frame) const;
    M camera(int n, float yaw) const;
    J style() const;
    void apply(J);
    Scene();
    void beaver();
    void add(QString shape);
    bool loadModel(QString path);
    QImage render(int frame, float yaw, QList<int> *ids = nullptr, bool raw = false,
                  QList<quint64> *cells = nullptr, QList<float> *lightMap = nullptr,
                  QList<float> *depthMap = nullptr) const;
    J json() const;
    bool read(J);
    int look = 0, shadowOpacity = 32;
    bool adaptiveInk = true, lookPalette = false, castShadow = false;
    QString exportSheet(QString dir, bool loose = false) const;
};
QString layer(QString, int, float, int);
