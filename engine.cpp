#include "engine.h"
#include "wildlife.h"
#include "illustration.h"
#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>
#include <assimp/scene.h>
#include <cmath>

static Mesh primitive(QString type) {
    Mesh m;
    if (type == "Cubo") {
        m.vertices = {{-1, -1, -1}, {1, -1, -1}, {1, 1, -1}, {-1, 1, -1},
                      {-1, -1, 1},  {1, -1, 1},  {1, 1, 1},  {-1, 1, 1}};
        m.indices = {0, 2, 1, 0, 3, 2, 4, 5, 6, 4, 6, 7, 0, 1, 5, 0, 5, 4,
                     2, 3, 7, 2, 7, 6, 0, 4, 7, 0, 7, 3, 1, 2, 6, 1, 6, 5};
        return m;
    }
    if (type == "Plano") {
        m.vertices = {{-1, 0, -1}, {1, 0, -1}, {1, 0, 1}, {-1, 0, 1}};
        m.indices = {0, 2, 1, 0, 3, 2};
        return m;
    }
    int rings = type == "Cilindro" || type == "Cono" ? 3 : 10;
    for (int i = 0; i <= rings; i++) {
        float a = M_PI * i / rings;
        float y = rings == 3 ? (i < 2 ? 1 : -1) : cos(a), r = rings == 3 ? (i == 1 || i == 2) : sin(a);
        if (type == "Cono" && i == 1)
            r = 0;
        if (type == "Cápsula")
            y += i < rings / 2 ? .6 : -.6;
        if (type == "Toroide") {
            r = .72 - .28 * cos(2 * a);
            y = .28 * sin(2 * a);
        }
        for (int j = 0; j < 16; j++) {
            float b = M_PI * j / 8;
            m.vertices << V(r * cos(b), y, r * sin(b));
            if (i) {
                int k = i * 16 + j, l = i * 16 + (j + 1) % 16;
                m.indices << k << k - 16 << l << l << k - 16 << l - 16;
            }
        }
    }
    return m;
}
Scene::Scene() {
    for (auto s : QString("21151c 372028 502a24 693428 81432c 99502d b56232 ce793b e7954a f7b965 ffd790 "
                          "ffe9b8 fff9e7 17151c 34303a 524854 746571 95838a bfa9a2 e4d4c6 253435 36544b "
                          "548055 95ad61 28304b 375471 5094a8 89c7c2 75283d b84248 e67563 f9af90")
                      .split(' '))
        palette << QColor("#" + s);
    outlineColor = palette.first();
}
void Scene::add(QString shape) {
    Part p;
    p.name = shape;
    if (shape == "Cubo")
        p.texture.projection = 3;
    if (shape == "Plano" || shape == "Toroide")
        p.texture.projection = 4;
    p.mesh = primitive(shape);
    p.size = V(.5, .5, .5);
    parts << p;
}
void Scene::beaver() {
    parts.clear();
    auto make = [&](QString name, int parent, V pos, V size, int color, bool box = false) {
        add(box ? "Cubo" : "Esfera");
        auto &p = parts.last();
        p.name = name;
        p.parent = parent;
        p.pos = pos;
        p.size = size;
        p.color = palette[color];
        return int(parts.size() - 1);
    };
    make("Cuerpo", -1, {0, -.33, 0}, {.79, .86, .69}, 6);
    make("Pecho", 0, {0, -.05, .45}, {.57, .65, .29}, 9);
    make("Cabeza", 0, {0, .99, .12}, {.97, .83, .79}, 7);
    make("Cola", 0, {0, -.58, -1.01}, {.51, .16, .92}, 3);
    parts.last().rot.setX(-15);
    for (int i : {-1, 1}) {
        float x = i;
        QString side = i < 0 ? " I" : " D";
        make("Oreja" + side, 2, {x * .69f, .56, -.08}, {.245, .26, .19}, 5);
        make("Interior" + side, parts.size() - 1, {0, .02, .11}, {.14, .16, .1}, 3);
        make("Ojo" + side, 2, {x * .43f, .14, .68}, {.112, .157, .09}, 13);
        make("Brillo" + side, parts.size() - 1, {-.026, .055, .072}, {.042, .043, .03}, 12);
        make("Mejilla" + side, 2, {x * .23f, -.22, .7}, {.37, .285, .235}, 10);
        make("Diente" + side, 2, {x * .104f, -.48, .966}, {.087, .153, .071}, 12, true);
        make("Brazo" + side, 0, {x * .71f, .01, .26}, {.22, .43, .23}, 5);
        make("Mano" + side, parts.size() - 1, {0, -.3, .11}, {.186, .2, .2}, 3);
        make("Pie" + side, 0, {x * .43f, -.77, .17}, {.289, .207, .44}, 4);
    }
    make("Nariz", 2, {0, -.06, .902}, {.225, .144, .121}, 1);
    generateRig(0);
}
bool Scene::loadModel(QString path) {
    Assimp::Importer importer;
    auto s =
        importer.ReadFile(path.toStdString(), aiProcess_Triangulate | aiProcess_PreTransformVertices |
                                                  aiProcess_JoinIdenticalVertices);
    if (!s)
        return false;
    V low(1e30, 1e30, 1e30), high = -low;
    QList<Part> add;
    for (unsigned i = 0; i < s->mNumMeshes; i++) {
        auto m = s->mMeshes[i];
        Part p;
        p.texture.projection = 4;
        p.name = QFileInfo(path).baseName() + QString::number(i);
        aiColor3D c(.7, .6, .5);
        s->mMaterials[m->mMaterialIndex]->Get(AI_MATKEY_COLOR_DIFFUSE, c);
        p.color = QColor::fromRgbF(qBound(0.f, c.r, 1.f), qBound(0.f, c.g, 1.f), qBound(0.f, c.b, 1.f));
        for (unsigned j = 0; j < m->mNumVertices; j++) {
            auto a = m->mVertices[j];
            V u(a.x, a.y, a.z);
            p.mesh.vertices << u;
            for (int k = 0; k < 3; k++) {
                low[k] = qMin(low[k], u[k]);
                high[k] = qMax(high[k], u[k]);
            }
        }
        for (unsigned j = 0; j < m->mNumFaces; j++) {
            auto f = m->mFaces[j];
            if (f.mNumIndices == 3)
                for (int k = 0; k < 3; k++)
                    p.mesh.indices << int(f.mIndices[k]);
        }
        if (!p.mesh.indices.empty())
            add << p;
    }
    if (add.empty() || (high - low).length() < 1e-8)
        return false;
    for (auto &p : add)
        for (auto &u : p.mesh.vertices)
            u = (u - (low + high) / 2) * (3.3f / (high - low).length());
    parts += add;
    return true;
}

