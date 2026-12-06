#include "versiondialogui.h"

#include <QGridLayout>

namespace Ui {

void VersionDialog::setupUi(QDialog *dialog)
{
    dialog->setObjectName("VersionDialog");
    dialog->setWindowTitle("Tabliato");
    dialog->resize(400, 193);

    QGridLayout *grid = new QGridLayout(dialog);

    lineEditCurrent = new QLineEdit;
    lineEditCurrent->setReadOnly(true);
    lineEditAvailable = new QLineEdit;
    lineEditAvailable->setReadOnly(true);

    pushButtonCheck = new QPushButton("Vérifier si une nouvelle version est disponible");
    pushButtonDownload = new QPushButton("Mettre à jour");
    pushButtonDownload->setEnabled(false);
    pushButtonDownload->setProperty("accent", true);   // styled in ressources/style/tabliato.qss

    buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok);
    QObject::connect(buttonBox, &QDialogButtonBox::accepted, dialog, &QDialog::accept);
    QObject::connect(buttonBox, &QDialogButtonBox::rejected, dialog, &QDialog::reject);

    grid->addWidget(new QLabel("Vous utilisez la version :"), 0, 0);
    grid->addWidget(lineEditCurrent, 0, 1);
    grid->addWidget(pushButtonCheck, 1, 0, 1, 2);
    grid->addWidget(new QLabel("La dernière version est :"), 2, 0);
    grid->addWidget(lineEditAvailable, 2, 1);
    grid->addWidget(pushButtonDownload, 3, 0, 1, 2);
    grid->setRowStretch(4, 1);
    grid->addWidget(buttonBox, 5, 0, 1, 2);
}

} // namespace Ui
