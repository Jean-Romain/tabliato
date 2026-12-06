#ifndef KEYBOARDVIEW_H
#define KEYBOARDVIEW_H

// Drawing of the accordion keyboard (tab "Clavier" of the main window). It shows the buttons of the chosen
// accordion, rank by rank as seen by the player, and lights up the button(s) of the note under the editor's cursor,
// with the bellows direction; the next note is marked too. A click on a button sends its name, to insert it.

#include <QMap>
#include <QSet>
#include <QStringList>
#include <QVector>
#include <QWidget>

class KeyboardView : public QWidget
{
    Q_OBJECT

public:
    explicit KeyboardView(QWidget *parent = nullptr);

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

public slots:
    void setAccordion(const QString &name);              // name shown in the accordion combo box
    void showAt(const QString &text, int position);      // tablature and cursor position

signals:
    void buttonClicked(const QString &button);           // "6", "3'", "G", "g"...

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    bool event(QEvent *event) override;

private:
    struct Key { QString name; QRectF rect; bool bass; };

    void layoutKeys();
    QString keyAt(const QPointF &point, bool *bass = nullptr) const;
    QString describe(const QString &name, bool bass) const;
    int contentHeight() const;

    QString m_accordion;                  // id in assemblages.csv
    QVector<QStringList> m_ranks;         // buttons of each rank, e.g. {"1", ..., "11"}, {"1'", ...}
    QStringList m_basses;                 // "G", "g", "D"...
    QMap<QString, QString> m_notes;       // "p6" -> "g'", "G" -> "<g, g>"
    QVector<Key> m_keys;

    QString m_direction;                  // "p", "t" or "" when unknown
    QSet<QString> m_current, m_next;      // right hand buttons
    QString m_bass;                       // left hand button
    QString m_error;                      // the keyboard could not be read
};

#endif // KEYBOARDVIEW_H
