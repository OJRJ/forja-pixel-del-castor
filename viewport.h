#pragma once
#include "editor.h"
#include "paintcache.h"

struct Canvas : QWidget {
    Editor &e;
    Scene &s;
    bool raw, grid = true, wire = false, solid = false, normals = false, snap = false, local = false,
              uniform = false;
    QColor bg = "#202122";
    M rotationBasis;
    QRect area;
    QList<int> ids;
    QList<quint64> cells;
    bool pixelated = false, automatic = false, compare = false;
    QPoint lastTouch{-1, -1};
    QImage visibleImage;
    PaintCache paintCache;
    bool previewMotion = false;
    QTimer settle;
    void moving() {
        if (!raw || !painting() || pixelated)
            return;
        previewMotion = true;
        settle.start(160);
    }

    QPointF hover{-1000, -1000};
    int painted = -1;
    bool painting() const { return e.workspace == 3 && e.surface && e.tool >= Pen; }
    void leaveEvent(QEvent *) override {
        hover = {-1000, -1000};
        update();
    }
    void stroke(QPointF pt) {
        if (painted < 0 || painted >= s.parts.size() || cells.size() != ids.size() || !n)
            return;
        auto &part = s.parts[painted];
        double factor = double(n) / area.width(), r = e.radius * factor;
        auto a = (start - area.topLeft()) * factor, b = (pt - area.topLeft()) * factor, d = b - a;
        if ((e.effect == 1 || e.textureSize) && e.tool == Pen) {
            int previous = -1;
            int steps = qMax(1, int(QLineF(a, b).length() * 2));
            for (int j = 0; j <= steps; j++) {
                auto q = a + d * (double(j) / steps);
                int x = q.x(), y = q.y();
                if (x >= 0 && y >= 0 && x < n && y < n && ids[y * n + x] == painted) {
                    int uv = int(quint32(cells.at(y * n + x)));
                    if (uv != previous) {
                        e.dab(painted, uv);
                        previous = uv;
                    }
                }
            }
            start = pt;
            e.updateViews();
            return;
        }
        int x0 = qMax(0, int(qMin(a.x(), b.x()) - r)), x1 = qMin(n - 1, int(qMax(a.x(), b.x()) + r));
        int y0 = qMax(0, int(qMin(a.y(), b.y()) - r)), y1 = qMin(n - 1, int(qMax(a.y(), b.y()) + r));
        for (int y = y0; y <= y1; y++)
            for (int x = x0; x <= x1; x++) {
                int k = y * n + x;
                if (ids[k] != painted)
                    continue;
                auto delta = QPointF(x + .5, y + .5) - a;
                delta -=
                    d * qBound(0.,
                               QPointF::dotProduct(delta, d) / qMax(.00001, QPointF::dotProduct(d, d)),
                               1.);
                double dist =
                    e.square ? qMax(fabs(delta.x()), fabs(delta.y())) : hypot(delta.x(), delta.y());
                if (dist > r)
                    continue;
                e.mark(painted, int(quint32(cells[k])),
                       e.hardness == 100 ? 1 : qMin(1., (r - dist) / (r * (1 - e.hardness * .01))));
            }
        start = pt;
        e.updateViews();
    }
    QList<M> world;
    M cam, base;
    QPointF origin, start;
    Pose initial;
    int drag = -1, n = 0, active = -1;
    QPainterPath handles[4];
    QMap<int, V> vertices;
    QList<QPair<QPolygonF, QPoint>> faces;
    float degrees = 0;
    Canvas(Editor &editor, bool original) : e(editor), s(e.s), raw(original) {
        setMinimumSize(180, 170);
        setMouseTracking(true);
        settle.setSingleShot(true);
        connect(&settle, &QTimer::timeout, this, [this] {
            previewMotion = false;
            update();
        });
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    }
    static V axis(int i) {
        V a;
        a[i] = 1;
        return a;
    }
    QPointF screen(V p) const { return area.topLeft() + cam.map(p).toPointF(); }
    QPointF project(V p) const { return cam.mapVector(p).toPointF(); }
    V unproject(QPointF delta) const { return cam.inverted().mapVector(V(delta)); }
    QPointF center(int i) const { return screen(world[i].map(V())); }
    int pick(QPointF pt) const {
        if (!area.contains(pt.toPoint()) || n <= 0)
            return -1;
        auto d = pt - area.topLeft();
        int x = int(d.x() * n / area.width()), y = int(d.y() * n / area.height());
        return ids.value(y * n + x, -1);
    }
    void cube(QPainter &p) {
        faces.clear();
        M m;
        m.rotate(-30, 1, 0, 0);
        m.rotate(38, 0, 1, 0);
        QPointF c(width() - 44, 47);
        for (int i = 0; i < 3; i++) {
            int sign = i == 0 ? -1 : i == 1 ? -1 : 1;
            QPolygonF face;
            for (QPoint q : QList<QPoint>{{-1, -1}, {1, -1}, {1, 1}, {-1, 1}}) {
                auto a = m.map(axis(i) * sign + axis((i + 1) % 3) * q.x() + axis((i + 2) % 3) * q.y());
                face << c + QPointF(a.x(), -a.y()) * 16;
            }
            QPoint dest = i == 0 ? QPoint(90, 0) : i == 1 ? QPoint(0, 90) : QPoint(0, 0);
            faces << qMakePair(face, dest);
            p.setPen(QColor("#171819"));
            p.setBrush(QColor(i == 0 ? "#676969" : i == 1 ? "#aaaead" : "#818584"));
            p.drawPolygon(face);
            p.setPen(Qt::white);
            p.drawText(face.boundingRect(), Qt::AlignCenter, QStringList{"X", "Y", "Z"}[i]);
        }
    }
    void gizmo(QPainter &p) {
        for (auto &h : handles)
            h = QPainterPath();
        if (!raw || !e.editable() || world.size() != s.parts.size())
            return;
        int i = e.selected;
        origin = center(i);
        int parent = e.part().parent;
        M basis = parent < 0 ? M() : world[parent];
        if (e.tool >= Vertex && e.tool <= Face) {
            M m = world[i];
            m.scale(s.pose(i, e.frame).size);
            auto &mesh = e.part().mesh;
            auto &ix = mesh.indices;
            p.setBrush(Qt::white);
            p.setPen(QPen(QColor(245, 245, 245, 125), .8));
            for (int k = 0; k < ix.size(); k += 3) {
                QPolygonF tri;
                for (int j = 0; j < 3; j++)
                    tri << screen(m.map(mesh.vertices[ix[k + j]]));
                if (e.tool == Vertex)
                    p.drawEllipse(tri.first(), 2, 2);
                else {
                    p.setBrush(Qt::NoBrush);
                    p.drawPolygon(tri);
                }
            }
            return;
        }
        if (e.tool != Move && e.tool != Rotate && e.tool != Scale && e.tool != Joint)
            return;
        if (e.tool == Scale || (e.tool == Rotate && local))
            basis = world[i];
        else if (e.tool == Rotate)
            basis = M();
        drawAxes(p, basis);
    }
    void drawAxes(QPainter &p, M basis) {
        double size = qBound(39., area.width() * .144, 88.);
        double factor = size / (area.width() * .213 * s.zoom);
        for (int j = 0; j < 3; j++) {
            QColor color(QStringList{"#fa6867", "#66d893", "#599eff"}[j]);
            QPainterPath path;
            if (e.tool == Rotate) {
                for (int k = 0; k <= 96; k++) {
                    double a = k * M_PI / 48;
                    auto u = axis((j + 1) % 3) * cos(a) + axis((j + 2) % 3) * sin(a);
                    auto pt = origin + project(basis.mapVector(u)) * factor;
                    if (k)
                        path.lineTo(pt);
                    else
                        path.moveTo(pt);
                }
            } else {
                QPointF diff = project(basis.mapVector(axis(j))) * factor;
                auto end = origin + diff;
                path.moveTo(origin);
                path.lineTo(end);
                p.setBrush(color);
                p.setPen(Qt::NoPen);
                if (e.tool == Scale)
                    p.drawRect(QRectF(end - QPointF(5, 5), QSizeF(10, 10)));
                else {
                    auto d = diff / qMax(1., std::hypot(diff.x(), diff.y()));
                    QPointF side(-d.y(), d.x());
                    p.drawPolygon(
                        QPolygonF{end + d * 5, end - d * 9 + side * 6, end - d * 9 - side * 6});
                }
            }
            p.setPen(QPen(QColor(0, 0, 0, 100), 5));
            p.setBrush(Qt::NoBrush);
            p.drawPath(path);
            p.setPen(QPen(drag == j || active == j ? Qt::white : color, 2.6));
            p.drawPath(path);
            QPainterPathStroker stroke;
            stroke.setWidth(15);
            handles[j] = stroke.createStroke(path);
        }
        if (e.tool != Rotate) {
            handles[3].addEllipse(origin, 8, 8);
            p.setBrush(Qt::white);
            p.setPen(QColor("#333333"));
            p.drawPath(handles[3]);
        } else if (drag >= 0 && drag < 3) {
            p.setPen(Qt::white);
            p.drawText(origin + QPointF(14, 16), QString::number(qRound(degrees)) + "°");
        }
    }
#include "rigview.inc"
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.fillRect(rect(), raw ? bg : QColor("#1b1c1d"));
        int d = qMin(width(), height()) - 22;
        if (!raw && d >= s.res)
            d = d / s.res * s.res;
        area = QRect((width() - d) / 2, (height() - d) / 2, d, d);
        cam = s.camera(d, s.angle);
        world = s.matrices(e.frame);
        if (raw) {
            p.setPen(QPen(QColor(170, 170, 170, 24), 1));
            if (grid)
                for (int i = -10; i <= 10; i++) {
                    p.drawLine(screen({float(i), -1.35, -10}), screen({float(i), -1.35, 10}));
                    p.drawLine(screen({-10, -1.35, float(i)}), screen({10, -1.35, float(i)}));
                }
        } else {
            p.save();
            p.setClipRect(area);
            for (int y = 0; y < d; y += 12)
                for (int x = 0; x < d; x += 12)
                    p.fillRect(area.x() + x, area.y() + y, 12, 12,
                               QColor(((x + y) / 12) % 2 ? "#343537" : "#3b3c3e"));
            if (e.onion) {
                p.setOpacity(.27);
                p.drawImage(area, s.render((e.frame + s.frames - 1) % s.frames, s.angle));
                p.setOpacity(1);
            }
            p.restore();
        }
        if (raw && e.rigging()) {
            drawRig(p);
            return;
        }
        Scene view = s;
        if (automatic) {
            view.art = {};
            view.look = 1;
            view.internal = false;
            view.castShadow = false;
            view.paint = {};
        }
        if (raw && solid)
            for (auto &p : view.parts)
                p.color = "#bcbdbd";
        bool movingView =
            raw && painting() && !pixelated && (e.playing || previewMotion || drag == 4 || drag == 8);
        bool cached = raw && painting() && !movingView && !pixelated;
        n = view.res =
            raw ? (cached ? 1024 : qMin(movingView ? 512 : 1000, int(d * devicePixelRatioF()))) : s.res;
        if (raw && e.workspace == 3 && e.unlit)
            view.strength = 0;
        if (pixelated && raw)
            n = view.res = s.res;
        visibleImage = {};
        QImage img;
        if (cached)
            img = paintCache.draw(view, e.frame, world, ids, cells);
        else {
            if (paintCache.side)
                paintCache.clear();
            img = view.render(e.frame, s.angle, &ids, raw && !pixelated,
                              raw && e.workspace == 3 && !movingView ? &cells : nullptr);
        }
        if ((raw && painting()) || (!raw && !automatic))
            visibleImage = img;
        if (raw && e.valid() && !painting()) {
            int sel = e.selected;
            for (int k = n; k < n * n - n; k++)
                if (ids[k] == sel &&
                    (ids[k - 1] != sel || ids[k + 1] != sel || ids[k + n] != sel || ids[k - n] != sel))
                    img.setPixel(k % n, k / n, qRgb(255, 200, 111));
        }
        p.drawImage(area, img);
        p.setRenderHint(QPainter::Antialiasing);
        if (raw && (wire || normals)) {
            for (int i = 0; i < world.size(); i++) {
                auto &part = s.parts.at(i);
                if (!part.visible)
                    continue;
                auto &mesh = part.mesh;
                auto m = world[i];
                m.scale(s.pose(i, e.frame).size);
                for (int j = 0; j < mesh.indices.size(); j += 3) {
                    auto v = [&](int k) { return m.map(mesh.vertices[mesh.indices[j + k]]); };
                    V a = v(0), b = v(1), c = v(2), mid = (a + b + c) / 3;
                    if (pick(screen(mid)) != i)
                        continue;
                    if (wire) {
                        p.setPen(QPen(QColor(255, 255, 255, 85), .6));
                        p.setBrush(Qt::NoBrush);
                        p.drawPolygon(QPolygonF{screen(a), screen(b), screen(c)});
                    }
                    if (normals) {
                        p.setPen(QColor("#95d9ac"));
                        p.drawLine(screen(mid), screen(mid + V::normal(b - a, c - a) * .08));
                    }
                }
            }
        }
        if (raw && e.bones) {
            for (int i = 0; i < world.size(); i++) {
                int par = s.parts[i].parent;
                p.setPen(QPen(QColor("#ffe4a1"), 2));
                if (par >= 0)
                    p.drawLine(center(i), center(par));
                p.setBrush(i == e.selected ? QColor("#ffc057") : QColor("#363638"));
                p.drawEllipse(center(i), 5, 5);
            }
        }
        gizmo(p);
        if (raw)
            cube(p);
        p.setPen(QColor("#d3d3d3"));
        if (raw && painting() && !movingView && pick(hover) >= 0) {
            p.setBrush(Qt::NoBrush);
            if (e.effect == 1 || e.textureSize) {
                int k = int((hover.y() - area.y()) * n / area.height()) * n +
                        int((hover.x() - area.x()) * n / area.width());
                if (k >= 0 && k < cells.size()) {
                    int id = ids[k];
                    int d = s.parts.at(id).texture.size;
                    int cell = quint32(cells[k]);
                    int r = e.effect == 1 ? 0 : e.radius;
                    p.save();
                    p.setPen(Qt::NoPen);
                    auto c = e.brush;
                    c.setAlpha(155);
                    p.setBrush(c);
                    const auto drawTexel = [&](int j) {
                        int x = j % n, y = j / n;
                        int uv = quint32(cells[j]), dx = uv % d - cell % d, dy = uv / d - cell / d;
                        if (dx * dx + dy * dy <= r * r)
                            p.drawRect(QRectF(area.left() + x * area.width() / double(n),
                                              area.top() + y * area.height() / double(n),
                                              area.width() / double(n) + .4,
                                              area.height() / double(n) + .4));
                    };
                    if (cached) {
                        for (int j : paintCache.pixels.at(id))
                            drawTexel(j);
                    } else
                        for (int j = 0; j < ids.size(); j++)
                            if (ids.at(j) == id)
                                drawTexel(j);
                    p.restore();
                }
            } else {
                p.setPen(QPen(Qt::black, 3));
                if (e.square)
                    p.drawRect(
                        QRectF(hover - QPointF(e.radius, e.radius), QSizeF(2 * e.radius, 2 * e.radius)));
                else
                    p.drawEllipse(hover, e.radius, e.radius);
                p.setPen(QPen(e.brush, 1.8));
                if (e.square)
                    p.drawRect(
                        QRectF(hover - QPointF(e.radius, e.radius), QSizeF(2 * e.radius, 2 * e.radius)));
                else
                    p.drawEllipse(hover, e.radius, e.radius);
                p.setPen(Qt::white);
            }
        }
        if (compare) {
            p.setPen(QColor("#efe3ca"));
            p.drawText(QRect(0, 4, width(), 24), Qt::AlignCenter,
                       raw          ? "Modelo 3D"
                       : automatic  ? "Píxel automático"
                       : s.art.kind ? "Artesanal"
                                    : "Resultado actual");
            return;
        }
        p.drawText(15, 23,
                   raw ? (painting() ? "Pintar en 3D" : "3D")
                       : QString("Pixel Art    %1 × %1").arg(s.res));
    }
    int hit(QPointF pt) {
        if (!raw)
            return -1;
        if (handles[3].contains(pt))
            return 3;
        for (int j = 0; j < 3; j++)
            if (handles[j].contains(pt))
                return j;
        return -1;
    }
    void paintPixel(QPointF pt) {
        if (!area.contains(pt.toPoint())) {
            lastTouch = {-1, -1};
            return;
        }
        auto d = pt - area.topLeft();
        QPoint here(qBound(0, int(d.x() * s.res / area.width()), s.res - 1),
                    qBound(0, int(d.y() * s.res / area.height()), s.res - 1));
        QString key = layer(s.clip, e.frame, s.angle, s.res);
        auto pixels = s.paint[key].toObject();
        QPoint from = drag == 5 && lastTouch.x() >= 0 ? lastTouch : here;
        QPoint diff = here - from;
        int count = qMax(1, qMax(abs(diff.x()), abs(diff.y())));
        for (int j = 1; j <= count; j++) {
            auto cell = from + diff * (double(j) / count);
            auto index = QString::number(cell.y() * s.res + cell.x());
            if (e.tool == Restore)
                pixels.remove(index);
            else
                pixels[index] = e.tool == Pen ? e.brush.name() : "#00000000";
        }
        lastTouch = here;
        if (pixels.isEmpty())
            s.paint.remove(key);
        else
            s.paint[key] = pixels;
        e.updateViews();
    }
    void chooseGeometry(QPointF pt) {
        auto &mesh = e.part().mesh;
        M m = world[e.selected];
        m.scale(initial.size);
        base = m;
        vertices.clear();
        float best = 1e9;
        int count = e.tool - Vertex + 1;
        for (int k = 0; k < mesh.indices.size(); k++) {
            QList<int> ids;
            QPointF sum;
            float depth = 0;
            for (int j = 0; j < count; j++) {
                int i = mesh.indices[k / 3 * 3 + (k + j) % 3];
                ids << i;
                auto u = m.map(mesh.vertices[i]);
                sum += screen(u);
                depth += cam.map(u).z();
            }
            float score = QLineF(sum / count, pt).length() - depth * .1;
            if (score < best) {
                best = score;
                vertices.clear();
                for (int i : ids)
                    vertices[i] = mesh.vertices[i];
            }
        }
    }
    void mousePressEvent(QMouseEvent *ev) override {
        setFocus(Qt::MouseFocusReason);
        e.stop();
        start = ev->position();
        degrees = 0;
        if (e.rigging() && e.guide >= 0) {
            if (raw && ev->button() == Qt::LeftButton)
                rigPress(ev);
            return;
        }
        if (ev->button() != Qt::LeftButton || ev->modifiers() & Qt::AltModifier) {
            drag = ev->modifiers() & Qt::ShiftModifier ? 8 : 4;
            e.begin("Cámara");
            return;
        }
        if (raw)
            for (auto &face : faces)
                if (face.first.containsPoint(start, Qt::OddEvenFill)) {
                    e.record();
                    s.angle = face.second.x();
                    s.pitch = face.second.y();
                    e.refresh();
                    return;
                }
        if (e.rigging()) {
            if (raw)
                rigPress(ev);
            return;
        }
        if (painting()) {
            if (!raw) {
                e.hint("Pinta en la vista 3D. Para editar solo este cuadro, elige Retoque 2D.");
                return;
            }
            if (previewMotion || (!pixelated && !paintCache.side)) {
                settle.stop();
                previewMotion = false;
                repaint();
            }
            painted = pick(start);
            if (painted < 0 || painted >= s.parts.size() || s.parts.at(painted).locked)
                return;
            if (e.onlySelected && painted != e.selected)
                return;
            int x = int((start.x() - area.x()) * n / area.width()),
                y = int((start.y() - area.y()) * n / area.height());
            int k = y * n + x;
            if (k < 0 || k >= cells.size())
                return;
            int uv = quint32(cells[k]);
            auto &p = s.parts.at(painted);
            if (e.effect == 13 && e.tool == Pen) {
                if (ev->modifiers() & Qt::ShiftModifier) {
                    e.cloneSource = p.texture.flatten(p.color);
                    e.cloneAnchor = {uv % p.texture.size, uv / p.texture.size};
                    e.hint("Origen guardado. Pinta en el destino.");
                    return;
                }
                if (e.cloneSource.isNull()) {
                    e.hint("Mayús + clic para elegir el origen del clonado.");
                    return;
                }
                e.cloneFresh = true;
            }
            if (ev->modifiers() & Qt::ShiftModifier ||
                (e.tool == Pen && (e.effect == 4 || e.effect == 9))) {
                e.brush = e.effect == 9 ? visibleImage.pixelColor(x, y)
                                        : QColor::fromRgb(p.texture.sample(uv, p.color.rgb()));
                e.effect = 0;
                e.refresh();
                return;
            }
            if (painted != e.selected || e.selection.size() != 1)
                e.select(painted);
            e.stamped.clear();
            e.begin((e.tool == Pen ? e.brushes()[e.effect] + " " : "Borrar pintura ") + e.part().name);
            if (e.tool == Pen && (e.effect == 2 || e.effect == 3 || e.effect == 8 || e.effect == 10)) {
                if (e.effect == 10) {
                    for (int j = 0; j < ids.size(); j++)
                        if (ids[j] == painted && (cells[j] >> 32) == (cells[k] >> 32))
                            e.mark(painted, quint32(cells[j]));
                } else
                    e.fillTexture(painted, uv);
                e.finish();
                e.refresh();
                return;
            }
            drag = 9;
            stroke(start);
            return;
        }
        if (!raw && e.tool >= Pen) {
            if (!area.contains(start.toPoint()))
                return;
            if ((ev->modifiers() & Qt::ShiftModifier) && !visibleImage.isNull()) {
                auto d = start - area.topLeft();
                auto color = visibleImage.pixelColor(
                    qBound(0, int(d.x() * visibleImage.width() / area.width()),
                           visibleImage.width() - 1),
                    qBound(0, int(d.y() * visibleImage.height() / area.height()),
                           visibleImage.height() - 1));
                if (color.alpha()) {
                    e.brush = color;
                    e.hint("Color elegido   " + color.name());
                    e.refresh();
                }
                return;
            }
            lastTouch = {-1, -1};
            drag = 5;
            e.begin("Pintar");
            paintPixel(start);
            return;
        }
        if (world.size() != s.parts.size())
            return;
        drag = hit(start);
        if (drag < 0) {
            int id = pick(start);
            if (raw && e.bones) {
                double best = 10;
                for (int i = 0; i < world.size(); i++) {
                    double d = QLineF(center(i), start).length();
                    if (d < best) {
                        id = i;
                        best = d;
                    }
                }
            }
            if (id < 0 || s.parts[id].locked)
                return;
            e.select(id);
            if (!raw)
                return;
            if (e.tool == Move || e.tool == Joint)
                drag = 3;
            if (e.tool >= Vertex && e.tool <= Face)
                drag = 6;
            if (e.tool == IK)
                drag = 7;
        }
        if (drag < 0 || !e.editable())
            return;
        initial = s.pose(e.selected, e.frame);
        origin = center(e.selected);
        base = e.part().parent < 0 ? M() : world[e.part().parent];
        rotationBasis = local ? world[e.selected] : M();
        if (drag == 6)
            chooseGeometry(start);
        if (drag == 7)
            goal = world[e.selected].map(V());
        QString name = e.tool == Rotate  ? "Rotar "
                       : e.tool == Scale ? "Escalar "
                       : drag == 6       ? "Geometría "
                       : drag == 7       ? "IK "
                                         : "Mover ";
        e.begin(name + e.part().name);
    }
    void abort() {
        if (raw && e.rigging()) {
            if (e.guide >= 0) {
                e.guide = -1;
                e.landmarks.clear();
                e.cancel();
            }
            e.drawing = e.binding = e.weightPaint = false;
            e.pendingLinks.clear();
            e.joints.clear();
            e.rigPanel();
            e.rigHint();
        }
        if (drag >= 0) {
            drag = -1;
            e.cancel();
        }
    }
    void keyPressEvent(QKeyEvent *ev) override {
        if (ev->key() == Qt::Key_Escape) {
            abort();
            return;
        }
        if (ev->matches(QKeySequence::Undo) || ev->matches(QKeySequence::Redo)) {
            e.history(ev->matches(QKeySequence::Undo));
            return;
        }
        QWidget::keyPressEvent(ev);
    }
    V goal;
    void solve(V target) {
        for (int step = 0; step < 7; step++) {
            int j = e.part().parent;
            for (int depth = 0; depth < 2 && j >= 0; depth++, j = s.parts[j].parent) {
                if (s.parts[j].locked)
                    continue;
                auto w = s.matrices(e.frame);
                V pivot = w[j].map(V());
                V a = w[e.selected].map(V()) - pivot, b = target - pivot;
                if (a.length() < .001 || b.length() < .001)
                    continue;
                auto parent = s.parts[j].parent;
                M inv = parent < 0 ? M() : w[parent].inverted();
                auto pose = s.pose(j, e.frame);
                pose.rot = (QQuaternion::rotationTo(inv.mapVector(a), inv.mapVector(b)) *
                            QQuaternion::fromEulerAngles(pose.rot))
                               .toEulerAngles();
                e.transform(j, pose);
            }
        }
    }
    void mouseMoveEvent(QMouseEvent *ev) override {
        auto pt = ev->position(), delta = pt - start;
        if (drag >= 10) {
            rigMove(pt);
            return;
        }
        if (raw && painting()) {
            hover = pt;
            update();
        }
        if (drag == 9) {
            stroke(pt);
            return;
        }
        if (drag == -1) {
            int next = hit(pt);
            if (next != active) {
                active = next;
                setCursor(active >= 0 ? Qt::OpenHandCursor : Qt::ArrowCursor);
                update();
            }
            return;
        }
        if (drag == 8) {
            s.target -= unproject(delta);
            start = pt;
        } else if (drag == 4) {
            s.angle = fmod(s.angle + delta.x() * .55, 360);
            s.pitch = qBound(-90., s.pitch + delta.y() * .55, 90.);
            start = pt;
        } else if (drag == 5) {
            paintPixel(pt);
            return;
        } else if (!e.editable())
            return;
        else if (drag == 6) {
            V offset = base.inverted().mapVector(unproject(delta));
            for (auto i : vertices.keys())
                e.part().mesh.vertices[i] = vertices[i] + offset;
        } else if (drag == 7)
            solve(goal + unproject(delta));
        else {
            Pose value = initial;
            auto along = [&](V v) {
                auto d = project(v);
                return QPointF::dotProduct(d, delta) / qMax(1., QPointF::dotProduct(d, d));
            };
            if (e.tool == Rotate && drag < 3) {
                QPointF a = start - origin, b = pt - origin;
                degrees =
                    qRadiansToDegrees(atan2(a.y() * b.x() - a.x() * b.y(), QPointF::dotProduct(a, b)));
                if (cam.mapVector(rotationBasis.mapVector(axis(drag))).z() < 0)
                    degrees = -degrees;
                if (std::abs(cam.mapVector(rotationBasis.mapVector(axis(drag))).z()) < .15)
                    degrees = delta.x() - delta.y();
                if (snap)
                    degrees = 15 * round(degrees / 15);
                value.rot =
                    (QQuaternion::fromAxisAndAngle(
                         base.inverted().mapVector(rotationBasis.mapVector(axis(drag))), degrees) *
                     QQuaternion::fromEulerAngles(initial.rot))
                        .toEulerAngles();
            } else if (e.tool == Scale) {
                if (drag == 3 || uniform)
                    value.size *= qBound(.02, exp((delta.x() - delta.y()) / 105.), 30.);
                else
                    value.size[drag] = qMax(.01f, float(initial.size[drag] +
                                                        along(world[e.selected].mapVector(axis(drag)))));
            } else if (drag == 3)
                value.pos += base.inverted().mapVector(unproject(delta));
            else
                value.pos[drag] += along(base.mapVector(axis(drag)));
            if (snap && (e.tool == Move || e.tool == Joint))
                for (int k = 0; k < 3; k++)
                    if (drag == 3 || drag == k)
                        value.pos[k] = initial.pos[k] + round((value.pos[k] - initial.pos[k]) * 10) / 10;
            e.transform(e.selected, value);
        }
        e.updateViews();
    }
    void mouseReleaseEvent(QMouseEvent *ev) override {
        if (drag >= 10) {
            if (drag == 11 && e.hasBone() &&
                (s.rig.bones.at(e.bone).b - s.rig.bones.at(e.bone).a).length() < .01) {
                drag = -1;
                e.cancel();
                return;
            }
            if (drag == 11 && e.rigSymmetry && e.hasBone() &&
                s.rig.opposite(s.rig.bones.at(e.bone).parent) >= 0)
                s.rig.mirror(e.bone);
            drag = -1;
            e.finish();
            e.refresh();
            e.rigHint();
            return;
        }
        if (drag == 9)
            stroke(ev->position());
        if (drag >= 0) {
            bool surfaceStroke = drag == 9;
            drag = -1;
            e.finish();
            if (surfaceStroke && e.paintedView)
                e.paintedView();
            else
                e.refresh();
        }
    }
    QTimer *wheel = nullptr;
    void wheelEvent(QWheelEvent *ev) override {
        if (e.rigging() && e.guide >= 0)
            return;
        if (!e.dragging)
            e.begin("Zoom");
        if (!wheel) {
            wheel = new QTimer(this);
            wheel->setSingleShot(true);
            connect(wheel, &QTimer::timeout, this, [this] {
                if (e.operation == "Zoom")
                    e.finish();
            });
        }
        wheel->start(350);
        s.zoom = qBound(.25, s.zoom * exp(ev->angleDelta().y() / 1050.), 4.);
        if (painting()) {
            moving();
            e.updateViews();
        } else
            e.refresh();
    }
};
