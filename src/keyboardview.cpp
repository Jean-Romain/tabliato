#include "keyboardview.h"

#include <QFile>
#include <QHelpEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QRegularExpression>
#include <QTextStream>
#include <QToolTip>

#include <stdexcept>

#include "global.h"
#include "keyboard.h"

namespace {

const qreal KEY = 30;           // diameter of a right hand button
const qreal KEY_GAP = 5;
const qreal RANK_GAP = 30;      // between two ranks
const qreal BASS_H = 28;
const qreal BOX_H = 58;         // bellows direction box

const QColor TEXT("#1d232c"), MUTED("#5b6472"), BORDER("#cfd5de");
const QColor PULL("#c2410c"), PULL_LIGHT("#fdebe1"), PULL_TEXT("#9a3412");
const QColor PUSH("#2457c5"), PUSH_LIGHT("#e6edfb"), PUSH_TEXT("#1e3a8a");
const QColor NEXT_FILL("#eef4ff"), NEXT_BORDER("#9cc0ff"), BASS_ON("#0f7b55");

struct Token { QString text; int start; int end; };

// Comments (% to the end of the line) and strings are blanked: they hold no note.
QString blankCommentsAndStrings(QString text)
{
    bool comment = false, string = false;
    for (int i = 0; i < text.size(); ++i)
    {
        const QChar c = text[i];
        if (c == '\n') { comment = false; continue; }
        if (!comment && c == '"') { string = !string; text[i] = ' '; continue; }
        if (!string && c == '%') comment = true;
        if (comment || string) text[i] = ' ';
    }
    return text;
}

QVector<Token> tokenize(const QString &text)
{
    QVector<Token> tokens;
    static const QRegularExpression word("\\S+");
    for (auto it = word.globalMatch(text); it.hasNext();)
    {
        const QRegularExpressionMatch m = it.next();
        tokens.append({m.captured(), int(m.capturedStart()), int(m.capturedEnd())});
    }
    return tokens;
}

// A right hand button: [p|t][<]6['']...[>][:duration]. Returns the button ("6", "3'") and its direction, if written.
bool parseButton(const QString &token, QString *button, QString *direction)
{
    static const QRegularExpression rx("^([pPtT]?)<?([pPtT]?)(\\d{1,2})('{0,2})>?(?:[:/\\-~(].*)?$");
    const QRegularExpressionMatch m = rx.match(token);
    if (!m.hasMatch()) return false;
    *button = m.captured(3) + m.captured(4);
    *direction = (m.captured(1) + m.captured(2)).toLower();
    return true;
}

// A bass button: G, g, Gm, [G, D]... (the brackets group basses played together)
bool parseBass(const QString &token, QString *bass)
{
    static const QRegularExpression rx("^\\[?([A-Ga-g](?:m|b|#|7)?)\\]?(?::.*)?$");
    const QRegularExpressionMatch m = rx.match(token);
    if (!m.hasMatch()) return false;
    *bass = m.captured(1);
    return true;
}

bool isDirection(const QString &token) { return token.compare("p", Qt::CaseInsensitive) == 0 || token.compare("t", Qt::CaseInsensitive) == 0; }

} // namespace

KeyboardView::KeyboardView(QWidget *parent) : QWidget(parent)
{
    setMouseTracking(true);
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Minimum);
}

QSize KeyboardView::sizeHint() const { return QSize(260, contentHeight()); }
QSize KeyboardView::minimumSizeHint() const { return QSize(200, contentHeight()); }

