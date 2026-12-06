#include "mainwindowui.h"

#include <QFormLayout>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QVBoxLayout>

namespace {

const QString ICONS = QStringLiteral(":/icons/ressources/icons/");

QIcon icon(const QString &name) { return QIcon(ICONS + name); }

QAction *action(QMainWindow *window, const QString &text, const QString &iconName = QString(),
                const QKeySequence &shortcut = QKeySequence())
{
    QAction *a = new QAction(text, window);
    if (!iconName.isEmpty()) a->setIcon(icon(iconName));
    if (!shortcut.isEmpty()) a->setShortcut(shortcut);
    return a;
}

QAction *checkable(QMainWindow *window, const QString &text, const QString &iconName = QString(), bool checked = false)
{
    QAction *a = action(window, text, iconName);
    a->setCheckable(true);
    a->setChecked(checked);
    return a;
}

// A flat button showing only an icon, as in the tool rows of the docks.
QPushButton *iconButton(const QString &iconName, const QString &toolTip, QWidget *parent = nullptr)
{
    QPushButton *b = new QPushButton(parent);
    b->setIcon(icon(iconName));
    b->setToolTip(toolTip);
    b->setFlat(true);
    return b;
}

QDockWidget *dock(QMainWindow *window, const QString &objectName, const QString &title, QDockWidget::DockWidgetFeatures features)
{
    QDockWidget *d = new QDockWidget(title, window);
    d->setObjectName(objectName);   // used by saveState() / restoreState()
    d->setFeatures(features);
    return d;
}

// Group of the information dock: a titled card holding a form.
QFormLayout *card(QVBoxLayout *parent, const QString &title)
{
    QGroupBox *box = new QGroupBox(title);
    box->setProperty("card", true);   // styled in ressources/style/tabliato.qss
    QFormLayout *form = new QFormLayout(box);
    form->setLabelAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    parent->addWidget(box);
    return form;
}

} // namespace

