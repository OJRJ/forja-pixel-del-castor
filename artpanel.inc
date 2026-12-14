// Inside Studio::inspect. All controls use the editor's existing undo transactions.
auto recipe = new QComboBox;
recipe->setObjectName("inkPreset");
recipe->addItems(InkSettings::names());
recipe->setCurrentIndex(s.art.kind);
looks->addWidget(recipe);
connect(recipe, &QComboBox::activated, this, [this](int i) {
    record("Estilo artesanal");
    s.illustrate(i);
    requestPanel();
    updateViews();
});
if (s.art.kind) {
    slider(looks, "Nivel de estilización", s.art.amount, 0, 100);
    auto camera = new QComboBox;
    camera->setObjectName("inkCamera");
    camera->addItems(
        {"Cámara y pose actuales", "Frontal ¾", "Lateral ¾", "Top-down suave", "Isométrico orgánico"});
    camera->setCurrentIndex(s.art.pose);
    looks->addWidget(camera);
    connect(camera, &QComboBox::activated, this, [this](int i) {
        record("Cámara y pose");
        s.frameSprite(i);
        updateViews();
    });
    button(looks, "Comparar las tres vistas", [this] {
        layoutMode->setCurrentIndex(8);
    })->setObjectName("compareInk");
    if (surface)
        button(looks, "Retocar este cuadro…", [this] {
            stop();
            surface = false;
            layoutMode->setCurrentIndex(1);
            setTool(Pen);
            requestPanel();
            properties->verticalScrollBar()->setValue(0);
        })->setObjectName("retouchInk");
    auto shapes = section(looks, "Forma y sombras", folded);
    slider(shapes, "Intensidad 3D", s.art.volume, 0, 100);
    slider(shapes, "Simplificación de volumen", s.art.simplify, 0, 100);
    slider(shapes, "Sombras por bloques", s.art.block, 0, 100);
    slider(shapes, "Tonos por material", s.art.tones, 2, 3);
    slider(shapes, "Suavidad de forma", s.art.smooth, 0, 100);
    auto finishBox = section(looks, "Acabado artesanal", folded);
    slider(finishBox, "Limpieza de clusters", s.art.clean, 0, 100);
    slider(finishBox, "Detalle manual", s.art.detail, 0, 100);
    slider(finishBox, "Ruido controlado", s.art.noise, 0, 100);
    slider(finishBox, "Variación de tono", s.art.shift, 0, 100);
    slider(finishBox, "Saturación · sombra", s.art.shadowSat, 0, 160);
    slider(finishBox, "Saturación · base", s.art.midSat, 0, 160);
    slider(finishBox, "Saturación · luz", s.art.lightSat, 0, 160);
}
