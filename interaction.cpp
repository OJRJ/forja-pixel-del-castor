#include "viewport.h"
#include <QtTest/QTest>
int main(int argc, char **argv) {
    QApplication app(argc, argv);
    Editor e;
    e.s.beaver();
    Canvas w(e, true);
    e.stop = [] {};
    e.updateViews = e.refresh = [&] { w.repaint(); };
    e.select = [&](int i) {
        e.selected = i;
        w.repaint();
    };
    w.resize(640, 640);
    w.show();
    app.processEvents();
    QPoint pt;
    for (int y = 0; y < 640; y++)
        for (int x = 0; x < 640; x++)
            if (w.pick({double(x), double(y)}) == 2) {
                pt = QPoint(x, y);
                break;
            }
    QTest::mouseClick(&w, Qt::LeftButton, {}, pt);
    if (e.selected != 2)
        return 21;
    for (auto t : {Move, Rotate, Scale}) {
        e.tool = t;
        w.repaint();
        auto original = e.s.pose(2, 0);
        QPoint from = w.origin.toPoint();
        if (t == Rotate) {
            bool found = false;
            for (int y = 1; y < w.height() && !found; y++)
                for (int x = 1; x < w.width(); x++)
                    if (w.hit(QPoint(x, y)) == 2) {
                        from = QPoint(x, y);
                        found = true;
                        break;
                    }
            if (!found)
                return 22;
        }
        QTest::mousePress(&w, Qt::LeftButton, {}, from);
        QTest::mouseMove(&w, from + QPoint(55, 10));
        QTest::mouseRelease(&w, Qt::LeftButton, {}, from + QPoint(55, 10));
        auto now = e.s.pose(2, 0);
        if (now.data() == original.data())
            return 23 + t;
    }
    e.s = Scene();
    e.s.beaver();
    e.workspace = 3;
    e.tool = Pen;
    e.brush = QColor("#502a24");
    e.radius = 18;
    w.repaint();
    auto base = e.s;
    auto center = w.center(2).toPoint();
    int index = e.stack.index();
    QTest::mousePress(&w, Qt::LeftButton, {}, center);
    QTest::mouseMove(&w, center + QPoint(20, 0));
    QTest::mouseRelease(&w, Qt::LeftButton, {}, center + QPoint(20, 0));
    if (e.s.parts[2].texture.layers.empty() || e.stack.index() != index + 1)
        return 41;
    for (int i = 0; i < e.s.parts.size(); i++)
        if (i != 2 && !e.s.parts[i].texture.layers.empty())
            return 42;
    if (e.s.render(0, 0) == base.render(0, 0) || e.s.render(3, 45) == base.render(3, 45) ||
        e.s.render(0, 180) != base.render(0, 180))
        return 43;
    auto checkCache = [&] {
        w.repaint();
        Scene ref = e.s;
        ref.res = 1024;
        if (e.unlit)
            ref.strength = 0;
        return w.visibleImage == ref.render(e.frame, ref.angle, nullptr, true);
    };
    if (!checkCache())
        return 80;
    Scene saved;
    if (!saved.read(QJsonDocument::fromJson(QJsonDocument(e.s.json()).toJson()).object()) ||
        saved.render(3, 45) != e.s.render(3, 45))
        return 44;
    e.history(true);
    if (!checkCache() || e.s != base)
        return 45;
    e.history(false);
    if (!checkCache() || e.s.parts[2].texture.layers.empty())
        return 46;
    e.tool = Erase;
    e.radius = 50;
    QTest::mouseClick(&w, Qt::LeftButton, {}, center);
    if (e.s.render(0, 0) != base.render(0, 0))
        return 47;
    e.history(true);
    auto paintObject = [&](int id, int yaw) {
        e.tool = Pen;
        e.s.angle = yaw;
        e.radius = 4;
        w.repaint();
        QPoint target;
        double best = 1e9;
        for (int y = 0; y < w.height(); y++)
            for (int x = 0; x < w.width(); x++) {
                if (w.pick(QPoint(x, y)) != id)
                    continue;
                double d = QLineF(QPoint(x, y), w.center(id)).length();
                if (d < best) {
                    best = d;
                    target = QPoint(x, y);
                }
            }
        if (best > 1000)
            return false;
        QTest::mouseClick(&w, Qt::LeftButton, {}, target);
        return true;
    };
    if (!paintObject(3, 100) || !checkCache() || e.s.parts[3].texture.layers.empty())
        return 48;
    e.record("Sombras");
    e.s.parts[2].texture.add("Sombras");
    e.s.parts[2].texture.layers.last().blend = 1;
    e.finish();
    if (!paintObject(2, 0))
        return 49;
    e.symmetry = 1;
    e.brush = QColor("#e67563");
    if (!paintObject(8, 0) || e.s.parts[17].texture.layers.empty())
        return 50;
    auto painted = e.s;
    QTest::keyClick(&w, Qt::Key_Z, Qt::ControlModifier);
    if (!e.s.parts[17].texture.layers.empty())
        return 51;
    QTest::keyClick(&w, Qt::Key_Z, Qt::ControlModifier | Qt::ShiftModifier);
    if (e.s != painted)
        return 52;
    e.s.angle = 0;
    w.pixelated = true;
    for (int i = 0; i < 8; i++) {
        e.frame = i;
        w.repaint();
        if (e.s.render(i, 0) == base.render(i, 0))
            return 53;
    }
    QTemporaryDir temp;
    if (!temp.isValid() || !e.s.exportSheet(temp.path()).isEmpty())
        return 54;
    QImage atlas(temp.filePath("Walk.png"));
    if (atlas.size() != QSize(512, 512))
        return 55;
    for (int y = 0; y < 8; y++)
        for (int x = 0; x < 8; x++)
            if (atlas.copy(x * 64, y * 64, 64, 64).convertToFormat(QImage::Format_ARGB32) !=
                e.s.render(x, 45 * y))
                return 56;
    QFile file(temp.filePath("Prueba.ps3d"));
    auto bytes = QJsonDocument(e.s.json()).toJson();
    if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size())
        return 57;
    file.close();
    if (!file.open(QIODevice::ReadOnly) ||
        !saved.read(QJsonDocument::fromJson(file.readAll()).object()) || saved != e.s)
        return 58;
    if (qEnvironmentVariableIsSet("DEMO_PAINT")) {
        file.copy("/tmp/Castor-Pintado.ps3d");
        atlas.save("/tmp/Castor-Walk.png");
    }
    qInfo() << "Walk: 64 sprites, layered paint, symmetry, undo/redo and reload passed";
    return 0;
}
