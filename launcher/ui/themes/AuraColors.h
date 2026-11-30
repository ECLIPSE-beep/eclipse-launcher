// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <QColor>
#include <QObject>
#include <QPalette>

/// The colors of the main window and the themes that go with it
class AuraColors : public QObject {
    Q_OBJECT
   public:
    struct Scheme {
        QColor window, windowEnd, strip, card, raised, hover;
        QColor text, dim, faint;
        QColor accent, accentHover, accentPress, onAccent, accentSoft, accentSoftHover;
        QColor positive, positiveHover, positiveSoft, positiveSoftHover, positiveText;
    };

    static AuraColors& instance();
    static const Scheme& scheme() { return instance().m_scheme; }
    static QPalette palette();

    /// Takes the colors the Noctalia desktop shell has right now, or goes back to the built-in ones.
    /// Later changes on the desktop are deliberately not followed.
    void load(bool noctalia);
    /// Replaces $name$ with the colors
    static QString expand(QString styleSheet);

   signals:
    void changed();

   private:
    AuraColors();
    bool loadNoctalia();

    Scheme m_scheme;
};