void KeyboardView::setAccordion(const QString &name)
{
    // The combo box shows the name; the keyboard files are found by the id (assemblages.csv: id;name;files...)
    m_accordion.clear();
    for (const QString &file : {QString("assemblages.csv"), QString("assemblages_utilisateur.csv")})
    {
        QFile f(KEYBOARDS + "/" + file);
        if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) continue;
        QTextStream stream(&f);
        stream.setEncoding(QStringConverter::Utf8);
        while (!stream.atEnd() && m_accordion.isEmpty())
        {
            const QStringList fields = stream.readLine().split(';');
            if (fields.size() > 1 && fields[1] == name) m_accordion = fields[0];
        }
    }

    m_ranks.clear();
    m_basses.clear();
    m_notes.clear();
    m_error.clear();

    try
    {
        if (m_accordion.isEmpty()) throw std::logic_error("Accordéon inconnu");
        Keyboard keyboard(m_accordion);
        auto note = [&](const QString &button) -> QString {
            try { return keyboard.get_note_from_button(button); } catch (const std::exception &) { return QString(); }
        };

        for (const QString &ticks : {QString(), QString("'"), QString("''")})
        {
            QStringList rank;
            for (int n = 1; n <= 16; ++n)
            {
                const QString b = QString::number(n) + ticks;
                const QString push = note("p" + b), pull = note("t" + b);
                if (push.isEmpty() && pull.isEmpty()) continue;
                rank << b;
                m_notes["p" + b] = push;
                m_notes["t" + b] = pull;
            }
            if (!rank.isEmpty()) m_ranks << rank;
        }

        for (const QChar letter : QString("GDCAEFB"))
        {
            const QString up(letter), low(letter.toLower());
            for (const QString &b : {up, low, up + "m", low + "m", up + "b", low + "b", up + "#", low + "#", up + "7", low + "7"})
            {
                const QString n = note(b);
                if (n.isEmpty()) continue;
                m_basses << b;
                m_notes[b] = n;
            }
        }
    }
    catch (const std::exception &e)
    {
        m_error = QString::fromStdString(e.what());
    }

    layoutKeys();
    updateGeometry();
    update();
}

void KeyboardView::showAt(const QString &text, int position)
{
    const QVector<Token> tokens = tokenize(blankCommentsAndStrings(text));

    m_current.clear();
    m_next.clear();
    m_bass.clear();
    m_direction.clear();

    // The token under the cursor, else the last one before it
    int current = -1;
    for (int i = 0; i < tokens.size() && tokens[i].start <= position; ++i)
        current = i;
    if (current < 0) { update(); return; }

    // Direction: the last p / t written up to the current note (it applies until the next one)
    QString button, direction, bass;
    for (int i = 0; i <= current; ++i)
    {
        if (isDirection(tokens[i].text)) m_direction = tokens[i].text.toLower();
        else if (parseButton(tokens[i].text, &button, &direction) && !direction.isEmpty()) m_direction = direction;
    }

    // A chord <7 8 9>: every button between the chevrons
    int first = current, last = current;
    for (int i = current; i >= 0; --i)
    {
        if (tokens[i].text.contains('>') && i != current) break;
        if (tokens[i].text.contains('<')) { first = i; last = i; while (last < tokens.size() - 1 && !tokens[last].text.contains('>')) ++last; break; }
    }
    if (last < current) first = last = current;

    for (int i = first; i <= last; ++i)
        if (parseButton(tokens[i].text, &button, &direction)) m_current << button;

    // Left hand: the bass under the cursor, else the last one before it on the same line, else the first after it
    const int lineStart = text.lastIndexOf('\n', qMax(0, tokens[current].start - 1)) + 1;
    int lineEnd = text.indexOf('\n', tokens[current].start);
    if (lineEnd < 0) lineEnd = text.size();
    for (int i = current; i >= 0 && tokens[i].start >= lineStart && m_bass.isEmpty(); --i)
        if (parseBass(tokens[i].text, &bass)) m_bass = bass;
    for (int i = current + 1; i < tokens.size() && tokens[i].start < lineEnd && m_bass.isEmpty(); ++i)
        if (parseBass(tokens[i].text, &bass)) m_bass = bass;

    // Next right hand note(s)
    for (int i = last + 1; i < tokens.size(); ++i)
    {
        if (!parseButton(tokens[i].text, &button, &direction)) continue;
        m_next << button;
        if (tokens[i].text.contains('<'))
            for (int j = i + 1; j < tokens.size() && !tokens[j - 1].text.contains('>'); ++j)
                if (parseButton(tokens[j].text, &button, &direction)) m_next << button;
        break;
    }
    m_next -= m_current;

    update();
}

