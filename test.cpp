#include "checks.h"
static int outlines(QString path) {
    Scene s;
    s.beaver();
    auto palette = s.palette;
    auto original = s.render(0, 0);
    auto old = s.json();
    auto settings = old["settings"].toObject();
    settings.remove("outlineColor");
    old["settings"] = settings;
    Scene legacy;
    if (!legacy.read(old) || legacy.render(0, 0) != original)
        return 81;
    s.outlineColor = "#00ff00";
    s.parts[2].outlineOverride = "#ff00ff";
    auto painted = s.render(0, 0);
    auto count = [](const QImage &img, QRgb color) {
        int n = 0;
        for (int y = 0; y < img.height(); ++y)
            for (int x = 0; x < img.width(); ++x)
                n += img.pixel(x, y) == color;
        return n;
    };
    if (!count(painted, qRgb(0, 255, 0)) || !count(painted, qRgb(255, 0, 255)) || palette != s.palette)
        return 82;
    s.parts[2].outlineEnabled = false;
    auto hidden = s.render(0, 0);
    if (count(hidden, qRgb(255, 0, 255)) || !count(hidden, qRgb(0, 255, 0)))
        return 83;
    Scene copy;
    if (!copy.read(s.json()) || copy.render(0, 0) != hidden)
        return 84;
    copy.parts[2].outlineEnabled = true;
    if (copy.render(0, 0) != painted)
        return 85;
    copy.internal = true;
    copy.outline = false;
    auto bare = copy.render(0, 0);
    if (count(bare, qRgb(255, 0, 255)) || count(bare, qRgb(0, 255, 0)))
        return 86;
    if (!s.exportSheet(path, false).isEmpty() ||
        QImage(path + "/Walk.png").copy(0, 0, s.res, s.res).convertToFormat(QImage::Format_ARGB32) !=
            s.render(0, s.angle))
        return 87;
    return 0;
}
int main() {
    QTemporaryDir t;
    if (!t.isValid())
        return 12;
    if (int status = check(t.path()))
        return status;
    return outlines(t.path());
}