QStringList Scene::names() const {
    QStringList all = {"Idle", "Walk", "Run", "Jump", "Swim", "Custom"};
    for (auto k : clips.keys())
        if (!all.contains(k))
            all << k;
    return all;
}
bool Scene::safe(QString name) {
    return QRegularExpression(R"(^[\p{L}\p{N}_ -]{1,48}$)").match(name).hasMatch() &&
           !name.trimmed().isEmpty();
}
Pose Scene::pose(int i, int f) const {
    auto &p = parts[i];
    V b;
    int count = frames;
    V t = p.pos, r = p.rot;
    b = p.size;
    if (QStringList{"Idle", "Walk", "Run", "Jump", "Swim"}.contains(clip)) {
        float a = 2 * M_PI * f / count, w = sin(a), side = p.name.endsWith(" I") ? -1 : 1;
        bool run = clip == "Run", swim = clip == "Swim", stride = run || swim || clip == "Walk";
        if (p.name == "Cuerpo") {
            t[1] += clip == "Jump" ? .62 * (1 - cos(a)) / 2
                    : stride       ? (run ? .16 : .09) * w * w
                                   : .04 * w;
            r[0] += swim ? 52 : run ? 12 : 0;
            r[1] += stride ? 5 * w : 0;
        }
        if (p.name == "Cabeza")
            r[0] += swim ? -42 : 3 * cos(a);
        if (p.name == "Cola")
            r[1] += w * (swim ? 37 : 12);
        if (p.name.startsWith("Pie ") && stride) {
            t[2] += w * side * (run ? .46 : .31);
            t[1] += qMax(0.f, side * float(cos(a))) * (run ? .34 : .21);
            r[0] += side * 22 * cos(a);
        }
        if (p.name.startsWith("Brazo "))
            r[0] += stride ? side * w * (run ? 65 : 40) : clip == "Jump" ? -55 : -12;
    }
    auto keys = p.keys[clip].toObject();
    int lo = -1, hi = count;
    for (auto k : keys.keys()) {
        int i = k.toInt();
        if (i < 0 || i >= count)
            continue;
        if (i <= f)
            lo = qMax(lo, i);
        if (i >= f)
            hi = qMin(hi, i);
    }
    if (lo >= 0 || hi < count) {
        if (lo < 0)
            lo = hi;
        if (hi == count)
            hi = lo;
        auto x = keys[QString::number(lo)].toArray(), y = keys[QString::number(hi)].toArray();
        float u = float(f - lo) / qMax(1, hi - lo);
        if (smooth)
            u = 3 * (1 - u) * (1 - u) * u * easeIn + 3 * (1 - u) * u * u * easeOut + u * u * u;
        auto mix = [&](int k) { return v(x.at(k)) + (v(y.at(k)) - v(x.at(k))) * u; };
        t = mix(0);
        r = mix(1);
        b = mix(2);
    }
    return {t, r, b};
}
QList<M> Scene::matrices(int frame) const {
    auto world = objectMatrices(frame);
    auto delta = rig.deltas(clip, frame);
    for (int i = 0; i < parts.size(); i++) {
        int j = rig.byId(rig.links.value(parts[i].uid.toString()));
        world[i] = rig.root * (j < 0 ? M() : delta.at(j)) * world.at(i);
    }
    return world;
}
QList<M> Scene::objectMatrices(int frame) const {
    QList<M> world;
    for (int i = 0; i < parts.size(); i++) {
        int parent = parts[i].parent;
        world << (parent < 0 ? M() : world[parent]) * pose(i, frame).matrix();
    }
    return world;
}
M Scene::camera(int n, float yaw) const {
    M m;
    m.translate(n * .5, n * .5, 0);
    m.scale(n * .213 * zoom, -n * .213 * zoom, 1);
    m.rotate(pitch, 1, 0, 0);
    m.rotate(yaw, 0, 1, 0);
    m.translate(-target);
    return m;
}
QString layer(QString clip, int f, float yaw, int n) {
    return clip + "/" + QString::number(f) + "/" +
           QString::number((qRound(yaw * 100) % 36000 + 36000) % 36000) + "/" + QString::number(n);
}
QImage Scene::render(int f, float yaw, QList<int> *output, bool raw, QList<quint64> *cells,
                     QList<float> *lightMap, QList<float> *depthMap) const {
    if (!raw && art.kind && art.amount == 0) {
        Scene automatic = *this;
        automatic.art = {};
        automatic.internal = false;
        return automatic.render(f, yaw, output, false, cells, lightMap, depthMap);
    }
    const bool hand = !raw && art.kind && art.amount;
    const bool styled = hand || (!raw && look != 0);
    int n = styled && res <= 128 ? res * 3 : res;
    if (lightMap)
        lightMap->resize(n * n);
    if (cells)
        cells->resize(n * n);
    QImage img(n, n, QImage::Format_ARGB32);
    img.fill(0);
    auto dest = reinterpret_cast<QRgb *>(img.bits());
    QList<int> id(n * n, -1);
    QList<float> z(n * n, -1e30);
    M view = camera(n, yaw);
    auto world = objectMatrices(f);
    auto delta = rig.deltas(clip, f);
    QHash<QString, int> lookup;
    bool deformed = false;
    for (int j = 0; j < delta.size(); j++) {
        lookup.insert(rig.bones.at(j).id, j);
        if (!delta.at(j).isIdentity())
            deformed = true;
    }

    Wildlife::Floor floor;
    QList<float> illumination(styled ? n * n : 0);
    auto lights = illumination.data();
    M eye;
    eye.rotate(pitch, 1, 0, 0);
    eye.rotate(yaw, 0, 1, 0);
    V key =
        eye.inverted().mapVector(V(1.1f * sin(qDegreesToRadians(float(light))), .85, .46).normalized());
    QList<bool> visible;
    V sun = V(sin(qDegreesToRadians(double(light))), .9, .6).normalized();
    for (int i = 0; i < parts.size(); i++) {
        auto &p = parts[i];
        int parent = p.parent;
        auto local = pose(i, f);
        V scale = local.size;
        M m = world.at(i);
        visible << (p.visible && (parent < 0 || visible[parent]));
        if (!visible[i])
            continue;
        m.scale(scale);
        QList<V> points;
        points.reserve(p.mesh.vertices.size());
        auto uid = p.uid.toString();
        auto skin = rig.skins.constFind(uid);
        int bone = lookup.value(rig.links.value(uid), -1);
        M rigid = rig.root * (bone < 0 ? M() : delta.at(bone));
        if (deformed && skin != rig.skins.cend() && skin.value().size() == p.mesh.vertices.size()) {
            for (int k = 0; k < p.mesh.vertices.size(); k++) {
                V x = m.map(p.mesh.vertices.at(k)), out;
                float total = 0;
                const auto &weights = skin.value().at(k);
                for (auto it = weights.cbegin(); it != weights.cend(); ++it) {
                    int j = lookup.value(it.key(), -1);
                    if (j < 0)
                        continue;
                    out += delta.at(j).map(x) * it.value();
                    total += it.value();
                }
                points << (total > 0 ? rig.root.map(out / total) : rigid.map(x));
            }
        } else {
            m = rigid * m;
            for (auto u : p.mesh.vertices)
                points << m.map(u);
        }
        if (hand)
            Illustration::pose(points, p, art, yaw);
        auto &ix = p.mesh.indices;
        if (styled && castShadow && shadowOpacity > 0)
            floor.append(points, ix);
        auto normals = styled && points.size() > 8 ? Wildlife::vertexNormals(points, ix) : QList<V>();
        for (int j = 0; j < ix.size(); j += 3) {
            V a = points[ix[j]], b = points[ix[j + 1]], c = points[ix[j + 2]];
            V normal = V::normal(b - a, c - a);
            a = view.map(a);
            b = view.map(b);
            c = view.map(c);
            V u = b - a, h = c - a;
            float det = u.x() * h.y() - u.y() * h.x();
            if (!std::isfinite(det) || fabs(det) < 1e-6)
                continue;
            int x0 = qBound(0.f, std::min({a.x(), b.x(), c.x()}), float(n)),
                x1 = qBound(-1.f, std::max({a.x(), b.x(), c.x()}), float(n - 1));
            int y0 = qBound(0.f, std::min({a.y(), b.y(), c.y()}), float(n)),
                y1 = qBound(-1.f, std::max({a.y(), b.y(), c.y()}), float(n - 1));
            float dot = qMax(0.f, V::dotProduct(normal, sun));
            float lit = raw ? dot : round((shades - 1) * dot) / (shades - 1);
            float intensity = 1 + strength * .01f * (-.37f + .57f * lit);
            auto shade = [&](QColor color) {
                QRgb rgb = qRgb(qMin(255, int(color.red() * intensity)),
                                qMin(255, int(color.green() * intensity)),
                                qMin(255, int(color.blue() * intensity)));
                if (!raw && (brightness || contrast != 100 || saturation != 100)) {
                    int l = qGray(rgb);
                    auto tone = [&](int c) {
                        return qBound(0,
                                      int(((c - l) * saturation * .01 + l - 128) * contrast * .01 + 128 +
                                          brightness),
                                      255);
                    };
                    rgb = qRgb(tone(qRed(rgb)), tone(qGreen(rgb)), tone(qBlue(rgb)));
                }
                return rgb;
            };
            QRgb rgb = styled ? p.color.rgb() : shade(p.color);
            for (int y = y0; y <= y1; y++)
                for (int x = x0; x <= x1; x++) {
                    float dx = x + .5 - a.x(), dy = y + .5 - a.y();
                    float s = (dx * h.y() - dy * h.x()) / det, t = (dy * u.x() - dx * u.y()) / det;
                    if (s < 0 || t < 0 || s + t > 1)
                        continue;
                    float depth = a.z() + s * u.z() + t * h.z();
                    int k = y * n + x;
                    if (depth > z[k]) {
                        z[k] = depth;
                        id[k] = i;
                        QRgb result = rgb;
                        if (cells || !p.texture.layers.empty() || !p.paint3d.empty()) {
                            QRgb base = p.color.rgb();
                            if (!p.paint3d.empty())
                                base = p.paint3d.value(p.cell(j / 3, s, t), base);
                            if (cells || !p.texture.layers.empty()) {
                                int uv = p.texel(j, s, t);
                                if (cells)
                                    (*cells)[k] = (quint64(j / 3) << 32) | quint32(uv);
                                base = p.texture.sample(uv, base);
                            }
                            result = styled ? base : shade(QColor::fromRgb(base));
                        }
                        if (styled) {
                            V smoothNormal = normal;
                            if (!normals.empty()) {
                                V v = normals.at(ix[j]) * (1 - s - t) + normals.at(ix[j + 1]) * s +
                                      normals.at(ix[j + 2]) * t;
                                if (v.lengthSquared() > .01f)
                                    smoothNormal = v.normalized();
                            }
                            if (eye.mapVector(smoothNormal).z() < 0)
                                smoothNormal = -smoothNormal;
                            lights[k] = V::dotProduct(smoothNormal, key);
                        }
                        if (lightMap)
                            (*lightMap)[k] = intensity;
                        dest[k] = result;
                    }
                }
        }
    }
    if (n != res) {
        Wildlife::resolve(img, parts.size(), id, z, illumination, cells, lightMap);
        n = res;
        view = camera(n, yaw);
    }
    if (depthMap && raw)
        *depthMap = z;
    if (raw) {
        if (output)
            *output = id;
        return img;
    }
    // Flat shading produces many identical colors. Reuse exact palette matches.
    QHash<quint64, QRgb> matches;
    QList<QRgb> strokes;
    if (outline) {
        strokes.reserve(parts.size());
        for (const auto &p : parts)
            strokes.append(p.outlineEnabled
                               ? (p.outlineOverride.isValid() ? p.outlineOverride : outlineColor).rgb()
                               : 0);
    }
    if (styled) {
        if (hand) {
            if (art.amount < 100) {
                auto automatic = img.copy();
                Scene base = *this;
                base.internal = false;
                Wildlife::shade(base, automatic, id, z, illumination, strokes);
                Illustration::draw(*this, img, id, z, illumination, strokes, cells, lightMap);
                Illustration::blend(img, automatic, art.amount);
            } else
                Illustration::draw(*this, img, id, z, illumination, strokes, cells, lightMap);
        } else
            Wildlife::shade(*this, img, id, z, illumination, strokes);
        if (castShadow && shadowOpacity > 0)
            floor.draw(img, *this, view, shadowOpacity);
        dest = reinterpret_cast<QRgb *>(img.bits());
    }
    if (!styled || lookPalette)
        for (int y = 0; y < n; y++)
            for (int x = 0; x < n; x++) {
                int k = y * n + x;
                QRgb edgeColor = 0;
                if (!styled && outline && (id[k] < 0 || (internal && strokes.at(id[k])))) {
                    for (int j = 1; j <= width && !edgeColor; j++) {
                        auto adjacent = [&](int l) {
                            if (id[l] < 0 || id[l] == id[k])
                                return false;
                            // Outside the silhouette use the nearest visible piece.
                            // Inside a seam each side owns its own stroke.
                            edgeColor = strokes.at(id[k] < 0 ? id[l] : id[k]);
                            return edgeColor != 0;
                        };

                        if ((x >= j && adjacent(k - j)) || (y >= j && adjacent(k - j * n)) ||
                            (x + j < n && adjacent(k + j)) || (y + j < n && adjacent(k + j * n)))
                            break;
                    }
                }
                if (edgeColor)
                    dest[k] = edgeColor;
                else if (id[k] >= 0 && (styled ? lookPalette : quant)) {
                    QRgb c = dest[k];
                    int best = INT_MAX,
                        offset = dither && !styled ? ((pattern ? x : x + y) % 2 ? noise : -noise) : 0;
                    quint64 key = (quint64(c) << 8) | quint8(offset);
                    auto previous = matches.constFind(key);
                    if (previous != matches.cend()) {
                        dest[k] = previous.value();
                        continue;
                    }
                    auto sq = [](int d) { return d * d; };
                    for (int j = 0; j < limit && j < palette.size(); j++) {
                        auto q = palette[j];
                        int d = sq(q.red() - qRed(c) - offset) + sq(q.green() - qGreen(c) - offset) +
                                sq(q.blue() - qBlue(c) - offset);
                        if (d < best) {
                            best = d;
                            dest[k] = q.rgb();
                        }
                    }
                    if (matches.size() < 8192)
                        matches.insert(key, dest[k]);
                }
            }
    if (depthMap)
        *depthMap = z;
    auto pixels = paint[layer(clip, f, yaw, n)].toObject();
    for (auto it = pixels.begin(); it != pixels.end(); ++it) {
        int k = it.key().toInt();
        if (k >= 0 && k < n * n)
            img.setPixelColor(k % n, k / n, QColor(it.value().toString()));
    }
    if (output)
        *output = id;
    return img;
}

