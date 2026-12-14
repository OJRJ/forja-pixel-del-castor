if (!surface) {
    auto guide = section(panel, "Retoque guiado", folded);
    auto target = new QComboBox;
    target->addItems(
        {"Ojos", "Hocico y dientes", "Patas y manos", "Sombras", "Contornos", "Pelaje y cola"});
    target->setCurrentIndex(guideZone);
    guide->addWidget(target);
    auto suggestion = label(guide, QStringList{"Reserva un píxel claro en cada ojo.",
                                               "Separa los dientes y perfila la nariz.",
                                               "Distingue los dedos con dos marcas cortas.",
                                               "Agrupa los píxeles oscuros bajo el hocico.",
                                               "Borra tramos de borde del lado iluminado.",
                                               "Prueba parejas de píxeles junto a una sombra."}
                                       .at(guideZone));
    suggestion->setWordWrap(true);
    connect(target, &QComboBox::activated, this, [this](int i) {
        guideZone = i;
        requestPanel();
    });
    auto inks = row(guide);
    auto strips = QStringList{"271521 482331 fff6d6", "40212a ffd58a fff2cc", "391a24 683335 995047",
                              "512531 884030 aa5132", "301c29 612b2c aa5132", "8a4131 db873e ffc660"};
    for (auto hex : strips[guideZone].split(' ')) {
        QColor c("#" + hex);
        auto b = button(
            inks, "",
            [this, c] {
                brush = c;
                setTool(Pen);
                requestPanel();
            },
            c.name());
        b->setStyleSheet("background:" + c.name() + ";border:1px solid " +
                         (c == brush ? "white" : "#505054") + ";");
        b->setMinimumHeight(22);
    }
    auto toolsLine = row(guide);
    for (int t = Pen; t <= Restore; ++t) {
        auto b = button(toolsLine, QStringList{"Lápiz", "Borrar", "Restaurar"}[t - Pen], [this, t] {
            setTool(t);
            requestPanel();
        });
        b->setCheckable(true);
        b->setChecked(tool == t);
    }
    label(guide, "Mayús + clic toma color. Restaurar recupera el acabado generado. Los cambios se "
                 "guardan por cuadro, giro y resolución.")
        ->setWordWrap(true);
}
