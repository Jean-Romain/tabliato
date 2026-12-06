#include "mainwindowui.h"
#include "flowlayout.h"

#include <QFormLayout>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QElapsedTimer>
#include <QLocale>
#include <QRegularExpression>
#include <QScrollArea>
#include <QStyle>
#include <QVBoxLayout>

namespace {

const QString ICONS = QStringLiteral(":/icons/ressources/icons/");

QIcon icon(const QString &name) { return QIcon(ICONS + name); }
QIcon uiIcon(const QString &name) { return QIcon(ICONS + "ui/" + name + ".svg"); }   // monochrome set of the main window

// Re-applies the style sheet of a widget whose dynamic property changed
void repolish(QWidget *w) { w->style()->unpolish(w); w->style()->polish(w); }

// Keeps a menu open when one of its checkable actions is clicked, so that several can be toggled in a row
class StayOpen : public QObject
{
public:
    using QObject::QObject;
    bool eventFilter(QObject *watched, QEvent *event) override
    {
        if (event->type() == QEvent::MouseButtonRelease)
            if (QAction *a = static_cast<QMenu *>(watched)->activeAction(); a && a->isCheckable() && a->isEnabled())
            {
                a->trigger();
                return true;
            }
        return false;
    }
};

// A tool bar button opening a menu
QToolButton *menuButton(const QString &text, const QList<QAction *> &actions, const QIcon &icon = QIcon())
{
    QToolButton *b = new QToolButton;
    b->setText(text.isEmpty() ? text : text + "  ▾");
    b->setIcon(icon);
    b->setToolButtonStyle(text.isEmpty() ? Qt::ToolButtonIconOnly : Qt::ToolButtonTextOnly);
    b->setPopupMode(QToolButton::InstantPopup);
    b->setObjectName("menuButton");
    QMenu *menu = new QMenu(b);
    menu->addActions(actions);
    b->setMenu(menu);
    return b;
}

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

QFrame *line(QFrame::Shape shape = QFrame::HLine)
{
    QFrame *f = new QFrame;
    f->setFrameShape(shape);
    f->setObjectName("separator");   // styled in ressources/style/tabliato.qss
    return f;
}

// Section of the "Partition" tab: an upper case title and a form.
QFormLayout *section(QVBoxLayout *parent, const QString &title)
{
    QLabel *label = new QLabel(title.toUpper());
    label->setProperty("section", true);
    parent->addWidget(label);
    QFormLayout *form = new QFormLayout;
    form->setLabelAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    form->setHorizontalSpacing(10);
    form->setVerticalSpacing(7);
    parent->addLayout(form);
    return form;
}

// A page of a tab, scrolled when the window is too small for it.
QScrollArea *scrolled(QWidget *contents)
{
    QScrollArea *area = new QScrollArea;
    area->setWidget(contents);
    area->setWidgetResizable(true);
    area->setFrameShape(QFrame::NoFrame);
    area->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    area->setObjectName("tabPage");
    return area;
}

} // namespace