void KeyboardView::layoutKeys()
{
    m_keys.clear();
    const qreal w = width() > 0 ? width() : 260;
    const int n = m_ranks.size();
    const qreal total = n * KEY + qMax(0, n - 1) * RANK_GAP;
    qreal x = (w - total) / 2;
    const qreal top = BOX_H + 36;
    qreal bottom = top;

    for (int r = 0; r < n; ++r, x += KEY + RANK_GAP)
    {
        qreal y = top + r * (KEY + KEY_GAP) / 2;   // the ranks are shifted by half a button
        for (const QString &b : m_ranks[r])
        {
            m_keys.append({b, QRectF(x, y, KEY, KEY), false});
            y += KEY + KEY_GAP;
        }
        bottom = qMax(bottom, y);
    }

    const qreal bassTop = bottom + 38;
    const int columns = 6;
    const qreal bw = qMin<qreal>(40, (w - 8 - (columns - 1) * 5) / columns);
    const qreal bx = (w - (columns * bw + (columns - 1) * 5)) / 2;
    for (int i = 0; i < m_basses.size(); ++i)
        m_keys.append({m_basses[i], QRectF(bx + (i % columns) * (bw + 5), bassTop + (i / columns) * (BASS_H + 5), bw, BASS_H), true});
}

int KeyboardView::contentHeight() const
{
    qreal bottom = BOX_H + 36;
    for (const Key &k : m_keys) bottom = qMax(bottom, k.rect.bottom());
    return int(bottom) + 40;
}

void KeyboardView::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    QFont base = font();

    // ── Bellows direction ──
    const QRectF box(0, 0, width(), BOX_H);
    const bool pull = m_direction == "t", push = m_direction == "p";
    const bool active = !m_current.isEmpty();
    p.setPen(Qt::NoPen);
    p.setBrush(!active ? QColor("#f1f3f5") : pull ? PULL_LIGHT : push ? PUSH_LIGHT : QColor("#f1f3f5"));
    p.drawRoundedRect(box, 10, 10);

    const QColor ink = !active ? MUTED : pull ? PULL_TEXT : push ? PUSH_TEXT : TEXT;
    QFont big = base; big.setPointSizeF(base.pointSizeF() * 1.35); big.setBold(true);
    QFont small = base; small.setPointSizeF(base.pointSizeF() * 0.9);

    if (active && (pull || push))
    {
        // arrow: pulling opens the bellows (left), pushing closes it (right)
        QPen pen(ink, 2.4, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
        p.setPen(pen);
        const qreal cy = BOX_H / 2, x0 = 14, x1 = 40;
        p.drawLine(QPointF(x0, cy), QPointF(x1, cy));
        if (pull) { p.drawLine(QPointF(x0, cy), QPointF(x0 + 8, cy - 7)); p.drawLine(QPointF(x0, cy), QPointF(x0 + 8, cy + 7)); }
        else      { p.drawLine(QPointF(x1, cy), QPointF(x1 - 8, cy - 7)); p.drawLine(QPointF(x1, cy), QPointF(x1 - 8, cy + 7)); }
    }

    QStringList buttons = m_current.values();
    std::sort(buttons.begin(), buttons.end(), [](const QString &a, const QString &b) { return a.toInt() < b.toInt(); });
    QString title = !active ? "Clavier" : pull ? "Tiré" : push ? "Poussé" : "Sens non précisé";
    QString subtitle = !active ? "Placez le curseur sur une note"
                               : (buttons.size() > 1 ? "boutons " : "bouton ") + buttons.join(", ");
    if (!m_bass.isEmpty() && active) subtitle += " · basse " + m_bass;

    const qreal tx = active && (pull || push) ? 54 : 14;
    p.setPen(ink);
    p.setFont(big);
    p.drawText(QRectF(tx, 8, width() - tx - 8, 24), Qt::AlignLeft | Qt::AlignVCenter, title);
    p.setFont(small);
    p.drawText(QRectF(tx, 31, width() - tx - 8, 18), Qt::AlignLeft | Qt::AlignVCenter, subtitle);

    if (!m_error.isEmpty())
    {
        p.setPen(MUTED);
        p.drawText(QRectF(0, BOX_H + 16, width(), 60), Qt::AlignHCenter | Qt::TextWordWrap, m_error);
        return;
    }

    // ── Captions ──
    QFont caption = base; caption.setPointSizeF(base.pointSizeF() * 0.8); caption.setBold(true);
    p.setFont(caption);
    p.setPen(MUTED);
    qreal bassTop = -1;
    for (const Key &k : m_keys) if (k.bass) { bassTop = k.rect.top(); break; }
    {
        int index = 0;
        for (int r = 0; r < m_ranks.size(); ++r)
        {
            const QRectF first = m_keys[index].rect;
            p.drawText(QRectF(first.center().x() - 30, BOX_H + 14, 60, 16), Qt::AlignCenter, QString("RANG %1").arg(r + 1));
            index += m_ranks[r].size();
        }
    }
    if (bassTop > 0)
        p.drawText(QRectF(0, bassTop - 24, width(), 16), Qt::AlignHCenter | Qt::AlignVCenter,
                   QString("MAIN GAUCHE — %1 BASSES").arg(m_basses.size()));

    // ── Buttons ──
    QFont label = base; label.setPointSizeF(base.pointSizeF() * 0.88); label.setBold(true);
    p.setFont(label);
    for (const Key &k : m_keys)
    {
        QColor fill = Qt::white, border = BORDER, text = TEXT;
        if (k.bass && k.name == m_bass) { fill = border = BASS_ON; text = Qt::white; }
        else if (!k.bass && m_current.contains(k.name))
        {
            fill = border = pull ? PULL : push ? PUSH : QColor("#4b5563");
            text = Qt::white;
            QColor halo = fill; halo.setAlpha(50);
            p.setPen(Qt::NoPen);
            p.setBrush(halo);
            p.drawEllipse(k.rect.adjusted(-5, -5, 5, 5));
        }
        else if (!k.bass && m_next.contains(k.name)) { fill = NEXT_FILL; border = NEXT_BORDER; }

        p.setPen(QPen(border, 1.5));
        p.setBrush(fill);
        if (k.bass) p.drawRoundedRect(k.rect.adjusted(0.75, 0.75, -0.75, -0.75), 6, 6);
        else        p.drawEllipse(k.rect.adjusted(0.75, 0.75, -0.75, -0.75));
        p.setPen(text);
        p.drawText(k.rect, Qt::AlignCenter, k.name);
    }

    // ── Legend ──
    qreal bottom = 0;
    for (const Key &k : m_keys) bottom = qMax(bottom, k.rect.bottom());
    p.setFont(small);
    p.setPen(MUTED);
    p.drawText(QRectF(0, bottom + 12, width(), 18), Qt::AlignHCenter | Qt::AlignVCenter,
               "● joué   ○ suivant   — cliquez pour insérer");
}

