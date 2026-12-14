#define main studioMain
#include "main.cpp"
#undef main
int main(int argc, char **argv) {
    QApplication app(argc, argv);
    Studio w;
    w.resize(1220, 790);
    w.show();
    w.tabs->setCurrentIndex(3);
    w.select(2);
    w.layoutMode->setCurrentIndex(2);
    auto drain = [&] {
        for (int k = 0; k < 3; k++)
            app.processEvents();
    };
    drain();
    auto v = w.model;
    auto center = v->center(2).toPoint() - QPoint(35, 16);
    auto mouse = [&](QEvent::Type type, QPoint pt, Qt::MouseButtons buttons = {}) {
        QMouseEvent ev(type, pt, v->mapToGlobal(pt),
                       type == QEvent::MouseMove ? Qt::NoButton : Qt::LeftButton, buttons,
                       Qt::NoModifier);
        QApplication::sendEvent(v, &ev);
        drain();
    };
    auto bench = [&](QString name, auto fn, int count) {
        QElapsedTimer timer;
        timer.start();
        for (int i = 0; i < count; i++)
            fn(i);
        qInfo() << name << timer.nsecsElapsed() / 1e6 / count << "ms";
    };
    qInfo() << "size" << v->size() << w.pixel->size();
    bench("hover", [&](int i) { mouse(QEvent::MouseMove, center + QPoint(i * 3, 0)); }, 20);
    mouse(QEvent::MouseButtonPress, center, Qt::LeftButton);
    bench(
        "brush", [&](int i) { mouse(QEvent::MouseMove, center + QPoint(3 * i + 3, 0), Qt::LeftButton); },
        20);
    bench("release", [&](int) { mouse(QEvent::MouseButtonRelease, center + QPoint(60, 0)); }, 1);
    if (w.s.parts[2].texture.layers.empty())
        return 3;
    bench(
        "walk",
        [&](int i) {
            w.tick(i % 8);
            drain();
        },
        24);
    QEventLoop settle;
    QTimer::singleShot(220, &settle, &QEventLoop::quit);
    settle.exec();
    drain();
    w.effect = 1;
    bench("pencil", [&](int i) { mouse(QEvent::MouseMove, center + QPoint(i * 3, 2)); }, 20);
}