namespace Ui {

void MainWindow::setupUi(QMainWindow *window)
{
    window->setObjectName("MainWindow");
    window->setWindowTitle("Tabliato");
    window->resize(1440, 900);
    window->setDockOptions(QMainWindow::AnimatedDocks | QMainWindow::AllowTabbedDocks);

    createActions(window);
    createMenus(window);
    createToolBar(window);
    createInsertDock(window);       // before the central widget, which holds it
    createCentralWidget(window);

    createFormDock(window);
    createPreviewDock(window);
    createPlayerDock(window);
    createConsoleDock(window);

    // The keyboard follows the chosen accordion and the note under the cursor; a click inserts the button.
    QObject::connect(accordion_comboBox, &QComboBox::currentTextChanged, keyboardView, &KeyboardView::setAccordion);
    auto follow = [this]() { keyboardView->showAt(melodie_textarea->toPlainText(), melodie_textarea->textCursor().position()); };
    QObject::connect(melodie_textarea, &QPlainTextEdit::cursorPositionChanged, keyboardView, follow);
    QObject::connect(melodie_textarea, &QPlainTextEdit::textChanged, keyboardView, follow);
    QObject::connect(keyboardView, &KeyboardView::buttonClicked, melodie_textarea, [this](const QString &button) {
        melodie_textarea->insertPlainText(button + " ");
        melodie_textarea->setFocus();
    });

    // Status line of the editor: cursor, engraving (the action is disabled while LilyPond runs), console
    QObject::connect(melodie_textarea, &QPlainTextEdit::cursorPositionChanged, cursorStatus, [this]() {
        const QTextCursor c = melodie_textarea->textCursor();
        cursorStatus->setText(QString("Ligne %1, col. %2").arg(c.blockNumber() + 1).arg(c.positionInBlock() + 1));
    });
    auto *engraving = new QElapsedTimer;
    QObject::connect(actionCompile_tool, &QAction::changed, compileStatus, [this, engraving]() {
        if (!actionCompile_tool->isEnabled())
        {
            engraving->start();
            compileStatus->setText("Gravure en cours…");
            compileDot->setProperty("state", "busy");
        }
        else if (engraving->isValid())
        {
            compileStatus->setText(QString("Gravure terminée en %1 s").arg(QLocale().toString(engraving->elapsed() / 1000.0, 'f', 1)));
            compileDot->setProperty("state", "done");
            engraving->invalidate();
        }
        repolish(compileDot);
    });
    QObject::connect(consoleButton, &QPushButton::clicked, consoleDock, [this]() {
        if (consoleDock->isHidden()) actionDisplayConsole->trigger();
        consoleDock->raise();
    });
}

void MainWindow::createActions(QMainWindow *w)
{
    actionNew    = action(w, "Nouveau", QString(), QKeySequence("Ctrl+N"));
    actionOpen   = action(w, "Ouvrir", QString(), QKeySequence("Ctrl+O"));
    actionSave   = action(w, "Enregister", QString(), QKeySequence("Ctrl+S"));
    actionNew->setIcon(uiIcon("new"));
    actionOpen->setIcon(uiIcon("open"));
    actionSave->setIcon(uiIcon("save"));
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

    // Checked formats are highlighted in the menus (QMenu::item:checked in ressources/style/tabliato.qss)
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

    actionNew_tool     = action(w, "Nouveau");
    actionNew_tool->setToolTip("Nouveau document");
    actionSave_tool    = action(w, "Enregistrer");
    actionOpen_tool    = action(w, "Ouvrir");
    actionUndo_tool    = action(w, "Annuler");
    actionRedo_tool    = action(w, "Rétablir");
    actionCompile_tool = action(w, "Graver la partition");
    actionNew_tool->setIcon(uiIcon("new"));
    actionSave_tool->setIcon(uiIcon("save"));
    actionOpen_tool->setIcon(uiIcon("open"));
    actionUndo_tool->setIcon(uiIcon("undo"));
    actionRedo_tool->setIcon(uiIcon("redo"));
    actionCompile_tool->setIcon(uiIcon("engrave"));
    actionCompile_tool->setToolTip("Graver la partition (F6)");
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
    toolBar->setFloatable(false);
    toolBar->setIconSize(QSize(18, 18));
    toolBar->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);

    // Logo and document: name and state, read from the window title ("*Tabliato - name" when modified)
    QLabel *logo = new QLabel;
    logo->setPixmap(uiIcon("logo").pixmap(30, 30));
    logo->setContentsMargins(4, 0, 8, 0);
    toolBar->addWidget(logo);

    QWidget *document = new QWidget;
    QVBoxLayout *documentLayout = new QVBoxLayout(document);
    documentLayout->setContentsMargins(0, 0, 14, 0);
    documentLayout->setSpacing(0);
    QLabel *documentName = new QLabel("Sans titre");
    documentName->setObjectName("documentName");
    QLabel *documentState = new QLabel("nouveau document");
    documentState->setObjectName("documentState");
    documentLayout->addWidget(documentName);
    documentLayout->addWidget(documentState);
    toolBar->addWidget(document);
    QObject::connect(w, &QWidget::windowTitleChanged, documentName, [documentName, documentState](const QString &title) {
        const bool modified = title.startsWith('*');
        QString name = title.mid(modified ? 1 : 0);
        name.remove(QRegularExpression("^Tabliato( - )?"));
        documentName->setText(name.isEmpty() ? "Tabliato" : name);
        documentState->setText(modified ? "modifié" : name == "Sans titre" ? "nouveau document" : "enregistré");
    });