QString KeyboardView::keyAt(const QPointF &point, bool *bass) const
{
    for (const Key &k : m_keys)
        if (k.rect.contains(point))
        {
            if (bass) *bass = k.bass;
            return k.name;
        }
    return QString();
}

void KeyboardView::mousePressEvent(QMouseEvent *event)
{
    const QString name = keyAt(event->position());
    if (!name.isEmpty()) emit buttonClicked(name);
}

QString KeyboardView::describe(const QString &name, bool bass) const
{
    if (bass)
        return QString("<b>Basse %1</b><br>%2").arg(name, m_notes.value(name).toHtmlEscaped());
    const QString push = m_notes.value("p" + name), pull = m_notes.value("t" + name);
    return QString("<b>Bouton %1</b><br>poussé : %2<br>tiré : %3")
        .arg(name, push.isEmpty() ? "—" : push, pull.isEmpty() ? "—" : pull);
}

bool KeyboardView::event(QEvent *event)
{
    if (event->type() == QEvent::ToolTip)
    {
        QHelpEvent *help = static_cast<QHelpEvent *>(event);
        bool bass = false;
        const QString name = keyAt(help->pos(), &bass);
        if (name.isEmpty()) QToolTip::hideText();
        else QToolTip::showText(help->globalPos(), describe(name, bass), this);
        return true;
    }
    if (event->type() == QEvent::Resize) layoutKeys();
    return QWidget::event(event);
}
