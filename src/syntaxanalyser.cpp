#include "syntaxanalyser.h"

SyntaxAnalyser::SyntaxAnalyser()
{
    // Detection du code d'indication de bouton. Liste de choses possible:
    // p4, p4', t5', p6:4, p6':4. t7':2~ p6':2.\1~ p6':2.-1~
    QString brgx = "\\$?[ptPT]?(\\d{1,2}'{0,2}){1}(:\\d{0,2})?\\.?((\\\\|-)\\d)?~?";
    QString nrgx = "\\$?[ptPT]?[a-g]{1}(is|es)?(,|'){0,3}(/[123])?(:\\d{0,2}.?)?(/[123])?~?";

    setPattern(button_rgx, brgx, true);                                        // matches a pressed button e.g. p4, p4', t5', p6:4, p6':4. t7':2~
    setPattern(comment_rgx, "%.*", true);                                      // matches a latex comment e.g. % blablabla
    setPattern(direction_rgx, "[ptPT]", true);                                 // matches a push/pull directive e.g. p, P, T
    setPattern(impliciteBass_rgx, "^[a-gA-G]{1}[mb#]?$", true);                // matches a left hand implicit pattern e.g. A, Am, G, Gb
    setPattern(expliciteBass_rgx, "[a-gA-G]{1}[mb#]?:?\\d{1,2}.?~?", true);    // matches a left hand explicit pattern e.g. A:4 g:4 g:4
    setPattern(rest_rgx, "r(:?\\d{1,2}\\.?)?", true);                          // matches a rest symbol e.g. r, r4 r:4, r:4.
    setPattern(pushed_rgx, "^([pP]).*$", true);                                // matches a p or P at the begining
    setPattern(command_rgx, "\\\\\\w+", true);                                 // matches \blabla
    setPattern(fingering_rgx, "(\\\\|-)\\d", true);
    setPattern(closeChord_rgx, ">(:\\d{1,2})?\\.?~?", true);                   // matches close chord e.g. >, >:2
    setPattern(openChord_rgx, "[ptPT]?<", true);
    setPattern(note_rgx, nrgx, true);                                          // matches a to g gis ges bes cis ces a, b, c', d', d'', d'':2.
    setPattern(metric_rgx, "\\d{1,2}/\\d{1,2}", true);                         // matches 3/4, 2/2, 6/8

    setPattern(extractRankNote, "/(\\d)", false);
    setPattern(extractRankButton, "('+)", false);
    setPattern(extractFinger, "((\\\\|-)\\d)", false);
    setPattern(extractDuration, ":(\\d{1,2}\\.?)", false);
    setPattern(extractNumButton, "[ptPT]?(\\d{1,2}'{0,2})", false);
    setPattern(extractNote, "([a-g]{1}(is|es)?(,|'){0,3})", false);
    setPattern(extractDirection, "^([ptPT])", false);
    setPattern(extractTie, "(~)", false);

    setPattern(hasDirection_rgx, "^[ptPT].*$", true);
    //setPattern(isChord_rgx, "(^[ptPT]?(\\d{1,2}'?,){1,2}(\\d{1,2}'?){1}(:\\d)?\\.?)", true);
}

/* IS */

bool SyntaxAnalyser::isButton(QString str){
    return genericTest(button_rgx, str);
}

bool SyntaxAnalyser::isComment(QString str){
    return genericTest(comment_rgx, str);
}

bool SyntaxAnalyser::isDirection(QString str){
    return genericTest(direction_rgx, str);
}

bool SyntaxAnalyser::isImplicitBass(QString str){
    return genericTest(impliciteBass_rgx, str);
}

bool SyntaxAnalyser::isExplicitBass(QString str){
    return genericTest(expliciteBass_rgx, str);
}

bool SyntaxAnalyser::isRest(QString str){
    return genericTest(rest_rgx, str);
}

bool SyntaxAnalyser::isPushed(QString str){
    return genericTest(pushed_rgx, str);
}

bool SyntaxAnalyser::isCommand(QString str){
    return genericTest(command_rgx, str);
}

bool SyntaxAnalyser::isFingering(QString str){
    return genericTest(fingering_rgx, str);
}

bool SyntaxAnalyser::isNewLine(QString str){
    return str == "\n";
}

bool SyntaxAnalyser::isOpenChord(QString str){
    return genericTest(openChord_rgx, str);
}

bool SyntaxAnalyser::isCloseChord(QString str){
    return genericTest(closeChord_rgx, str);
}

bool SyntaxAnalyser::isOpenManualBass(QString str){
    return str == "[";
}

bool SyntaxAnalyser::isCloseManualBass(QString str){
    return str == "]";
}

bool SyntaxAnalyser::isOpenBracket(QString str){
    return str == "{";
}

bool SyntaxAnalyser::isCloseBracket(QString str){
    return str == "}";
}

bool SyntaxAnalyser::isDoubleQuote(QString str){
    return str == "\"";
}

bool SyntaxAnalyser::isNote(QString str){
    return genericTest(note_rgx, str);
}

bool SyntaxAnalyser::isMetric(QString str){
    return genericTest(metric_rgx, str);
}

bool SyntaxAnalyser::hasDirection(QString str)
{
    return genericTest(hasDirection_rgx, str);
}

/* GET */

int SyntaxAnalyser::getType(QString str)
{
    if (str == "~")
        return TIE;
    else if(isButton(str))
        return BUTTON;
    else if (isDirection(str))
        return DIRECTION;
    else if (isComment(str))
        return COMMENT;
    else if (isRest(str))
        return REST;
    else if (isFingering(str))
        return FINGER;
    else if (isCommand(str))
        return COMMAND;
    else if (isNewLine(str))
        return NEWLINE;
    else if (isNote(str))
        return NOTE;
    else if (isOpenChord(str))
        return OPENCHORD;
    else if (isCloseChord(str))
        return CLOSECHORD;
    else if (isOpenManualBass(str))
        return OPENMANUALBASS;
    else if (isCloseManualBass(str))
        return CLOSEMANUALBASS;
    else if (isImplicitBass(str))
        return IMPLICITBASS;
    else if (isExplicitBass(str))
        return EXPLICITBASS;
    else if (isOpenBracket(str))
        return OPENBRACKET;
    else if (isCloseBracket(str))
        return CLOSEBRACKET;
    else if (isDoubleQuote(str))
        return DOUBLEQUOTE;
    else
        return OTHER;
}

QString SyntaxAnalyser::getDirection(QString str)
{
    if(isPushed(str))
        return QString("p");
    else
        return QString("t");
}

int SyntaxAnalyser::getRank(QString str)
{
    int rank;
    QString rankMarks = extractRankButton.match(str).captured(0);

    if (rankMarks == "")
        rank = 1;
    else if(rankMarks == "'")
        rank = 2;
    else
        rank = 3;

    return rank;
}


bool SyntaxAnalyser::genericTest(const QRegularExpression &rx, QString str)
{
    return rx.match(str).hasMatch();
}

// QRegExp semantics, which the parser was written for: '.' also matches a newline (a symbol can contain one) and
// \d, \w are Unicode-aware. 'exact': the whole string must match (QRegExp::exactMatch).
void SyntaxAnalyser::setPattern(QRegularExpression &rx, const QString &pattern, bool exact)
{
    rx.setPattern(exact ? QRegularExpression::anchoredPattern(pattern) : pattern);
    rx.setPatternOptions(QRegularExpression::DotMatchesEverythingOption | QRegularExpression::UseUnicodePropertiesOption);
}