    toolBar->addSeparator();
    toolBar->addActions({actionNew_tool, actionOpen_tool, actionSave_tool});
    toolBar->addActions({actionUndo_tool, actionRedo_tool});
    for (QAction *a : {actionUndo_tool, actionRedo_tool})
        if (QToolButton *b = qobject_cast<QToolButton *>(toolBar->widgetForAction(a)))
            b->setToolButtonStyle(Qt::ToolButtonIconOnly);

    QWidget *spacer = new QWidget;
    spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    toolBar->addWidget(spacer);

    toolBar->addWidget(menuButton("Exemples", {actionOpenExBase, actionOpenExAnacrouse, actionOpenExAccords, actionOpenExNotes, actionOpenExRythme}));

    // The export formats: the same checkable actions as in the menu Outils
    const QList<QPair<QAction *, QString>> formats = {
        {actionExportPDF_tool, "PDF"}, {actionExportPNG_tool, "PNG"}, {actionExportMIDI_tool, "MIDI"},
        {actionExportWAV_tool, "Audio"}, {actionExportLY_tool, "LilyPond"}};
    QToolButton *exportButton = menuButton("Exporter", {actionExportPDF_tool, actionExportPNG_tool, actionExportMIDI_tool, actionExportWAV_tool, actionExportLY_tool});
    exportButton->menu()->setToolTipsVisible(true);
    exportButton->menu()->installEventFilter(new StayOpen(exportButton->menu()));
    toolBar->addWidget(exportButton);

    // The button says which formats are checked
    auto showFormats = [exportButton, formats]() {
        QStringList checked;
        for (const auto &format : formats)
            if (format.first->isChecked()) checked << format.second;
        const QString list = checked.isEmpty() ? "aucun" : checked.size() <= 3 ? checked.join(", ") : QString("%1 formats").arg(checked.size());
        exportButton->setText("Exporter : " + list + "  ▾");
        exportButton->setToolTip("Formats enregistrés à côté du fichier à chaque gravure : " + (checked.isEmpty() ? "aucun" : checked.join(", ")));
    };
    for (const auto &format : formats)
        QObject::connect(format.first, &QAction::toggled, exportButton, showFormats);
    showFormats();

    toolBar->addAction(actionCompile_tool);
    if (QToolButton *b = qobject_cast<QToolButton *>(toolBar->widgetForAction(actionCompile_tool)))
        b->setObjectName("compileButton");   // accent colour, styled in ressources/style/tabliato.qss

    QToolButton *help = menuButton(QString(), {actionHelpSyntax, actionHelpLilypond, actionSuggesstions, actionBug, actionCheckUpdate, actionAbout}, uiIcon("help"));
    help->setToolTip("Aide");
    help->setObjectName("helpButton");
    toolBar->addWidget(help);

    w->addToolBar(Qt::TopToolBarArea, toolBar);
}

