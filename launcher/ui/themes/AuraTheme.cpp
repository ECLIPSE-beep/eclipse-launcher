// SPDX-License-Identifier: GPL-3.0-only
#include "AuraTheme.h"

#include <QApplication>
#include <QFontDatabase>
#include <QObject>

#include "AuraAppStyle.h"
#include "AuraColors.h"

void AuraTheme::apply(bool initial)
{
    static const int s_fontId = QFontDatabase::addApplicationFont(":/aura/Nunito.ttf");
    const auto families = QFontDatabase::applicationFontFamilies(s_fontId);
    if (!families.isEmpty()) {
        auto font = QApplication::font();
        font.setFamily(families.first());
        QApplication::setFont(font);
    }
    FusionTheme::apply(initial);
}

QString AuraTheme::id()
{
    return "aura";
}

QString AuraTheme::name()
{
    return QStringLiteral("ECLIPSE");
}

QString AuraTheme::tooltip()
{
    return "";
}

QPalette AuraTheme::colorScheme()
{
    return fadeInactive(AuraColors::palette(), fadeAmount(), fadeColor());
}

double AuraTheme::fadeAmount()
{
    return 0.5;
}

QColor AuraTheme::fadeColor()
{
    return AuraColors::scheme().window;
}

bool AuraTheme::hasStyleSheet()
{
    return true;
}

QString AuraTheme::appStyleSheet()
{
    return AuraColors::expand(QString::fromLatin1(AURA_APP_STYLE_SHEET));
}

QString NoctaliaTheme::id()
{
    return ID;
}

QString NoctaliaTheme::name()
{
    return QObject::tr("Noctalia (follows the system)");
}

QString NoctaliaTheme::tooltip()
{
    return QObject::tr("Uses the colors of the Noctalia desktop shell");
}
