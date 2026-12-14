#pragma once
// Each recipe is a value type, so the history and the export worker use the same settings.
struct InkSettings {
    int kind = 0, amount = 100, volume = 8, simplify = 90, block = 84, line = 88, selective = 76,
        clean = 84, detail = 80, shift = 58, noise = 12, smooth = 70, tones = 3, edge = 2,
        shadowSat = 105, midSat = 100, lightSat = 92, pose = 0;
    bool operator==(const InkSettings &) const = default;
    static QStringList names() {
        return {"Acabado automático", "Artesanal suave", "RPG dibujado a mano", "Animal ilustrado",
                "Top-down pintado",   "Contorno suave",  "Sombras por bloques"};
    }
    void preset(int i) {
        static const InkSettings styles[] = {
            {},
            {1, 100, 12, 87, 63, 77, 80, 84, 50, 42, 8, 85, 3, 1, 96, 93, 87},
            {2, 100, 15, 72, 82, 100, 48, 68, 85, 78, 21, 54, 3, 0, 107, 105, 94},
            {3, 100, 4, 94, 86, 98, 75, 90, 92, 62, 18, 73, 3, 2, 107, 102, 91},
            {4, 100, 6, 90, 95, 92, 57, 93, 68, 72, 12, 60, 2, 2, 92, 108, 96},
            {5, 100, 17, 80, 71, 74, 90, 80, 61, 49, 10, 90, 3, 1, 92, 97, 84},
            {6, 100, 0, 100, 100, 100, 35, 100, 42, 85, 6, 40, 2, 0, 112, 106, 95}};
        int previous = pose;
        *this = styles[qBound(0, i, 6)];
        pose = previous;
    }
    using Field = int InkSettings::*;
    static auto fields() {
        return std::array<Field, 18>{
            &InkSettings::kind,      &InkSettings::amount,   &InkSettings::volume,
            &InkSettings::simplify,  &InkSettings::block,    &InkSettings::line,
            &InkSettings::selective, &InkSettings::clean,    &InkSettings::detail,
            &InkSettings::shift,     &InkSettings::noise,    &InkSettings::smooth,
            &InkSettings::tones,     &InkSettings::edge,     &InkSettings::shadowSat,
            &InkSettings::midSat,    &InkSettings::lightSat, &InkSettings::pose};
    }
    A save() const {
        A a;
        for (auto field : fields())
            a.append(this->*field);
        return a;
    }
    void read(A a) {
        *this = {};
        if (a.size() != 18)
            return;
        int i = 0;
        for (auto field : fields()) {
            int max = i == 0 ? 6 : i == 12 || i == 13 ? 3 : i == 17 ? 4 : i >= 14 ? 160 : 100;
            this->*field = qBound(i == 12 ? 2 : 0, a.at(i).toInt(this->*field), max);
            ++i;
        }
    }
};