void MainWindow::createCentralWidget(QMainWindow *w)
{
    centralwidget = new QWidget(w);
    centralwidget->setObjectName("centralwidget");
    QVBoxLayout *layout = new QVBoxLayout(centralwidget);
    layout->setContentsMargins(10, 10, 10, 6);

    toolBox_2 = new QTabWidget(centralwidget);
    toolBox_2->setObjectName("editorTabs");
    toolBox_2->setDocumentMode(true);

    QWidget *tabPage = new QWidget;
    QVBoxLayout *tabLayout = new QVBoxLayout(tabPage);
    tabLayout->setContentsMargins(0, 8, 0, 0);
    tabLayout->setSpacing(8);
    tabLayout->addWidget(insertTextDock);

    // The editor and its status line form one card
    QFrame *card = new QFrame;
    card->setObjectName("editorCard");
    QVBoxLayout *cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(1, 1, 1, 1);
    cardLayout->setSpacing(0);
    melodie_textarea = new CodeEditor(tabPage);
    melodie_textarea->setFont(QFont("DejaVu Sans Mono", 10));
    cardLayout->addWidget(melodie_textarea);

    QWidget *status = new QWidget;
    status->setObjectName("editorStatus");
    QHBoxLayout *statusLayout = new QHBoxLayout(status);
    statusLayout->setContentsMargins(12, 5, 12, 5);
    statusLayout->setSpacing(8);
    compileDot = new QLabel;
    compileDot->setObjectName("statusDot");
    compileStatus = new QLabel("Pas encore gravé");
    cursorStatus = new QLabel("Ligne 1, col. 1");
    QLabel *legend = new QLabel("<b style='color:#2457c5'>p</b> poussé · <b style='color:#c2410c'>t</b> tiré");
    legend->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    consoleButton = new QPushButton("Console");
    consoleButton->setObjectName("linkButton");
    consoleButton->setCursor(Qt::PointingHandCursor);
    // The texts may be cut when the editor is narrow
    for (QLabel *label : {compileStatus, cursorStatus, legend})
        label->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    compileStatus->setMinimumWidth(40);
    cursorStatus->setMinimumWidth(40);
    statusLayout->addWidget(compileDot);
    statusLayout->addWidget(compileStatus, 3);
    statusLayout->addSpacing(10);
    statusLayout->addWidget(cursorStatus, 2);
    statusLayout->addWidget(legend, 3);
    statusLayout->addSpacing(10);
    statusLayout->addWidget(consoleButton);
    cardLayout->addWidget(status);
    tabLayout->addWidget(card);
    toolBox_2->addTab(tabPage, "Tablature");

    QWidget *lyricsPage = new QWidget;
    QVBoxLayout *lyricsLayout = new QVBoxLayout(lyricsPage);
    lyricsLayout->setContentsMargins(0, 8, 0, 0);
    lyrics_textarea = new QPlainTextEdit(lyricsPage);
    lyricsLayout->addWidget(lyrics_textarea);
    toolBox_2->addTab(lyricsPage, "Paroles");

    layout->addWidget(toolBox_2);
    w->setCentralWidget(centralwidget);
}

void MainWindow::createFormDock(QMainWindow *w)
{
    formDock = dock(w, "formDock", "Informations", QDockWidget::NoDockWidgetFeatures);
    formDock->setTitleBarWidget(new QWidget);   // the tabs are the title
    formDock->setMinimumWidth(330);   // the fields of the "Partition" tab fit

    formTabs = new QTabWidget;
    formTabs->setObjectName("formTabs");
    formTabs->setDocumentMode(true);
    formTabs->addTab(createPartitionPage(), "Partition");
    formTabs->addTab(createKeyboardPage(), "Clavier");

    formDock->setWidget(formTabs);
    w->addDockWidget(Qt::LeftDockWidgetArea, formDock);
}

QWidget *MainWindow::createPartitionPage()
{
    QWidget *contents = new QWidget;
    contents->setObjectName("panel");
    QVBoxLayout *layout = new QVBoxLayout(contents);
    layout->setContentsMargins(16, 14, 16, 16);
    layout->setSpacing(8);

    // Main information
    QFormLayout *main = section(layout, "Informations principales");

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
    accordion_comboBox->setMinimumContentsLength(12);
    main->addRow("Accordéon", accordion_comboBox);

    layout->addSpacing(6);
    layout->addWidget(line());
    layout->addSpacing(4);

    // Secondary information
    QFormLayout *secondary = section(layout, "Informations secondaires");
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

    layout->addSpacing(6);
    layout->addWidget(line());
    layout->addSpacing(4);

    // Layout
    QFormLayout *page = section(layout, "Mise en page");
    // CADB / Corgeron as a segmented control
    QFrame *format = new QFrame;
    format->setObjectName("segmented");
    QHBoxLayout *formatLayout = new QHBoxLayout(format);
    formatLayout->setContentsMargins(3, 3, 3, 3);
    formatLayout->setSpacing(2);
    cadb_radio = new QRadioButton("CADB");
    cadb_radio->setChecked(true);
    cogeron_radio = new QRadioButton("Corgeron");
    for (QRadioButton *radio : {cadb_radio, cogeron_radio})
    {
        radio->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        radio->setCursor(Qt::PointingHandCursor);
        formatLayout->addWidget(radio);
    }
    page->addRow("Format", format);

    checkBoxDisplayFinger = new QCheckBox("Ne pas afficher");
    checkBoxDisplayFinger->setObjectName("switch");   // drawn as a switch
    page->addRow("Doigté", checkBoxDisplayFinger);

    policeSize_comboBox = new QComboBox;
    policeSize_comboBox->addItems({"Petit", "Normal", "Gros", "Très gros"});
    policeSize_comboBox->setCurrentIndex(1);
    page->addRow("Police", policeSize_comboBox);

    // Same label column in the three sections, so that the fields line up
    for (QFormLayout *form : {main, secondary, page})
        for (int row = 0; row < form->rowCount(); ++row)
            if (QLayoutItem *item = form->itemAt(row, QFormLayout::LabelRole))
                if (item->widget()) item->widget()->setFixedWidth(92);

    layout->addStretch();
    return scrolled(contents);
}