J Scene::style() const {
    return {{"inkRecipe", art.save()},
            {"look", look},
            {"castShadow", castShadow},
            {"shadowOpacity", shadowOpacity},
            {"adaptiveInk", adaptiveInk},
            {"lookPalette", lookPalette},
            {"outlineColor", outlineColor.name()},
            {"res", res},
            {"pitch", pitch},
            {"quant", quant},
            {"outline", outline},
            {"dither", dither},
            {"internal", internal},
            {"shades", shades},
            {"brightness", brightness},
            {"contrast", contrast},
            {"saturation", saturation},
            {"limit", limit},
            {"noise", noise},
            {"width", width},
            {"light", light},
            {"strength", strength},
            {"pattern", pattern}};
}
void Scene::apply(J j) {
    if (j.isEmpty())
        return;
    auto number = [&](QString k, int l, int h, int def) { return qBound(l, j.value(k).toInt(def), h); };
    int n = number("res", 32, 512, res);
    if (QList<int>{32, 64, 128, 256, 512}.contains(n))
        res = n;
    pitch = qBound(-90., j.value("pitch").toDouble(pitch), 90.);
    art.read(j.value("inkRecipe").toArray());
    look = number("look", 0, 2, 0);
    castShadow = j.value("castShadow").toBool(false);
    shadowOpacity = number("shadowOpacity", 0, 75, 32);
    adaptiveInk = j.value("adaptiveInk").toBool(true);
    lookPalette = j.value("lookPalette").toBool(false);
    quant = j.value("quant").toBool(true);
    outline = j.value("outline").toBool(true);
    QColor stroke(j.value("outlineColor").toString());
    if (stroke.isValid())
        outlineColor = stroke;
    dither = j.value("dither").toBool();
    internal = j.value("internal").toBool();
    shades = number("shades", 2, 16, 4);
    brightness = number("brightness", -100, 100, 0);
    contrast = number("contrast", 0, 200, 100);
    saturation = number("saturation", 0, 200, 100);
    limit = number("limit", 2, 256, 256);
    noise = number("noise", 0, 50, 8);
    width = number("width", 1, 4, 1);
    light = number("light", -90, 90, -30);
    strength = number("strength", 0, 150, 100);
    pattern = number("pattern", 0, 1, 0);
}
J Scene::json() const {
    A objects, colors;
    for (auto c : palette)
        colors.append(c.name());
    for (auto &p : parts) {
        A vertices, indices;
        for (auto a : p.mesh.vertices)
            vertices.append(vec(a));
        for (int i : p.mesh.indices)
            indices.append(i);
        J strokes;
        for (auto it = p.paint3d.constBegin(); it != p.paint3d.constEnd(); ++it)
            strokes[QString::number(it.key())] = int(it.value() & 0xffffff);
        objects.append(
            J{{"texture", p.texture.json()},
              {"surface", strokes},
              {"id", p.uid.toString()},
              {"name", p.name},
              {"parent", p.parent},
              {"pos", vec(p.pos)},
              {"rot", vec(p.rot)},
              {"size", vec(p.size)},
              {"color", p.color.name()},
              {"outlineEnabled", p.outlineEnabled},
              {"outlineOverride", p.outlineOverride.isValid() ? p.outlineOverride.name() : QString()},
              {"visible", p.visible},
              {"locked", p.locked},
              {"group", p.group},
              {"keys", p.keys},
              {"vertices", vertices},
              {"indices", indices}});
    }
    return {{"version", 1},
            {"rig", rig.json()},
            {"rigBackup", rigBackup},
            {"settings", style()},
            {"clips", clips},
            {"styles", styles},
            {"variants", variants},
            {"locks", locks},
            {"markers", markers},
            {"target", vec(target)},
            {"smooth", smooth},
            {"easeIn", easeIn},
            {"easeOut", easeOut},
            {"transparent", transparent},
            {"transpose", transpose},
            {"parts", objects},
            {"palette", colors},
            {"paint", paint},
            {"res", res},
            {"frames", frames},
            {"fps", fps},
            {"dirs", dirs},
            {"angle", angle},
            {"pitch", pitch},
            {"zoom", zoom},
            {"outline", outline},
            {"quant", quant},
            {"dither", dither},
            {"clip", clip}};
}
bool Scene::read(J o) {
    Scene s;
    s.palette.clear();
    if (o["version"].toInt() != 1)
        return false;
    for (auto a : o["palette"].toArray()) {
        QColor c(a.toString());
        if (!c.isValid())
            return false;
        s.palette << c;
    }
    if (s.palette.size() < 2 || s.palette.size() > 256)
        return false;
    s.outlineColor = s.palette.first(); // Previously the first swatch doubled as the outline.
    for (auto a : o["parts"].toArray()) {
        auto j = a.toObject();
        Part p;
        p.locked = j["locked"].toBool();
        p.group = j["group"].toBool();
        if (QUuid id(j["id"].toString()); !id.isNull())
            p.uid = id;
        p.name = j["name"].toString();
        p.parent = j["parent"].toInt(-1);
        if (p.parent < -1 || p.parent >= s.parts.size())
            return false;
        p.pos = v(j["pos"]);
        p.rot = v(j["rot"]);
        p.size = v(j["size"]);
        p.visible = j["visible"].toBool();
        p.color = QColor(j["color"].toString());
        p.outlineEnabled = j["outlineEnabled"].toBool(true);
        p.outlineOverride = QColor(j["outlineOverride"].toString());
        p.keys = j["keys"].toObject();
        if (!p.texture.read(j["texture"].toObject()))
            return false;
        auto strokes = j["surface"].toObject();
        for (auto it = strokes.constBegin(); it != strokes.constEnd(); ++it)
            p.paint3d.insert(it.key().toULongLong(), 0xff000000u | it.value().toInt());
        for (auto u : j["vertices"].toArray())
            p.mesh.vertices << v(u);
        for (auto u : j["indices"].toArray()) {
            int k = u.toInt(-1);
            if (k < 0 || k >= p.mesh.vertices.size())
                return false;
            p.mesh.indices << k;
        }
        if (p.mesh.indices.size() % 3 || (!p.group && p.mesh.vertices.isEmpty()))
            return false;
        s.parts << p;
    }
    s.paint = o["paint"].toObject();
    s.res = o["res"].toInt();
    s.frames = o["frames"].toInt();
    s.fps = o["fps"].toInt();
    s.dirs = o["dirs"].toInt();
    if (!QList<int>{32, 64, 128, 256, 512}.contains(s.res) || s.frames < 1 || s.frames > 120 ||
        s.fps < 1 || s.fps > 60 || s.dirs < 1 || s.dirs > 32)
        return false;
    s.angle = o["angle"].toDouble();
    s.pitch = o["pitch"].toDouble();
    s.zoom = o["zoom"].toDouble();
    s.outline = o["outline"].toBool();
    s.quant = o["quant"].toBool();
    s.dither = o["dither"].toBool();
    s.clip = o["clip"].toString();
    s.clips = o["clips"].toObject();
    s.styles = o["styles"].toObject();
    s.variants = o["variants"].toObject();
    s.locks = o["locks"].toObject();
    s.markers = o["markers"].toObject();
    for (auto k : s.clips.keys())
        if (!safe(k))
            return false;
    s.apply(o["settings"].toObject());
    s.target = v(o["target"]);
    s.smooth = o["smooth"].toBool();
    s.easeIn = qBound(0., o["easeIn"].toDouble(), 1.);
    s.easeOut = qBound(0., o["easeOut"].toDouble(1), 1.);
    s.transpose = o["transpose"].toBool();
    s.transparent = o["transparent"].toBool(true);
    if (!s.names().contains(s.clip) || s.zoom < .1 || s.zoom > 10 || fabs(s.angle) > 360 ||
        fabs(s.pitch) > 90)
        return false;
    if (!s.rig.read(o["rig"].toObject()))
        return false;
    s.rigBackup = o["rigBackup"].toObject();
    *this = s;
    return true;
}
QString Scene::exportSheet(QString dir, bool loose) const {
    if (qint64(res) * res * frames * dirs > 64000000)
        return "Atlas demasiado grande. Reduce la resolución o los cuadros.";
    QDir d(dir);
    if (!d.mkpath("."))
        return "No se pudo crear la carpeta";
    QImage atlas(res * (transpose ? dirs : frames), res * (transpose ? frames : dirs),
                 QImage::Format_ARGB32);
    atlas.fill(transparent ? 0 : qRgb(255, 255, 255));
    QPainter painter(&atlas);
    A data;
    for (int row = 0; row < dirs; row++)
        for (int f = 0; f < frames; f++) {
            float yaw = angle + row * 360.f / dirs;
            auto img = render(f, yaw);
            if (!transparent) {
                QImage bg(res, res, QImage::Format_ARGB32);
                bg.fill(Qt::white);
                QPainter brush(&bg);
                brush.drawImage(0, 0, img);
                brush.end();
                img = bg;
            }
            int x = f * res, y = row * res;
            if (transpose)
                std::swap(x, y);
            painter.drawImage(x, y, img);
            if (loose && !img.save(d.filePath(QString("%1_%2_%3.png").arg(clip).arg(row).arg(f))))
                return "Error al escribir PNG";
            data.append(J{{"row", row},
                          {"yaw", yaw},
                          {"frame", f},
                          {"duration_ms", 1000. / fps},
                          {"x", x},
                          {"y", y},
                          {"w", res},
                          {"h", res},
                          {"origin", A{res / 2, res / 2}}});
        }
    painter.end();
    if (!atlas.save(d.filePath(clip + ".png")))
        return "Error al guardar atlas";
    QSaveFile file(d.filePath(clip + ".json"));
    auto bytes = QJsonDocument(J{{"animation", clip}, {"fps", fps}, {"frames", data}}).toJson();
    if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size() || !file.commit())
        return "Error al guardar JSON";
    return {};
}
