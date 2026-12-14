#pragma once
#include "engine.h"
inline int check(QString path) {
    Scene s;
    s.beaver();
    if (!QDir().mkpath(path))
        return 1;
    QFile file(path + "/Castor.ps3d");
    if (!file.open(QIODevice::WriteOnly) || file.write(QJsonDocument(s.json()).toJson()) < 1)
        return 2;
    file.close();
    Scene copy;
    if (!file.open(QIODevice::ReadOnly) ||
        !copy.read(QJsonDocument::fromJson(file.readAll()).object()) ||
        copy.render(2, 45) != s.render(2, 45))
        return 3;
    for (QString name : QStringList{"Idle", "Walk", "Run", "Jump", "Swim"}) {
        copy.clip = name;
        if (copy.render(0, 45) == copy.render(2, 45))
            return 4;
    }
    if (!s.exportSheet(path, true).isEmpty())
        return 5;
    QImage atlas(path + "/Walk.png");
    if (atlas.size() != QSize(512, 512))
        return 6;
    QSet<QByteArray> rows;
    for (int i = 0; i < 8; i++) {
        auto row = atlas.copy(0, i * 64, 512, 64);
        rows.insert(QByteArray((const char *)row.constBits(), row.sizeInBytes()));
        for (int j = 0; j < 8; j++) {
            auto cell = row.copy(j * 64, 0, 64, 64);
            int count = 0;
            for (int y = 0; y < 64; y++)
                for (int x = 0; x < 64; x++)
                    if (cell.pixelColor(x, y).alpha()) {
                        if (!x || !y || x == 63 || y == 63)
                            return 7;
                        count++;
                    }
            if (count < 100)
                return 8;
        }
    }
    if (rows.size() != 8)
        return 9;
    QFile obj(path + "/tri.obj");
    if (!obj.open(QIODevice::WriteOnly))
        return 10;
    obj.write("v 0 0 0\nv 1 0 0\nv 0 1 0\nf 1 2 3\n");
    obj.close();
    if (!copy.loadModel(obj.fileName()))
        return 11;
    obj.remove();
    return 0;
}