QWidget *MainWindow::createKeyboardPage()
{
    QWidget *contents = new QWidget;
    contents->setObjectName("panel");
    QVBoxLayout *layout = new QVBoxLayout(contents);
    layout->setContentsMargins(16, 14, 16, 16);
    keyboardView = new KeyboardView;
    layout->addWidget(keyboardView);
    layout->addStretch();
    return scrolled(contents);
}

void MainWindow::createPreviewDock(QMainWindow *w)
{
    previewDock = dock(w, "previewDock", "Aperçu", QDockWidget::DockWidgetMovable);
    previewDock->setMinimumSize(347, 157);

    QWidget *contents = new QWidget;
    QVBoxLayout *layout = new QVBoxLayout(contents);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    zoomOutPushButton = iconButton("zoom-out.svg", "Zoom arrière");
    zoomOutPushButton->setIcon(uiIcon("zoom-out"));
    pdfZoomSlider = new QSlider(Qt::Horizontal);
    pdfZoomSlider->setEnabled(false);
    pdfZoomSlider->setRange(10, 150);
    pdfZoomSlider->setSingleStep(2);
    pdfZoomSlider->setValue(75);
    pdfZoomSlider->setVisible(false);   // still drives the zoom (MainWindow); its value is shown as a percentage
    zoomInPushButton       = iconButton("zoom-in.svg", "Zoom avant");
    zoomFitPushButton      = iconButton("zoom-fit-best.svg", "Ajuster à la fenêtre");
    previousPagePushButton = iconButton("go-previous.svg", "Page précédente");
    nextPagePushButton     = iconButton("go-next.svg", "Page suivante");
    zoomInPushButton->setIcon(uiIcon("zoom-in"));
    zoomFitPushButton->setIcon(uiIcon("fit"));
    previousPagePushButton->setIcon(uiIcon("previous"));
    nextPagePushButton->setIcon(uiIcon("next"));
    QLabel *zoom = new QLabel("75 %");
    zoom->setObjectName("zoomLabel");
    zoom->setAlignment(Qt::AlignCenter);
    zoom->setMinimumWidth(44);
    QObject::connect(pdfZoomSlider, &QSlider::valueChanged, zoom, [zoom](int value) { zoom->setText(QString("%1 %").arg(value)); });

    QWidget *header = new QWidget;
    header->setObjectName("previewBar");
    QHBoxLayout *bar = new QHBoxLayout(header);
    bar->setContentsMargins(12, 4, 8, 4);
    bar->setSpacing(2);
    QLabel *title = new QLabel("Aperçu");
    title->setProperty("heading", true);
    bar->addWidget(title);
    bar->addStretch();
    bar->addWidget(previousPagePushButton);
    bar->addWidget(nextPagePushButton);
    bar->addSpacing(6);
    bar->addWidget(line(QFrame::VLine));
    bar->addSpacing(6);
    bar->addWidget(zoomOutPushButton);
    bar->addWidget(pdfZoomSlider);
    bar->addWidget(zoom);
    bar->addWidget(zoomInPushButton);
    bar->addWidget(zoomFitPushButton);
    layout->addWidget(header);

    scrollArea = new QScrollArea;   // its widget is the PdfViewer (MainWindow)
    scrollArea->setWidgetResizable(true);
    scrollArea->setObjectName("pdfArea");
    layout->addWidget(scrollArea);

    previewDock->setTitleBarWidget(new QWidget);   // "Aperçu" is in the bar above
    previewDock->setWidget(contents);
    w->addDockWidget(Qt::RightDockWidgetArea, previewDock);
}

