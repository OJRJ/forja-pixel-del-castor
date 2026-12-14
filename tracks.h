#pragma once
#include "editor.h"

struct Tracks : QWidget {
    Editor &e;
    using Cell = QPair<int, int>;
    QSet<Cell> chosen;
    QMap<Cell, A> buffer;
    int step = 42, anchor = -1, offset = 0;
    static constexpr int nameWidth = 148, heightRow = 25;
    std::function<void(int)> seek;
    Tracks(Editor &ed) : e(ed) {
        setFocusPolicy(Qt::StrongFocus);
        setToolTip("Arrastra rombos para mover claves. Mayús selecciona varias. Doble clic para añadir "
                   "o quitar.");
    }
    int col(int x) const { return (x - nameWidth) / step; }
    int rows() const { return e.rigging() ? e.s.rig.bones.size() : e.s.parts.size(); }
    J keys(int i) const { return e.rigging() ? e.s.rig.bones.at(i).keys : e.s.parts.at(i).keys; }
    void write(int i, int f, A a) {
        if (e.rigging())
            e.rigKey(i, f, a);
        else
            e.key(i, f, a);
    }
    A key(Cell cell) const {
        if (cell.first < 0 || cell.first >= rows())
            return {};
        return keys(cell.first).value(e.s.clip).toObject().value(QString::number(cell.second)).toArray();
    }
    void sizeToFit() {
        resize(nameWidth + step * e.s.frames + 12, heightRow * (rows() + 1));
        update();
    }
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.fillRect(rect(), QColor("#1d1e20"));
        for (int i = 0; i < rows(); i++) {
            int y = (i + 1) * heightRow;
            p.fillRect(0, y, width(), heightRow - 1,
                       QColor((e.rigging() ? e.bone : e.selected) == i ? "#3c3931" : "#252628"));
            p.setPen(QColor("#dddddd"));
            p.drawText(QRect(10, y, nameWidth - 12, heightRow), Qt::AlignVCenter,
                       p.fontMetrics().elidedText(
                           (e.rigging() ? e.s.rig.bones.at(i).name : e.s.parts.at(i).name),
                           Qt::ElideRight, nameWidth - 18));
        }
        for (int f = 0; f < e.s.frames; f++) {
            int x = nameWidth + f * step;
            p.setPen(QColor("#38393b"));
            p.drawLine(x, 0, x, height());
            bool marked = e.s.markers.value(e.s.clip).toObject().contains(QString::number(f));
            if (e.frame == f || marked)
                p.fillRect(x + 1, 0, step - 1, heightRow, QColor(e.frame == f ? "#eac07c" : "#8a6134"));
            p.setPen(e.frame == f ? Qt::black : Qt::white);
            p.drawText(QRect(x, 0, step, heightRow), Qt::AlignCenter, QString::number(f + 1));
            if (e.frame == f) {
                p.setPen(QColor("#eac07c"));
                p.drawLine(x + step / 2, heightRow, x + step / 2, height());
            }
        }
        for (int i = 0; i < rows(); i++) {
            for (auto name : keys(i).value(e.s.clip).toObject().keys()) {
                int f = name.toInt();
                bool on = chosen.contains({i, f});
                if (on)
                    f += offset;
                if (f >= e.s.frames)
                    continue;
                QPoint c(nameWidth + step * f + step / 2, heightRow * (i + 1) + heightRow / 2);
                p.save();
                p.translate(c);
                p.rotate(45);
                p.fillRect(-5, -5, 10, 10, on ? QColor("#ffbe58") : QColor("#eeeeee"));
                p.restore();
            }
        }
    }
    void copy() {
        buffer.clear();
        for (auto c : chosen)
            if (!key(c).empty())
                buffer[c] = key(c);
    }
    void paste(int shift, bool move = false) {
        if (buffer.empty())
            return;
        for (auto c : buffer.keys())
            if (c.first >= rows() || c.second + shift < 0 || c.second + shift >= e.s.frames ||
                (e.rigging() ? e.s.rig.bones.at(c.first).locked : e.s.parts.at(c.first).locked))
                return;
        e.record();
        if (move)
            for (auto c : buffer.keys())
                write(c.first, c.second, {});
        chosen.clear();
        for (auto c : buffer.keys()) {
            write(c.first, c.second + shift, buffer[c]);
            chosen.insert({c.first, c.second + shift});
        }
        e.refresh();
    }
    void drop() {
        e.record();
        for (auto c : chosen)
            if (c.first < rows())
                write(c.first, c.second, {});
        chosen.clear();
        e.refresh();
    }
    void keyPressEvent(QKeyEvent *ev) override {
        if (ev->matches(QKeySequence::Copy))
            copy();
        else if (ev->matches(QKeySequence::Paste) && !buffer.empty()) {
            int first = 120;
            for (auto c : buffer.keys())
                first = qMin(first, c.second);
            paste(e.frame - first);
        } else if (ev->key() == Qt::Key_D) {
            copy();
            paste(1);
        } else
            QWidget::keyPressEvent(ev);
    }
    Cell cell(QPoint pt) { return {pt.y() / heightRow - 1, col(pt.x())}; }
    void mousePressEvent(QMouseEvent *ev) override {
        e.stop();
        auto c = cell(ev->pos());
        if (c.first >= 0 && c.first < rows())
            (e.rigging() ? e.chooseBone : e.select)(c.first);
        if (ev->pos().x() < nameWidth || c.second >= e.s.frames)
            return;
        seek(c.second);
        if (!(ev->modifiers() & Qt::ShiftModifier) && !chosen.contains(c))
            chosen.clear();
        if (!key(c).empty()) {
            chosen.insert(c);
            anchor = c.second;
        }
        update();
    }
    void mouseMoveEvent(QMouseEvent *ev) override {
        int f = qBound(0, col(ev->pos().x()), e.s.frames - 1);
        if (anchor >= 0) {
            offset = f - anchor;
            update();
        } else
            seek(f);
    }
    void mouseReleaseEvent(QMouseEvent *) override {
        int delta = offset;
        offset = 0;
        anchor = -1;
        if (delta) {
            copy();
            paste(delta, true);
        }
        update();
    }
    void mouseDoubleClickEvent(QMouseEvent *ev) override {
        auto c = cell(ev->pos());
        if (c.first < 0 || c.first >= rows() || c.second >= e.s.frames || ev->pos().x() < nameWidth)
            return;
        e.record();
        write(c.first, c.second,
              key(c).empty() ? (e.rigging() ? e.s.rig.bones.at(c.first).sample(e.s.clip, c.second)
                                            : e.s.pose(c.first, c.second))
                                   .data()
                             : A{});
        e.refresh();
    }
};

