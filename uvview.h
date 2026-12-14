#pragma once
#include "editor.h"
struct UVView : QWidget {
    Editor &e;
    QImage preview;
    QList<qint64> layers;
    QColor base;
    int zoom = 1;
    bool grid = true, down = false;
    QPoint last, pan, prev;
    bool panning = false;
    UVView(Editor &editor) : e(editor) {
        setMinimumSize(180, 180);
        setFocusPolicy(Qt::StrongFocus);
        setMouseTracking(true);
    }
    QRect area() const {
        int d = qMax(1, qMin(width(), height()) - 40) * zoom;
        return QRect((width() - d) / 2, (height() - d) / 2, d, d).translated(pan);
    }
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.fillRect(rect(), QColor("#19191b"));
        if (!e.valid() || e.part().group) {
            p.drawText(rect(), Qt::AlignCenter, "Selecciona una malla");
            return;
        }
        auto &part = e.part();
        auto &t = part.texture;
        auto a = area();
        auto keys = t.visibleLayers();
        if (preview.width() != t.size || base != part.color || keys != layers) {
            preview = t.flatten(part.color);
            base = part.color;
            layers = std::move(keys);
        }
        p.drawImage(a, preview);
        if (grid && a.width() / t.size >= 5) {
            p.setPen(QColor(0, 0, 0, 70));
            for (int i = 0; i <= t.size; i++) {
                int d = qRound(double(i) * a.width() / t.size);
                p.drawLine(a.x() + d, a.top(), a.x() + d, a.bottom());
                p.drawLine(a.left(), a.y() + d, a.right(), a.y() + d);
            }
        }
        p.setPen(Qt::white);
        p.drawText(8, 15, QString("%1   ·   %2 × %2   ·   %3×").arg(part.name).arg(t.size).arg(zoom));
    }
    int index(QPoint pt) {
        int n = e.part().texture.size;
        auto a = area();
        auto q = pt - a.topLeft();
        return a.contains(pt) ? (q.y() * n / a.height()) * n + q.x() * n / a.width() : -1;
    }
    void mousePressEvent(QMouseEvent *ev) override {
        if (ev->button() != Qt::LeftButton) {
            panning = true;
            prev = ev->pos();
            return;
        }
        if (!e.editable() || e.part().group)
            return;
        int k = index(ev->pos());
        if (k < 0)
            return;
        e.stop();
        setFocus();
        if (e.effect == 4 || e.effect == 9 || ev->modifiers() & Qt::ShiftModifier) {
            e.brush = QColor::fromRgb(e.part().texture.sample(k, e.part().color.rgb()));
            e.effect = 0;
            e.refresh();
            return;
        }
        e.begin("Textura 2D");
        e.stamped.clear();
        down = true;
        last = ev->pos();
        if (e.tool != Erase && (e.effect == 2 || e.effect == 3 || e.effect == 8)) {
            e.fillTexture(e.selected, k);
            finish();
            return;
        }
        e.dab(e.selected, k);
        e.updateViews();
    }
    void mouseMoveEvent(QMouseEvent *ev) override {
        if (panning) {
            pan += ev->pos() - prev;
            prev = ev->pos();
            update();
            return;
        }
        if (!down || !e.editable())
            return;
        QLineF l(last, ev->pos());
        int count = 1 + int(l.length() * qMax(1., double(e.part().texture.size) / area().width()));
        for (int i = 1; i <= count; i++) {
            int k = index(l.pointAt(double(i) / count).toPoint());
            if (k >= 0)
                e.dab(e.selected, k);
        }
        last = ev->pos();
        e.updateViews();
    }
    void finish() {
        down = false;
        e.finish();
        e.refresh();
    }
    void mouseReleaseEvent(QMouseEvent *) override {
        panning = false;
        if (down)
            finish();
    }
    void wheelEvent(QWheelEvent *ev) override {
        zoom = qBound(1, zoom + (ev->angleDelta().y() > 0 ? 1 : -1), 16);
        if (zoom == 1)
            pan = {};
        update();
    }
};