void MainWindow::createPlayerDock(QMainWindow *w)
{
    playerDock = new QToolBar("Lecteur de musique", w);
    playerDock->setObjectName("playerDock");   // used by saveState() / restoreState()
    playerDock->setMovable(false);
    playerDock->setFloatable(false);

    QWidget *contents = new QWidget;
    contents->setObjectName("playerBar");
    QHBoxLayout *layout = new QHBoxLayout(contents);
    layout->setContentsMargins(10, 6, 10, 6);
    layout->setSpacing(10);

    play_pushButton = iconButton("play.svg", "Lecture / Pause");
    play_pushButton->setIcon(uiIcon("play"));             // MainWindow switches it to ui/pause.svg
    play_pushButton->setProperty("transport", "main");   // styled in ressources/style/tabliato.qss
    play_pushButton->setIconSize(QSize(18, 18));
    stop_pushButton = iconButton("stop.svg", "Stop");
    stop_pushButton->setIcon(uiIcon("stop"));
    stop_pushButton->setProperty("transport", true);
    time_slider = new QSlider(Qt::Horizontal);
    time_slider->setMaximum(100);
    time_label = new QLabel("0:00");
    time_label->setMinimumWidth(40);
    layout->addWidget(play_pushButton);
    layout->addWidget(stop_pushButton);
    layout->addWidget(time_slider, 1);
    layout->addWidget(time_label);
    layout->addWidget(line(QFrame::VLine));

    sf2_combobox = new QComboBox;   // filled by MainWindow::initSf2ComboBox
    sf2_combobox->setToolTip("Fichier de rendu midi");
    sf2_combobox->setMinimumWidth(200);
    showsf2ddl_pushButton = iconButton("more.svg", "Télécharger d'autres fontes sonores");
    showsf2ddl_pushButton->setIcon(uiIcon("more"));
    layout->addWidget(new QLabel("Son"));
    layout->addWidget(sf2_combobox);
    layout->addWidget(showsf2ddl_pushButton);

    playerDock->addWidget(contents);
    w->addToolBar(Qt::BottomToolBarArea, playerDock);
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

void MainWindow::createInsertDock(QMainWindow *)
{
    // Groups of buttons that wrap to the next line when the editor is narrow
    insertTextDock = new QFrame;
    insertTextDock->setObjectName("insertBar");   // styled in ressources/style/tabliato.qss
    FlowLayout *flow = new FlowLayout(insertTextDock, 14, 2);
    flow->setContentsMargins(10, 3, 6, 3);

    auto group = [&]() {
        QWidget *w = new QWidget;
        QHBoxLayout *l = new QHBoxLayout(w);
        l->setContentsMargins(0, 0, 0, 0);
        l->setSpacing(2);
        flow->addWidget(w);
        return l;
    };

    QHBoxLayout *titleGroup = group();
    QLabel *title = new QLabel("Insertion rapide");
    title->setProperty("heading", true);
    title->setMinimumHeight(32);
    titleGroup->addWidget(title);

    QHBoxLayout *current = nullptr;
    auto add = [&](const QString &iconName, const QString &toolTip) {
        QPushButton *b = iconButton(iconName, toolTip);
        b->setFixedSize(32, 32);
        b->setIconSize(QSize(20, 20));
        current->addWidget(b);
        return b;
    };

    current = group();   // rests
    rest1   = add("rest1.svg", "Pause (r1)");
    rest2   = add("rest2.svg", "Demi-pause (r2)");
    rest4   = add("rest4.svg", "Soupir (r4)");
    rest8   = add("rest8.svg", "Demi-soupir (r8)");
    rest16  = add("rest16.svg", "Quart de soupir (r16)");
    rest32  = add("rest32.svg", "Huitième de soupir (r32)");
    rest64  = add("rest64.svg", "Seizième de soupir (r64)");
    rest128 = add("rest128.svg", "Trente-deuxième de soupir (r128)");
    current = group();   // bars and repeats
    beginbar     = add("beginbar.svg", "Barre de début");
    endbar       = add("endbar.svg", "Barre de fin");
    beginrepaeat = add("beginrepeat.svg", "Début de reprise");
    endrepeat    = add("endrepeat.svg", "Fin de reprise");
    current = group();   // ties and slurs
    tie   = add("tie.svg", "Liaison de prolongation (~)");
    slurs = add("slurs.svg", "Liaison d'expression ( )");
}

} // namespace Ui
