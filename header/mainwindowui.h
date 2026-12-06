#ifndef MAINWINDOWUI_H
#define MAINWINDOWUI_H

// Widgets of the main window, built in code (mainwindowui.cpp). It replaces the Qt Designer form: the members keep the
// names of the former ui/mainwindow.ui, so MainWindow uses them unchanged (ui->...). The object names of the docks and
// of the tool bar must not change: QMainWindow::saveState() / restoreState() find them by name.

#include <QAction>
#include <QCheckBox>
#include <QComboBox>
#include <QDockWidget>
#include <QGroupBox>
#include <QLabel>
#include <QLineEdit>
#include <QMainWindow>
#include <QMenu>
#include <QMenuBar>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRadioButton>
#include <QScrollArea>
#include <QSlider>
#include <QSpinBox>
#include <QToolBar>
#include <QToolBox>

#include "codeeditor.h"

namespace Ui {

class MainWindow
{
public:
    void setupUi(QMainWindow *window);

    // ── Actions ──────────────────────────────────────────────────────────────────
    // File
    QAction *actionNew, *actionOpen, *actionSave, *actionSaveAs;
    QAction *actionOpenExBase, *actionOpenExAnacrouse, *actionOpenExAccords, *actionOpenExNotes, *actionOpenExRythme;
    QAction *actionOpenKeyboardDir, *actionOpenSf2Dir;
    // Tools
    QAction *actionCompile, *actionSlowCPU;
    QAction *actionExportPDF_tool, *actionExportPNG_tool, *actionExportMIDI_tool, *actionExportWAV_tool, *actionExportLY_tool;
    // View
    QAction *actionDisplayToolBar, *actionDisplayConsole, *actionDisplayInsertFast, *actionDisplayInformations;
    QAction *actionDisplayPlayer, *actionDisplayPreview;
    // Insert
    QAction *actionInsertRepeat, *actionInsertBreak, *actionInsertAlternative, *actionInsertEndBar;
    // Audio
    QAction *actionBallone_Burini, *actionGaillard, *actionLoffet, *actionSalta_Bourroche, *actionSerafini;
    // Help
    QAction *actionHelpTabliato, *actionHelpSyntax, *actionHelpLilypond, *actionSuggesstions, *actionBug;
    QAction *actionCheckUpdate, *actionAbout;
    // Tool bar
    QAction *actionNew_tool, *actionSave_tool, *actionOpen_tool, *actionUndo_tool, *actionRedo_tool, *actionCompile_tool;

    // ── Central widget: the editors ──────────────────────────────────────────────
    QWidget *centralwidget;
    QToolBox *toolBox_2;
    CodeEditor *melodie_textarea;
    QPlainTextEdit *lyrics_textarea;

    QMenuBar *menubar;
    QToolBar *toolBar;

    // ── Dock: score information ──────────────────────────────────────────────────
    QDockWidget *formDock;
    QLineEdit *title_LineEdit;
    QComboBox *time_combobox;
    QComboBox *key_combobox;
    QComboBox *tempo_comboBox;
    QSpinBox *tempo_spinBox;
    QComboBox *rythm_comboBox;
    QComboBox *accordion_comboBox;
    QLineEdit *subtitle_LineEdit, *composer_LineEdit, *poet_LineEdit, *instrument_LineEdit, *tagline_LineEdit;
    QRadioButton *cadb_radio, *cogeron_radio;
    QCheckBox *checkBoxDisplayFinger;
    QComboBox *policeSize_comboBox;

    // ── Dock: preview ────────────────────────────────────────────────────────────
    QDockWidget *previewDock;
    QScrollArea *scrollArea;
    QPushButton *zoomOutPushButton, *zoomInPushButton, *zoomFitPushButton;
    QSlider *pdfZoomSlider;
    QPushButton *previousPagePushButton, *nextPagePushButton;

    // ── Dock: player ─────────────────────────────────────────────────────────────
    QDockWidget *playerDock;
    QPushButton *play_pushButton, *stop_pushButton;
    QSlider *time_slider;
    QLabel *time_label;
    QComboBox *sf2_combobox;
    QPushButton *showsf2ddl_pushButton;

    // ── Dock: console ────────────────────────────────────────────────────────────
    QDockWidget *consoleDock;
    QPlainTextEdit *console;

    // ── Dock: quick insertion ────────────────────────────────────────────────────
    QDockWidget *insertTextDock;
    QPushButton *rest1, *rest2, *rest4, *rest8, *rest16, *rest32, *rest64, *rest128;
    QPushButton *beginbar, *endbar, *beginrepaeat, *endrepeat, *tie, *slurs;

private:
    void createActions(QMainWindow *window);
    void createMenus(QMainWindow *window);
    void createToolBar(QMainWindow *window);
    void createCentralWidget(QMainWindow *window);
    void createFormDock(QMainWindow *window);
    void createPreviewDock(QMainWindow *window);
    void createPlayerDock(QMainWindow *window);
    void createConsoleDock(QMainWindow *window);
    void createInsertDock(QMainWindow *window);
};

} // namespace Ui

#endif // MAINWINDOWUI_H