namespace Ui {

void MainWindow::setupUi(QMainWindow *window)
{
    window->setObjectName("MainWindow");
    window->setWindowTitle("Tabliato");
    window->resize(1162, 1318);
    window->setDockOptions(QMainWindow::AnimatedDocks | QMainWindow::AllowTabbedDocks);

    createActions(window);
    createMenus(window);
    createToolBar(window);
    createCentralWidget(window);

    // Same order as the former form: it decides the stacking of the docks sharing an area.
    createFormDock(window);
    createPreviewDock(window);
    createPlayerDock(window);
    createConsoleDock(window);
    createInsertDock(window);
}

void MainWindow::createActions(QMainWindow *w)
{
    actionNew    = action(w, "Nouveau", "new.svg", QKeySequence("Ctrl+N"));
    actionOpen   = action(w, "Ouvrir", "open.svg", QKeySequence("Ctrl+O"));
    actionSave   = action(w, "Enregister", "save.svg", QKeySequence("Ctrl+S"));
    actionSaveAs = action(w, "Enregister sous", QString(), QKeySequence("Ctrl+Shift+S"));

    actionOpenExBase      = action(w, "Base");
    actionOpenExAnacrouse = action(w, "Anacrouse");
    actionOpenExAccords   = action(w, "Accords");
    actionOpenExNotes     = action(w, "Notes et boutons");
    actionOpenExRythme    = action(w, "Rythme spécial");

    actionOpenKeyboardDir = action(w, "Claviers");
    actionOpenSf2Dir      = action(w, "Soundfonts");

    actionCompile = action(w, "Compiler", "compile.svg", QKeySequence("F6"));
    actionSlowCPU = checkable(w, "CPU faible performance");
    actionSlowCPU->setToolTip("Cochez si votre ordinateur est lent à produire les tablatures");

    actionExportPDF_tool  = checkable(w, "Exporter au format pdf", "pdf.svg", true);
    actionExportPNG_tool  = checkable(w, "Exporter au format png", "png.svg");
    actionExportMIDI_tool = checkable(w, "Exporter au format midi", "midi.svg");
    actionExportWAV_tool  = checkable(w, "Exporter au format audio", "wav.svg");
    actionExportLY_tool   = checkable(w, "Exporter au format Lilypond", "ly.svg");

    actionDisplayToolBar      = checkable(w, "Barre d'outils");
    actionDisplayConsole      = checkable(w, "Console");
    actionDisplayInsertFast   = checkable(w, "Insertion rapide");
    actionDisplayInformations = checkable(w, "Informations et options");
    actionDisplayPlayer       = checkable(w, "Lecteur de musique");
    actionDisplayPreview      = checkable(w, "Prévisualisation");

    actionInsertRepeat      = action(w, "Insérer une reprise", "repeat.svg", QKeySequence("Ctrl+R"));
    actionInsertBreak       = action(w, "Insérer un saut", QString(), QKeySequence("Ctrl+B"));
    actionInsertAlternative = action(w, "Insérer une alternative", "endrepeat.svg", QKeySequence("Ctrl+Shift+A"));
    actionInsertEndBar      = action(w, "Insérer une barre de fin", "endbar.svg", QKeySequence("Ctrl+Return"));

    // Icons set at run time (MainWindow::setIcons: downloaded or not)
    actionBallone_Burini  = action(w, "Ballone Burini", "download.svg");
    actionGaillard        = action(w, "Gaillard", "download.svg");
    actionLoffet          = action(w, "Loffet (recommandée)", "download.svg");
    actionSalta_Bourroche = action(w, "Salta Bourroche", "download.svg");
    actionSerafini        = action(w, "Serafini", "download.svg");

    actionHelpTabliato = action(w, "Premiers pas");
    actionHelpSyntax   = action(w, "Manuel de Tabliato", "information.svg");
    actionHelpLilypond = action(w, "Manuel de Lilypond", "information.svg");
    actionSuggesstions = action(w, "Suggestions", "request.svg");
    actionBug          = action(w, "Signaler un bug", "bug.svg");
    actionCheckUpdate  = action(w, "Mises à jours", "update.svg");
    actionAbout        = action(w, "À propos", "information.svg");

    actionNew_tool     = action(w, "Nouveau document", "new.svg");
    actionSave_tool    = action(w, "Sauvegarder", "save.svg");
    actionOpen_tool    = action(w, "Ouvrir", "open.svg");
    actionUndo_tool    = action(w, "Annuler", "undo.svg");
    actionRedo_tool    = action(w, "Rétablir", "redo.svg");
    actionCompile_tool = action(w, "Compiler (F6)", "compile.svg");
}

void MainWindow::createMenus(QMainWindow *w)
{
    menubar = new QMenuBar(w);
    w->setMenuBar(menubar);

    QMenu *file = menubar->addMenu("Fichier");
    file->addAction(actionNew);
    file->addAction(actionOpen);
    QMenu *examples = file->addMenu("Ouvrir un exemple");
    examples->addActions({actionOpenExBase, actionOpenExAnacrouse, actionOpenExAccords, actionOpenExNotes, actionOpenExRythme});
    file->addAction(actionSave);
    file->addAction(actionSaveAs);
    file->addSeparator();
    QMenu *configuration = file->addMenu("Configuration");
    configuration->addActions({actionOpenKeyboardDir, actionOpenSf2Dir});

    QMenu *tools = menubar->addMenu("Outils");
    tools->addAction(actionCompile);
    tools->addSeparator();
    tools->addActions({actionExportPDF_tool, actionExportPNG_tool, actionExportMIDI_tool, actionExportWAV_tool, actionExportLY_tool});
    tools->addSeparator();
    tools->addMenu("Configuration")->addAction(actionSlowCPU);

    QMenu *view = menubar->addMenu("Affichage");
    view->addAction(actionDisplayToolBar);
    view->addSeparator();
    view->addActions({actionDisplayConsole, actionDisplayInsertFast, actionDisplayInformations, actionDisplayPlayer, actionDisplayPreview});

    QMenu *insert = menubar->addMenu("Insertion");
    insert->addActions({actionInsertRepeat, actionInsertBreak, actionInsertAlternative, actionInsertEndBar});

    QMenu *audio = menubar->addMenu("Audio");
    QMenu *soundfonts = audio->addMenu("Télécharger des fontes sonores");
    soundfonts->setToolTip("Télécharger des fichiers de rendu audio d'accordéon");
    soundfonts->setToolTipsVisible(true);
    soundfonts->addActions({actionBallone_Burini, actionGaillard, actionLoffet, actionSalta_Bourroche, actionSerafini});

    QMenu *help = menubar->addMenu("Aide");
    help->addActions({actionHelpSyntax, actionHelpLilypond});
    help->addSeparator();
    help->addActions({actionSuggesstions, actionBug});
    help->addSeparator();
    help->addActions({actionCheckUpdate, actionAbout});
}

void MainWindow::createToolBar(QMainWindow *w)
{
    toolBar = new QToolBar("Barre d'outils", w);
    toolBar->setObjectName("toolBar");   // used by saveState() / restoreState()
    toolBar->setMovable(false);
    toolBar->setIconSize(QSize(22, 22));
    toolBar->addActions({actionNew_tool, actionSave_tool, actionOpen_tool, actionUndo_tool, actionRedo_tool});
    toolBar->addSeparator();
    toolBar->addAction(actionCompile_tool);
    w->addToolBar(Qt::TopToolBarArea, toolBar);
}

void MainWindow::createCentralWidget(QMainWindow *w)
{
    centralwidget = new QWidget(w);
    centralwidget->setObjectName("centralwidget");
    QGridLayout *layout = new QGridLayout(centralwidget);

    toolBox_2 = new QToolBox(centralwidget);

    QWidget *tabPage = new QWidget;
    QVBoxLayout *tabLayout = new QVBoxLayout(tabPage);
    tabLayout->setContentsMargins(0, 0, 0, 0);
    melodie_textarea = new CodeEditor(tabPage);
    melodie_textarea->setFont(QFont("DejaVu Sans Mono", 10));
    tabLayout->addWidget(melodie_textarea);
    toolBox_2->addItem(tabPage, "Tablature");

    QWidget *lyricsPage = new QWidget;
    QVBoxLayout *lyricsLayout = new QVBoxLayout(lyricsPage);
    lyricsLayout->setContentsMargins(0, 0, 0, 0);
    lyrics_textarea = new QPlainTextEdit(lyricsPage);
    lyrics_textarea->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Minimum);
    lyricsLayout->addWidget(lyrics_textarea);
    toolBox_2->addItem(lyricsPage, "Paroles");