struct Compass : QWidget {
    Editor &e;
    int solo = -1, count = 8;
    QColor field = "#242424";
    QImage texture;
    static constexpr int yaw[8] = {180, 135, 90, 45, 0, 315, 270, 225};
    Compass(Editor &ed) : e(ed) {
        setMinimumSize(170, 120);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
        setToolTip("Haz clic en una vista para ampliarla. Otro clic vuelve al conjunto.");
    }
    QRect cell(int i) const {
        if (solo >= 0)
            return rect();
        int cols = count < 4 ? 1 : count == 4 ? 2 : 4, rows = count / cols;
        return {i % cols * width() / cols, i / cols * height() / rows, width() / cols, height() / rows};
    }
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        for (int i = 0; i < count; i++) {
            if (solo >= 0 && solo != i)
                continue;
            QRect r = cell(i);
            p.fillRect(r.adjusted(1, 1, -1, -1), field);
            if (!texture.isNull())
                p.drawImage(r.adjusted(1, 1, -1, -1), texture);
            int d = qMin(r.width(), r.height() - 19);
            float angle = count == 8 ? yaw[i] : 180 - i * 360.f / count;
            auto image = e.s.render(e.frame, angle);
            p.drawImage(QRect(r.center().x() - d / 2, r.top(), d, d), image);
            p.setPen(Qt::white);
            p.drawText(r.adjusted(0, 0, 0, -3), Qt::AlignHCenter | Qt::AlignBottom,
                       count != 8 ? QString::number(angle) + "°"
                                  : QStringList{"N", "NE", "E", "SE", "S", "SO", "O", "NO"}[i]);
        }
    }
    void mousePressEvent(QMouseEvent *ev) override {
        if (solo >= 0)
            solo = -1;
        else
            for (int i = 0; i < count; i++)
                if (cell(i).contains(ev->pos())) {
                    solo = i;
                    break;
                }
        update();
    }
};
struct Tree : QTreeWidget {
    std::function<void(int)> relocate;
    void dropEvent(QDropEvent *ev) override {
        auto target = itemAt(ev->position().toPoint());
        int id = target ? target->data(0, Qt::UserRole).toInt() : -1;
        ev->ignore();
        QTimer::singleShot(0, this, [this, id] { relocate(id); });
    }
};

struct CurveEditor : QWidget {
    Editor &e;
    int active = -1;
    CurveEditor(Editor &ed) : e(ed) { setMinimumHeight(125); }
    QPointF point(int i) const {
        double v = e.s.smooth ? (i ? e.s.easeOut : e.s.easeIn) : (i + 1) / 3.;
        return {10 + (width() - 20) * (i + 1) / 3., 10 + (height() - 20) * (1 - v)};
    }
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.fillRect(rect(), QColor("#171819"));
        QPointF start(10, height() - 10), end(width() - 10, 10);
        QPainterPath path(start);
        path.cubicTo(point(0), point(1), end);
        p.setPen(QPen(QColor("#ecc17a"), 2));
        p.drawPath(path);
        p.setPen(QColor("#888888"));
        p.drawLine(start, point(0));
        p.drawLine(end, point(1));
        p.setBrush(Qt::white);
        for (int i : {0, 1})
            p.drawEllipse(point(i), 5, 5);
    }
    void mousePressEvent(QMouseEvent *ev) override {
        active = ev->position().x() > width() / 2;
        e.begin("Curva");
        e.s.smooth = true;
        mouseMoveEvent(ev);
    }
    void mouseMoveEvent(QMouseEvent *ev) override {
        if (active < 0)
            return;
        (active ? e.s.easeOut : e.s.easeIn) =
            qBound(0., 1 - (ev->position().y() - 10) / (height() - 20), 1.);
        update();
        e.updateViews();
    }
    void mouseReleaseEvent(QMouseEvent *) override {
        active = -1;
        e.finish();
        e.refresh();
    }
};
