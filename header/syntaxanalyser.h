#ifndef SYNTAXANALYSER_H
#define SYNTAXANALYSER_H

#include <QString>
#include <QRegularExpression>

class SyntaxAnalyser
{
    public:
        SyntaxAnalyser();

        /* IS */
        bool isButton(QString str);
        bool isComment(QString str);
        bool isPushed(QString str);
        bool isDirection(QString str);
        bool isImplicitBass(QString str);
        bool isExplicitBass(QString str);
        bool isBassSet(QString str);
        bool isRest(QString str);
        bool isCommand(QString str);
        bool isFingering(QString str);
        bool isNewLine(QString str);
        bool isNote(QString str);
        bool isMetric(QString str);
        bool isChord(QString str);
        bool isOpenChord(QString str);
        bool isCloseChord(QString str);
        bool isOpenBracket(QString str);
        bool isCloseBracket(QString str);
        bool isDoubleQuote(QString str);
        bool isOpenManualBass(QString str);
        bool isCloseManualBass(QString str);

        /* HAS */
        bool hasDirection(QString str);

        /* GET */
        int getType(QString str);
        int getRank(QString str);
        QString getDirection(QString str);

    protected:
        QRegularExpression button_rgx;
        QRegularExpression comment_rgx;
        QRegularExpression direction_rgx;
        QRegularExpression impliciteBass_rgx;
        QRegularExpression expliciteBass_rgx;
        QRegularExpression rest_rgx;
        QRegularExpression pushed_rgx;
        QRegularExpression command_rgx;
        QRegularExpression fingering_rgx;
        QRegularExpression closeChord_rgx;
        QRegularExpression openChord_rgx;
        QRegularExpression note_rgx;
        QRegularExpression metric_rgx;

        QRegularExpression extractRankButton;
        QRegularExpression extractRankNote;
        QRegularExpression extractFinger;
        QRegularExpression extractDuration;
        QRegularExpression extractNumButton;
        QRegularExpression extractNote;
        QRegularExpression extractDirection;
        QRegularExpression extractTie;

        QRegularExpression hasDirection_rgx;

        bool genericTest(const QRegularExpression &rx, QString str);
        void setPattern(QRegularExpression &rx, const QString &pattern, bool exact);

        enum EntityTypes {BUTTON,
                          BUTTONCHORD,
                          DIRECTION,
                          KEYWORD,
                          COMMENT,
                          COMMAND,
                          NEWLINE,
                          NOTE,
                          OTHER,
                          IMPLICITBASS,
                          EXPLICITBASS,
                          BASS,
                          FINGER,
                          REST,
                          OPENCHORD,
                          CLOSECHORD,
                          OPENBRACKET,
                          CLOSEBRACKET,
                          OPENMANUALBASS,
                          CLOSEMANUALBASS,
                          TIE,
                          DOUBLEQUOTE};
};

#endif // SYNTAXANALYSER_H
