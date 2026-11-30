// SPDX-License-Identifier: GPL-3.0-only
#include "AuraColors.h"

#include <QDebug>
#include <QFile>
#include <QHash>
#include <QStandardPaths>

namespace {
// Noctalia writes this from its "kcolorscheme" template every time its colors change
QString noctaliaFile()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + "/color-schemes/noctalia.colors";
}

QColor mix(const QColor& from, const QColor& to, qreal amount)
{
    const auto channel = [amount](int a, int b) { return qRound(a + (b - a) * amount); };
    return { channel(from.red(), to.red()), channel(from.green(), to.green()), channel(from.blue(), to.blue()) };
}

AuraColors::Scheme builtinScheme()
{
    AuraColors::Scheme s;
    s.window = QColor(QRgb(0x06080b));
    s.windowEnd = QColor(QRgb(0x000000));
    s.strip = QColor(QRgb(0x0c0f12));
    s.card = QColor(QRgb(0x0d0f11));
    s.raised = QColor(QRgb(0x14181b));
    s.hover = QColor(QRgb(0x23282e));
    s.text = QColor(QRgb(0xffffff));
    s.dim = QColor(QRgb(0x8a8e94));
    s.faint = QColor(QRgb(0x6b6f74));
    s.accent = QColor(QRgb(0xe03538));
    s.accentHover = QColor(QRgb(0xee4649));
    s.accentPress = QColor(QRgb(0xb9282b));
    s.onAccent = QColor(QRgb(0xffffff));
    s.accentSoft = QColor(QRgb(0x2a0c0e));
    s.accentSoftHover = QColor(QRgb(0x4a1013));
    s.positive = QColor(QRgb(0x2a942c));
    s.positiveHover = QColor(QRgb(0x34a837));
    s.positiveSoft = QColor(QRgb(0x0d1510));
    s.positiveSoftHover = QColor(QRgb(0x16231a));
    s.positiveText = QColor(QRgb(0x3fae45));
    return s;
}
}  // namespace

AuraColors::AuraColors() : m_scheme(builtinScheme()) {}

AuraColors& AuraColors::instance()
{
    static AuraColors s_instance;
    return s_instance;
}

void AuraColors::load(bool noctalia)
{
    if (!noctalia || !loadNoctalia()) {
        m_scheme = builtinScheme();
    }
    emit changed();
}

bool AuraColors::loadNoctalia()
{
    QFile file(noctaliaFile());
    if (!file.open(QFile::ReadOnly | QFile::Text)) {
        qWarning() << "Could not read the Noctalia colors from" << file.fileName();
        return false;
    }

    QHash<QString, QColor> colors;
    QString group;
    while (!file.atEnd()) {
        const auto line = QString::fromUtf8(file.readLine()).trimmed();
        if (line.startsWith('[')) {
            group = line;
            continue;
        }
        const auto separator = line.indexOf('=');
        const auto channels = line.mid(separator + 1).split(',');
        if (separator > 0 && channels.size() == 3) {
            const QColor color(channels[0].toInt(), channels[1].toInt(), channels[2].toInt());
            if (color.isValid()) {
                colors.insert(group + line.left(separator), color);
            }
        }
    }

    bool complete = true;
    const auto get = [&](const QString& key) {
        if (!colors.contains(key)) {
            qWarning() << "The Noctalia colors have no" << key;
            complete = false;
        }
        return colors.value(key);
    };
    // The window color of the file is the one of its cards
    const auto window = get("[Colors:View]BackgroundNormal");
    const auto text = get("[Colors:Window]ForegroundNormal");
    const auto dim = get("[Colors:Window]ForegroundInactive");
    const auto surface = get("[Colors:Header]BackgroundNormal");
    const auto button = get("[Colors:Button]BackgroundNormal");
    const auto accent = get("[Colors:Selection]BackgroundNormal");
    const auto onAccent = get("[Colors:Selection]ForegroundNormal");
    if (!complete) {
        return false;
    }

    Scheme s;
    s.window = window;
    s.windowEnd = window;
    s.strip = surface;
    s.card = surface;
    s.raised = button;
    s.hover = mix(button, text, 0.12);
    s.text = text;
    s.dim = dim;
    s.faint = mix(dim, window, 0.25);
    s.accent = accent;
    s.accentHover = mix(accent, onAccent, 0.14);
    s.accentPress = mix(accent, text, 0.2);
    s.onAccent = onAccent;
    s.accentSoft = mix(surface, accent, 0.18);
    s.accentSoftHover = mix(surface, accent, 0.35);
    s.positive = accent;
    s.positiveHover = s.accentHover;
    s.positiveSoft = mix(surface, accent, 0.12);
    s.positiveSoftHover = mix(surface, accent, 0.22);
    s.positiveText = accent;
    m_scheme = s;
    return true;
}

QPalette AuraColors::palette()
{
    const auto& s = scheme();
    QPalette p;
    p.setColor(QPalette::Window, mix(s.window, s.card, 0.5));
    p.setColor(QPalette::WindowText, s.text);
    p.setColor(QPalette::Base, s.card);
    p.setColor(QPalette::AlternateBase, s.raised);
    p.setColor(QPalette::ToolTipBase, s.raised);
    p.setColor(QPalette::ToolTipText, s.text);
    p.setColor(QPalette::Text, s.text);
    p.setColor(QPalette::Button, s.raised);
    p.setColor(QPalette::ButtonText, s.text);
    p.setColor(QPalette::BrightText, s.accentHover);
    p.setColor(QPalette::Link, s.accent);
    p.setColor(QPalette::LinkVisited, s.accentPress);
    p.setColor(QPalette::Highlight, s.accent);
    p.setColor(QPalette::HighlightedText, s.onAccent);
    p.setColor(QPalette::PlaceholderText, s.faint);
    // Fusion draws its frames and grooves with these
    p.setColor(QPalette::Light, mix(s.raised, s.text, 0.15));
    p.setColor(QPalette::Midlight, mix(s.raised, s.text, 0.08));
    p.setColor(QPalette::Mid, mix(s.raised, s.windowEnd, 0.3));
    p.setColor(QPalette::Dark, mix(s.raised, s.windowEnd, 0.5));
    for (const auto role : { QPalette::WindowText, QPalette::Text, QPalette::ButtonText }) {
        p.setColor(QPalette::Disabled, role, mix(s.text, s.card, 0.6));
    }
    return p;
}

QString AuraColors::expand(QString styleSheet)
{
    const auto& s = scheme();
    const std::initializer_list<std::pair<const char*, QColor>> names{
        { "$window$", s.window },
        { "$windowEnd$", s.windowEnd },
        { "$strip$", s.strip },
        { "$card$", s.card },
        { "$raised$", s.raised },
        { "$hover$", s.hover },
        { "$text$", s.text },
        { "$dim$", s.dim },
        { "$faint$", s.faint },
        { "$accent$", s.accent },
        { "$accentHover$", s.accentHover },
        { "$accentPress$", s.accentPress },
        { "$onAccent$", s.onAccent },
        { "$accentSoft$", s.accentSoft },
        { "$accentSoftHover$", s.accentSoftHover },
        { "$positive$", s.positive },
        { "$positiveHover$", s.positiveHover },
        { "$positiveSoft$", s.positiveSoft },
        { "$positiveSoftHover$", s.positiveSoftHover },
        { "$positiveText$", s.positiveText },
    };
    for (const auto& [name, color] : names) {
        styleSheet.replace(QLatin1String(name), color.name());
    }
    return styleSheet;
}
