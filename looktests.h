#pragma once
// Run the same welcome action, preview renderer and sheet exporter as the user.
static int testLooks(Studio &w) {
    w.show();qApp->processEvents();
    auto flush = [] {
        qApp->processEvents();
        qApp->processEvents();
    };
    QTemporaryDir temp;
    if (!temp.isValid())
        return 160;
    QString output = qEnvironmentVariable("PIXELSTUDIO_LOOKS", temp.path());
    bool sample = qEnvironmentVariableIsSet("PIXELSTUDIO_LOOKS");
    QTimer::singleShot(80, &w, [] {
        auto dialog = qApp->activeModalWidget();
        if (!dialog)
            return;
        for (auto button : dialog->findChildren<QPushButton *>())
            if (button->text() == "Probar estilos de pixel art") {
                button->click();
                return;
            }
        dialog->close();
    });
    w.showStart();
    flush();
    if (w.workspace != 3 || w.s.look != 1 || !w.pixel->isVisible())
        return 161;
    Scene &s = w.s;
    auto choose = [&](int i) {
        auto item = w.properties->widget()->findChild<QToolButton *>("spriteLook" + QString::number(i));
        if (!item)
            return false;
        item->click();
        flush();
        return s.look == i;
    };
    if (!choose(0))
        return 162;
    auto original = s.render(0, s.angle);
    auto raw = s.render(0, s.angle, nullptr, true);
    auto palette = s.palette;
    auto parts = s.parts;
    auto old = s.json();
    auto settings = old["settings"].toObject();
    for (QString name :
         {"look", "castShadow", "adaptiveInk", "lookPalette", "shadowOpacity", "inkRecipe"})
        settings.remove(name);
    old["settings"] = settings;
    Scene legacy;
    if (!legacy.read(old) || legacy.look || legacy.render(0, s.angle) != original)
        return 163;
    QImage previous = original;
    for (int i : {1, 2}) {
        if (!choose(i) || s.palette != palette || s.parts != parts ||
            s.render(0, s.angle, nullptr, true) != raw)
            return 164;
        auto name = i == 1 ? QString("Bosque") : QString("Tierra");
        QString folder = output + "/" + name;
        if (!QDir().mkpath(folder))
            return 165;
        auto image = s.render(0, s.angle);
        if (image == previous || image == original || image != s.render(0, s.angle) ||
            s.castShadow != (i == 2))
            return 166;
        previous = image;
        if (sample) {
            if (!w.grab().save(folder + "/PixelArt.png"))
                return 167;
            QFile file(folder + "/Castor-" + name + ".ps3d");
            if (!file.open(QFile::WriteOnly) ||
                file.write(QJsonDocument(s.json()).toJson(QJsonDocument::Compact)) <= 0)
                return 168;
        }
        Scene loaded;
        if (!loaded.read(QJsonDocument::fromJson(QJsonDocument(s.json()).toJson()).object()) ||
            loaded.style() != s.style() || loaded.render(0, s.angle) != image)
            return 169;
        if (!loaded.exportSheet(folder, false).isEmpty())
            return 170;
        QImage atlas(folder + "/Walk.png");
        if (atlas.size() != QSize(512, 512))
            return 171;
        int shadow = 0;
        for (int a = 0; a < 8; a++)
            for (int f = 0; f < 8; f++) {
                auto expected = s.render(f, s.angle + 45 * a);
                auto tile = atlas.copy(64 * f, 64 * a, 64, 64).convertToFormat(QImage::Format_ARGB32);
                if (tile != expected)
                    return 172;
                for (int y = 0; y < 64; y++)
                    for (int x = 0; x < 64; x++) {
                        int alpha = qAlpha(tile.pixel(x, y));
                        if (alpha && (!x || !y || x == 63 || y == 63))
                            return 173;
                        shadow += alpha > 0 && alpha < 255;
                    }
            }
        if (bool(shadow) != s.castShadow)
            return 174;
        Scene variant = s;
        variant.outlineColor = "#00ff00";
        variant.adaptiveInk = false;
        auto outlined = variant.render(0, s.angle);
        variant.outline = false;
        if (outlined == image || variant.render(0, s.angle) == outlined)
            return 175;
        variant.lookPalette = true;
        variant.palette = {Qt::black, Qt::white};
        auto mono = variant.render(1, s.angle);
        for (int y = 0; y < 64; y++)
            for (int x = 0; x < 64; x++) {
                auto color = mono.pixel(x, y);
                if (qAlpha(color) == 255 && color != qRgb(0, 0, 0) && color != qRgb(255, 255, 255))
                    return 176;
            }
        for (int n : {32, 64, 128, 256, 512}) {
            variant.res = n;
            QList<int> ids;
            QList<quint64> uv;
            QList<float> z, lighting;
            auto result = variant.render(1, 20, &ids, false, &uv, &lighting, &z);
            if (result.size() != QSize(n, n) || ids.size() != n * n || uv.size() != n * n ||
                z.size() != n * n || lighting.size() != n * n)
                return 177;
            for (int k = 0; k < ids.size(); k++)
                if (ids[k] >= 0) {
                    int size = variant.parts.at(ids[k]).texture.size;
                    if (quint32(uv[k]) >= quint32(size * size) ||
                        qAlpha(result.pixel(k % n, k / n)) != 255)
                        return 178;
                }
        }
        qInfo() << name
                << "64 frames, project reload, material and UV preservation, outlines and alpha OK";
    }
    if (!choose(0) || s.render(0, s.angle) != original)
        return 179;
    return 0;
}
