#pragma once
static int testInk(Studio &w) {
    auto drain = [] {
        for (int n = 0; n < 3; n++)
            qApp->processEvents();
    };
    w.resize(1450, 870);
    w.show();
    drain();
    QTimer::singleShot(90, &w, [] {
        auto dialog = qApp->activeModalWidget();
        if (!dialog)
            return;
        for (auto b : dialog->findChildren<QPushButton *>())
            if (b->text() == "Probar estilos de pixel art") {
                b->click();
                return;
            }
        dialog->close();
    });
    w.showStart();
    drain();
    Scene &s = w.s;
    if (s.art.kind != 3 || !w.model->isVisible() || !w.automatic->isVisible() || !w.pixel->isVisible())
        return 181;
    QTemporaryDir temp;
    if (!temp.isValid())
        return 182;
    auto path = qEnvironmentVariable("INK_SAMPLES", temp.path());
    bool samples = qEnvironmentVariableIsSet("INK_SAMPLES");
    if (!QDir().mkpath(path))
        return 183;
    if (samples && !w.grab().save(path + "/Comparar.png"))
        return 184;
    auto activate = [&](QString name, int i) {
        auto item = w.properties->widget()->findChild<QComboBox *>(name);
        if (!item)
            return false;
        item->setCurrentIndex(i);
        item->activated(i);
        drain();
        return true;
    };
    auto raw = s.render(0, s.angle, nullptr, true);
    auto parts = s.parts;
    QList<QImage> previews;
    for (int i = 1; i <= 6; i++) {
        if (!activate("inkPreset", i) || s.art.kind != i || s.parts != parts ||
            s.render(0, s.angle, nullptr, true) != raw)
            return 185;
        auto first = s.render(0, s.angle);
        if (previews.contains(first))
            return 186;
        previews.append(first);
        Scene loaded;
        auto bytes = QJsonDocument(s.json()).toJson(QJsonDocument::Compact);
        if (!loaded.read(QJsonDocument::fromJson(bytes).object()) || loaded.art != s.art ||
            loaded.render(0, s.angle) != first)
            return 187;
        auto folder = path + QString("/%1").arg(i);
        if (!QDir().mkpath(folder) || !loaded.exportSheet(folder, false).isEmpty())
            return 188;
        QImage sheet(folder + "/Walk.png");
        if (sheet.size() != QSize(512, 512))
            return 189;
        if (samples) {
            QFile project(folder + "/" + InkSettings::names()[i] + ".ps3d");
            if (!project.open(QIODevice::WriteOnly) || project.write(bytes) != bytes.size())
                return 190;
        }
        for (int d = 0; d < 8; d++)
            for (int f = 0; f < 8; f++) {
                QImage tile = sheet.copy(64 * f, 64 * d, 64, 64).convertToFormat(QImage::Format_ARGB32);
                if (tile != s.render(f, s.angle + 45 * d))
                    return 191;
                int count = 0;
                for (int k = 0; k < 4096; k++)
                    if (qAlpha(tile.pixel(k % 64, k / 64))) {
                        if (k < 64 || k >= 4032 || k % 64 == 0 || k % 64 == 63)
                            return 192;
                        count++;
                    }
                if (count < 300)
                    return 193;
            }
        qInfo() << InkSettings::names()[i] << "64 sprites OK";
    }
    if (!activate("inkPreset", 3))
        return 194;
    for (int j : {2, 3, 4, 1}) {
        if (!activate("inkCamera", j) || s.art.pose != j)
            return 195;
        if ((s.render(0, s.angle) == previews[2]) != (j == 1))
            return 196;
    }
    Scene control = s;
    control.art.amount = 0;
    auto original = control.render(0, control.angle);
    control.art = {};
    control.internal = false;
    if (control.render(0, control.angle) != original || original == previews[2])
        return 208;
    control = s;
    control.art.amount = 50;
    if (control.render(0, control.angle) == original || control.render(0, control.angle) == previews[2])
        return 209;
    control = s;
    control.art.edge = 3;
    auto off = control.render(0, control.angle);
    control.outline = false;
    if (off != control.render(0, control.angle) || off == previews[2])
        return 210;
    Scene plain;
    plain.add("Esfera");
    plain.illustrate(2);
    auto sphere = plain.render(0, 0);
    plain.illustrate(5);
    if (plain.render(0, 0) == sphere)
        return 211;
    for (int size : {32, 64, 128, 256, 512}) {
        Scene c = s;
        c.res = size;
        QList<int> ids;
        QList<float> z, light;
        QList<quint64> uv;
        auto img = c.render(0, c.angle, &ids, false, &uv, &light, &z);
        if (img.width() != size || ids.size() != size * size || uv.size() != ids.size() ||
            z.size() != ids.size())
            return 197;
        for (int k = 0; k < ids.size(); ++k)
            if (ids[k] >= 0 && !qAlpha(img.pixel(k % size, k / size)))
                return 198;
    }
    auto button = w.properties->widget()->findChild<QPushButton *>("retouchInk");
    if (!button)
        return 199;
    button->click();
    drain();
    if (w.surface || w.layoutMode->currentIndex() != 1)
        return 200;
    if (samples && !w.grab().save(path + "/Retocar.png"))
        return 201;
    QPoint pt = w.pixel->area.center();
    w.brush = QColor("#3adc66");
    w.begin("Retoque");
    w.pixel->paintPixel(pt);
    w.finish();
    drain();
    if (s.paint.isEmpty())
        return 202;
    w.history(true);
    drain();
    if (!s.paint.isEmpty())
        return 203;
    w.history(false);
    drain();
    if (!activate("inkPreset", 2))
        return 204;
    Scene copy;
    if (!copy.read(s.json()) || copy.paint.isEmpty())
        return 205;
    auto key = layer(copy.clip, w.frame, copy.angle, 64);
    int k = copy.paint[key].toObject().keys().value(0).toInt();
    if (copy.render(w.frame, copy.angle).pixelColor(k % 64, k / 64) != QColor("#3adc66"))
        return 206;
    w.setTool(Restore);
    w.pixel->paintPixel(pt);
    if (!s.paint.isEmpty())
        return 207;
    return 0;
}
