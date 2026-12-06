#ifndef VERSIONDIALOGUI_H
#define VERSIONDIALOGUI_H

// Widgets of the "About / updates" dialog, built in code. It replaces the Qt Designer form ui/versiondialog.ui:
// the members keep their former names.

#include <QDialog>
#include <QDialogButtonBox>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>

namespace Ui {

class VersionDialog
{
public:
    void setupUi(QDialog *dialog);

    QLineEdit *lineEditCurrent;
    QLineEdit *lineEditAvailable;
    QPushButton *pushButtonCheck;
    QPushButton *pushButtonDownload;
    QDialogButtonBox *buttonBox;
};

} // namespace Ui

#endif // VERSIONDIALOGUI_H