    layout->addWidget(toolBox_2, 1, 0);
    w->setCentralWidget(centralwidget);
}

void MainWindow::createFormDock(QMainWindow *w)
{
    formDock = dock(w, "formDock", "Informations", QDockWidget::DockWidgetFloatable | QDockWidget::DockWidgetMovable);
    formDock->setMinimumSize(362, 665);

    QWidget *contents = new QWidget;
    QVBoxLayout *layout = new QVBoxLayout(contents);

    // Main information
    QFormLayout *main = card(layout, "Informations principales");

    title_LineEdit = new QLineEdit;
    main->addRow("Titre", title_LineEdit);

    time_combobox = new QComboBox;
    time_combobox->addItems({"2/2", "2/4", "3/4", "3/8", "4/4", "4/2", "5/4", "6/4", "6/8", "7/4", "7/8", "8/4", "9/8", "12/8"});
    time_combobox->setFixedWidth(90);
    main->addRow("Mesure", time_combobox);

    key_combobox = new QComboBox;
    key_combobox->setIconSize(QSize(29, 20));
    const QList<QPair<QString, QString>> keys = {
        {"c \\major", "C-major.svg"}, {"g \\major", "G-major.svg"}, {"d \\major", "D-major.svg"},
        {"a \\major", "A-major.svg"}, {"e \\major", "E-major.svg"}, {"b \\major", "B-major.svg"},
        {"fis \\major", "F-sharp-major.svg"}, {"cis \\major", "C-sharp-major.svg"}};
    // Narrow on purpose: only the icon shows; the text (read by MainWindow) is the LilyPond key.
    for (const auto &key : keys)
        key_combobox->addItem(icon(key.second), key.first);
    key_combobox->setObjectName("iconCombo");   // styled in ressources/style/tabliato.qss
    key_combobox->setFixedWidth(68);
    main->addRow("Armure", key_combobox);

    tempo_comboBox = new QComboBox;
    tempo_comboBox->setIconSize(QSize(20, 20));
    const QList<QPair<QString, QString>> beats = {
        {"1", "ronde.svg"}, {"2", "blanche.svg"}, {"4", "noire.svg"},
        {"4.", "noire-dot.svg"}, {"8", "croche.svg"}, {"8.", "crochedot.svg"}};
    for (const auto &beat : beats)
        tempo_comboBox->addItem(icon(beat.second), beat.first);
    tempo_comboBox->setObjectName("iconCombo");
    tempo_comboBox->setFixedWidth(68);   // icon only, as the key
    tempo_spinBox = new QSpinBox;
    tempo_spinBox->setMaximum(999);
    tempo_spinBox->setValue(130);
    tempo_spinBox->setFixedWidth(70);
    QHBoxLayout *tempo = new QHBoxLayout;
    tempo->setSpacing(6);
    tempo->addWidget(tempo_comboBox);
    tempo->addWidget(new QLabel("="));
    tempo->addWidget(tempo_spinBox);
    tempo->addStretch();
    main->addRow("Tempo", tempo);

    rythm_comboBox = new QComboBox;        // filled by MainWindow::initRythmComboBx
    main->addRow("Rythme", rythm_comboBox);

    accordion_comboBox = new QComboBox;    // filled by MainWindow::initAccordionComboBox
    accordion_comboBox->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    accordion_comboBox->setMinimumContentsLength(18);
    main->addRow("Accordéon", accordion_comboBox);

    // Secondary information
    QFormLayout *secondary = card(layout, "Informations secondaires");
    subtitle_LineEdit   = new QLineEdit;
    composer_LineEdit   = new QLineEdit;
    poet_LineEdit       = new QLineEdit;
    instrument_LineEdit = new QLineEdit;
    tagline_LineEdit    = new QLineEdit("\\tabliato");
    secondary->addRow("Sous-titre", subtitle_LineEdit);
    secondary->addRow("Compositeur", composer_LineEdit);
    secondary->addRow("Poète", poet_LineEdit);
    secondary->addRow("Instrument", instrument_LineEdit);
    secondary->addRow("Tagline", tagline_LineEdit);

    // Layout
    QFormLayout *page = card(layout, "Mise en page");
    cadb_radio = new QRadioButton("CADB");
    cadb_radio->setChecked(true);
    cogeron_radio = new QRadioButton("Corgeron");
    QHBoxLayout *format = new QHBoxLayout;
    format->addWidget(cadb_radio);
    format->addWidget(cogeron_radio);
    format->addStretch();
    page->addRow("Format", format);

    checkBoxDisplayFinger = new QCheckBox("Ne pas afficher");
    page->addRow("Doigté", checkBoxDisplayFinger);

    policeSize_comboBox = new QComboBox;
    policeSize_comboBox->addItems({"Petit", "Normal", "Gros", "Très gros"});
    policeSize_comboBox->setCurrentIndex(1);
    page->addRow("Police", policeSize_comboBox);

    layout->addStretch();
    formDock->setWidget(contents);
    w->addDockWidget(Qt::LeftDockWidgetArea, formDock);
}

