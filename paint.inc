QImage cloneSource;
QPoint cloneAnchor, cloneStart;
bool cloneFresh = true;
int effect = 0, symmetry = 0, hardness = 100, strength = 100, tolerance = 0;
bool square = false, restrictPalette = false, onlySelected = false, editMask = false, unlit = false,
     textureSize = false;
QColor secondary = "#372028";
QStringList brushes() const {
    return {"Pincel", "Lápiz",   "Rellenar región",  "Rellenar pieza",      "Cuentagotas",   "Luz",
            "Sombra", "Tramado", "Reemplazar color", "Cuentagotas visible", "Rellenar cara", "Tela",
            "Madera", "Clonar"};
}
QSet<quint64> stamped;
int mirrorPart(int i) const {
    auto name = s.parts[i].name;
    if (name.endsWith(" I") || name.endsWith(" D")) {
        name[name.size() - 1] = name.endsWith(" I") ? 'D' : 'I';
        for (int j = 0; j < s.parts.size(); j++)
            if (s.parts[j].name == name && s.parts[j].parent == s.parts[i].parent)
                return j;
    }
    return i;
}
void stamp(int i, int k, float weight = 1) {
    auto &p = s.parts[i];
    auto &t = p.texture;
    if (p.locked || p.group || k < 0 || k >= t.size * t.size)
        return;
    auto id = (quint64(i) << 32) | quint32(k);
    if (stamped.contains(id))
        return;
    stamped.insert(id);
    if (t.layers.empty()) {
        if (tool == Erase)
            return;
        t.add("Detalles");
    }
    auto &l = t.layers[t.active];
    if (!l.visible || l.locked)
        return;
    int x = k % t.size, y = k / t.size;
    if (editMask) {
        if (l.mask.isNull()) {
            l.mask = QImage(t.size, t.size, QImage::Format_ARGB32);
            l.mask.fill(Qt::white);
        }
        l.mask.setPixel(x, y, tool == Erase ? qRgb(255, 255, 255) : qRgb(0, 0, 0));
        return;
    }
    QRgb old = l.image.pixel(x, y);
    if (l.alpha && !qAlpha(old))
        return;
    if (tool == Erase) {
        if (!l.alpha)
            l.image.setPixel(x, y, 0);
        return;
    }
    QColor c = brush;
    if (effect == 13) {
        if (cloneSource.isNull())
            return;
        if (cloneFresh) {
            cloneStart = {x, y};
            cloneFresh = false;
        }
        QPoint src = cloneAnchor + QPoint(x, y) - cloneStart;
        if (!cloneSource.rect().contains(src))
            return;
        c = cloneSource.pixelColor(src);
    }
    if (effect == 5 || effect == 6) {
        auto current = QColor::fromRgb(t.sample(k, p.color.rgb()));
        c = effect == 5 ? current.lighter(130) : current.darker(135);
    }
    if (effect == 7 && (x + y) % 2)
        c = secondary;
    if (effect == 11 && (x % 4 == 0 || y % 4 == 0))
        c = secondary;
    if (effect == 12 && int(y + 2 * sin(x * .25)) % 6 == 0)
        c = secondary;
    if (restrictPalette) {
        int best = INT_MAX;
        QColor pick = c;
        for (auto &q : std::as_const(s.palette)) {
            auto sq = [](int v) { return v * v; };
            int d = sq(q.red() - c.red()) + sq(q.green() - c.green()) + sq(q.blue() - c.blue());
            if (d < best) {
                best = d;
                pick = q;
            }
        }
        c = pick;
    }
    int a = effect == 1 ? 255 : qBound(0, qRound(weight * opacity * strength * .0255), 255);
    int rest = qAlpha(old) * (255 - a) / 255, total = a + rest;
    if (!total)
        return;
    auto mix = [&](int u, int v) { return (u * rest + v * a) / total; };
    l.image.setPixel(x, y,
                     qRgba(mix(qRed(old), c.red()), mix(qGreen(old), c.green()),
                           mix(qBlue(old), c.blue()), l.alpha ? qAlpha(old) : total));
}
void mark(int i, int k, float weight = 1) {
    auto &t = s.parts[i].texture;
    int n = t.size;
    for (int flags = 0; flags < 8; flags++) {
        if ((flags & symmetry) != flags)
            continue;
        int obj = flags & 1 ? mirrorPart(i) : i;
        int x = k % n, y = k / n;
        if (flags & 1)
            x = n - 1 - x;
        if (flags & 2)
            y = n - 1 - y;
        if (flags & 4)
            x = (n + n / 2 - 1 - x) % n;
        int m = s.parts[obj].texture.size;
        stamp(obj, (y * m / n) * m + x * m / n, weight);
    }
}
void dab(int i, int k) {
    int n = s.parts[i].texture.size, r = effect == 1 ? 0 : radius;
    for (int y = qMax(0, k / n - r); y <= qMin(n - 1, k / n + r); y++)
        for (int x = qMax(0, k % n - r); x <= qMin(n - 1, k % n + r); x++) {
            float d = square ? std::max(abs(x - k % n), abs(y - k / n)) : hypot(x - k % n, y - k / n);
            if (d <= r)
                mark(i, y * n + x,
                     r && hardness < 100 ? qMin(1.f, (r - d + .5f) / (r * (1 - hardness * .01f))) : 1);
        }
}
void fillTexture(int i, int k) {
    auto &p = s.parts[i];
    int n = p.texture.size;
    auto img = p.texture.flatten(p.color);
    auto origin = img.pixel(k % n, k / n);
    QBitArray done(n * n);
    QList<int> queue{k};
    if (effect != 2) {
        queue.resize(n * n);
        for (int j = 0; j < n * n; j++)
            queue[j] = j;
    }
    while (!queue.empty()) {
        int a = queue.takeLast();
        if (done.testBit(a))
            continue;
        done.setBit(a);
        int x = a % n, y = a / n;
        auto c = img.pixel(x, y);
        if (effect != 3 && std::max({abs(qRed(c) - qRed(origin)), abs(qGreen(c) - qGreen(origin)),
                                     abs(qBlue(c) - qBlue(origin))}) > tolerance)
            continue;
        mark(i, a);
        if (effect == 2) {
            if (x)
                queue << a - 1;
            if (y)
                queue << a - n;
            if (x + 1 < n)
                queue << a + 1;
            if (y + 1 < n)
                queue << a + n;
        }
    }
}
