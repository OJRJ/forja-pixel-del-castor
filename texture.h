#pragma once
#include <QtGui>
struct PaintLayer {
    QString name = "Detalles";
    QImage image, mask;
    int opacity = 100, blend = 0;
    bool visible = true, locked = false, alpha = false;
    bool operator==(const PaintLayer &) const = default;
    static QStringList modes() {
        return {"Normal", "Multiplicar", "Trama", "Superponer", "Oscurecer", "Aclarar", "Añadir"};
    }
    static QString png(const QImage &img) {
        if (img.isNull())
            return {};
        QByteArray bytes;
        QBuffer buf(&bytes);
        buf.open(QIODevice::WriteOnly);
        img.save(&buf, "PNG");
        return QString::fromLatin1(bytes.toBase64());
    }
    QJsonObject json() const {
        return {{"name", name},   {"png", png(image)},  {"mask", png(mask)}, {"opacity", opacity},
                {"blend", blend}, {"visible", visible}, {"locked", locked},  {"alpha", alpha}};
    }
    bool read(QJsonObject j, int n) {
        name = j["name"].toString();
        blend = qBound(0, j["blend"].toInt(), 6);
        opacity = qBound(0, j["opacity"].toInt(100), 100);
        visible = j["visible"].toBool(true);
        locked = j["locked"].toBool();
        alpha = j["alpha"].toBool();
        auto decode = [&](QString key, QImage &out) {
            QByteArray bytes = QByteArray::fromBase64(j[key].toString().toLatin1());
            QBuffer buf(&bytes);
            buf.open(QIODevice::ReadOnly);
            QImageReader reader(&buf, "PNG");
            if (reader.size() != QSize(n, n))
                return false;
            out = reader.read().convertToFormat(QImage::Format_ARGB32);
            return !out.isNull();
        };
        return decode("png", image) && (j["mask"].toString().isEmpty() || decode("mask", mask));
    }
};
struct Texture {
    int size = 128, active = 0, projection = 0;
    QList<PaintLayer> layers;
    bool operator==(const Texture &) const = default;
    void add(QString name) {
        PaintLayer l;
        l.name = name;
        l.image = QImage(size, size, QImage::Format_ARGB32);
        l.image.fill(0);
        layers << l;
        active = layers.size() - 1;
    }
    void resize(int n) {
        for (auto &l : layers) {
            l.image = l.image.scaled(n, n);
            if (!l.mask.isNull())
                l.mask = l.mask.scaled(n, n);
        }
        size = n;
    }
    QJsonObject json() const {
        QJsonArray list;
        for (auto &l : layers)
            list.append(l.json());
        return {{"size", size}, {"active", active}, {"uv", projection}, {"layers", list}};
    }
    bool read(QJsonObject j) {
        size = j["size"].toInt(128);
        if (size < 8 || size > 1024)
            return false;
        projection = qBound(0, j["uv"].toInt(), 4);
        for (auto a : j["layers"].toArray()) {
            PaintLayer l;
            if (!l.read(a.toObject(), size))
                return false;
            layers << l;
        }
        active = qBound(0, j["active"].toInt(), qMax(0, int(layers.size()) - 1));
        return true;
    }
    QList<qint64> visibleLayers() const {
        QList<qint64> keys;
        for (const auto &l : layers)
            if (l.visible && l.opacity)
                keys << l.image.cacheKey() << l.mask.cacheKey() << l.opacity << l.blend;
        return keys;
    }
    QRgb sample(int k, QRgb base) const {
        for (const auto &l : layers) {
            if (!l.visible || !l.opacity)
                continue;
            QRgb c = reinterpret_cast<const QRgb *>(l.image.constBits())[k];
            if (!qAlpha(c))
                continue;
            int a = qAlpha(c) * l.opacity / 100;
            if (!l.mask.isNull())
                a = a * qRed(reinterpret_cast<const QRgb *>(l.mask.constBits())[k]) / 255;
            auto channel = [&](int b, int f) {
                int r = f;
                switch (l.blend) {
                case 1:
                    r = b * f / 255;
                    break;
                case 2:
                    r = 255 - (255 - b) * (255 - f) / 255;
                    break;
                case 3:
                    r = b < 128 ? 2 * b * f / 255 : 255 - 2 * (255 - b) * (255 - f) / 255;
                    break;
                case 4:
                    r = qMin(b, f);
                    break;
                case 5:
                    r = qMax(b, f);
                    break;
                case 6:
                    r = qMin(255, b + f);
                    break;
                }
                return (r * a + b * (255 - a) + 127) / 255;
            };
            base = qRgb(channel(qRed(base), qRed(c)), channel(qGreen(base), qGreen(c)),
                        channel(qBlue(base), qBlue(c)));
        }
        return base;
    }
    QImage flatten(QColor base) const {
        QImage out(size, size, QImage::Format_ARGB32);
        auto dst = reinterpret_cast<QRgb *>(out.bits());
        for (int k = 0; k < size * size; k++)
            dst[k] = sample(k, base.rgb());
        return out;
    }
};