void MainWindow::createPreviewDock(QMainWindow *w)
{
    previewDock = dock(w, "previewDock", "Prévisualisation", QDockWidget::DockWidgetMovable);
    previewDock->setMinimumSize(347, 157);

    QWidget *contents = new QWidget;
    QVBoxLayout *layout = new QVBoxLayout(contents);

    scrollArea = new QScrollArea;   // its widget is the PdfViewer (MainWindow)
    scrollArea->setWidgetResizable(true);
    scrollArea->setObjectName("pdfArea");
    layout->addWidget(scrollArea);

    zoomOutPushButton = iconButton("zoom-out.svg", "Zoom arrière");
    pdfZoomSlider = new QSlider(Qt::Horizontal);
    pdfZoomSlider->setEnabled(false);
    pdfZoomSlider->setRange(10, 150);
    pdfZoomSlider->setSingleStep(2);
    pdfZoomSlider->setValue(75);
    pdfZoomSlider->setMaximumWidth(100);
    zoomInPushButton       = iconButton("zoom-in.svg", "Zoom avant");
    zoomFitPushButton      = iconButton("zoom-fit-best.svg", "Ajuster à la fenêtre");
    previousPagePushButton = iconButton("go-previous.svg", "Page précédente");
    nextPagePushButton     = iconButton("go-next.svg", "Page suivante");

    QHBoxLayout *bar = new QHBoxLayout;
    bar->addStretch();
    bar->addWidget(zoomOutPushButton);
    bar->addWidget(pdfZoomSlider);
    bar->addWidget(zoomInPushButton);
    bar->addWidget(zoomFitPushButton);
    bar->addSpacing(12);
    bar->addWidget(previousPagePushButton);
    bar->addWidget(nextPagePushButton);
    bar->addStretch();
    layout->addLayout(bar);

    previewDock->setWidget(contents);
    w->addDockWidget(Qt::RightDockWidgetArea, previewDock);
}

void MainWindow::createPlayerDock(QMainWindow *w)
{
    playerDock = dock(w, "playerDock", "Lire le morceau", QDockWidget::DockWidgetFloatable | QDockWidget::DockWidgetMovable);
    playerDock->setMinimumSize(333, 157);
    playerDock->setMaximumHeight(157);

    QWidget *contents = new QWidget;
    QVBoxLayout *layout = new QVBoxLayout(contents);

    play_pushButton = iconButton("play.svg", "Lecture / Pause");
    play_pushButton->setProperty("transport", true);   // styled in ressources/style/tabliato.qss
    stop_pushButton = iconButton("stop.svg", "Stop");
    stop_pushButton->setProperty("transport", true);
    time_slider = new QSlider(Qt::Horizontal);
    time_slider->setMaximum(100);
    time_label = new QLabel("0:00");
    QHBoxLayout *transport = new QHBoxLayout;
    transport->addWidget(play_pushButton);
    transport->addWidget(stop_pushButton);
    transport->addWidget(time_slider);
    transport->addWidget(time_label);
    layout->addLayout(transport);

    sf2_combobox = new QComboBox;   // filled by MainWindow::initSf2ComboBox
    sf2_combobox->setToolTip("Fichier de rendu midi");
    showsf2ddl_pushButton = iconButton("more.svg", "Télécharger d'autres fontes sonores");
    QHBoxLayout *soundfont = new QHBoxLayout;
    soundfont->addWidget(new QLabel("Rendu midi"));
    soundfont->addWidget(sf2_combobox);
    soundfont->addWidget(showsf2ddl_pushButton);
    soundfont->addStretch();
    layout->addLayout(soundfont);

    playerDock->setWidget(contents);
    w->addDockWidget(Qt::LeftDockWidgetArea, playerDock);
}

void MainWindow::createConsoleDock(QMainWindow *w)
{
    consoleDock = dock(w, "consoleDock", "Console de débuggage", QDockWidget::DockWidgetMovable);
    consoleDock->setMinimumSize(93, 121);

    QWidget *contents = new QWidget;
    QHBoxLayout *layout = new QHBoxLayout(contents);
    console = new QPlainTextEdit;
    console->setObjectName("console");   // dark, styled in ressources/style/tabliato.qss
    console->setFont(QFont("DejaVu Sans Mono"));
    console->setReadOnly(true);
    layout->addWidget(console);

    consoleDock->setWidget(contents);
    w->addDockWidget(Qt::BottomDockWidgetArea, consoleDock);
}

void MainWindow::createInsertDock(QMainWindow *w)
{
    insertTextDock = dock(w, "insertTextDock", "Insertion rapide", QDockWidget::DockWidgetMovable);
    insertTextDock->setSizePolicy(QSizePolicy::MinimumExpanding, QSizePolicy::Preferred);

    QWidget *contents = new QWidget;
    QGridLayout *grid = new QGridLayout(contents);

    auto add = [&](const QString &iconName, const QString &toolTip, int row, int column) {
        QPushButton *b = iconButton(iconName, toolTip);
        b->setFixedSize(40, 40);
        b->setIconSize(QSize(25, 25));
        grid->addWidget(b, row, column);
        return b;
    };

    rest1   = add("rest1.svg", "Pause (r1)", 0, 0);
    rest2   = add("rest2.svg", "Demi-pause (r2)", 0, 1);
    rest4   = add("rest4.svg", "Soupir (r4)", 0, 2);
    rest8   = add("rest8.svg", "Demi-soupir (r8)", 0, 3);
    rest16  = add("rest16.svg", "Quart de soupir (r16)", 1, 0);
    rest32  = add("rest32.svg", "Huitième de soupir (r32)", 1, 1);
    rest64  = add("rest64.svg", "Seizième de soupir (r64)", 1, 2);
    rest128 = add("rest128.svg", "Trente-deuxième de soupir (r128)", 1, 3);
    beginbar     = add("beginbar.svg", "Barre de début", 2, 0);
    endbar       = add("endbar.svg", "Barre de fin", 2, 1);
    beginrepaeat = add("beginrepeat.svg", "Début de reprise", 2, 2);
    endrepeat    = add("endrepeat.svg", "Fin de reprise", 2, 3);
    tie   = add("tie.svg", "Liaison de prolongation (~)", 3, 0);
    slurs = add("slurs.svg", "Liaison d'expression ( )", 3, 1);
    grid->setRowStretch(4, 1);

    insertTextDock->setWidget(contents);
    w->addDockWidget(Qt::LeftDockWidgetArea, insertTextDock);
}

} // namespace Ui
