// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <QPixmap>
#include <QWidget>

class QFrame;
class QVBoxLayout;

/// A panel on top of a blurred window. Closes on escape, the close button, or a click next to the panel.
class AuraOverlay : public QWidget {
    Q_OBJECT
   public:
    enum class Placement { Center, Right };

    AuraOverlay(const QString& title, Placement placement, QWidget* parent);

    /// Where the contents go
    QVBoxLayout* contents() const { return m_contents; }
    /// Goes below the title, with a line under both
    void setSubtitle(const QString& text);
    /// Deletes the overlay
    void dismiss();

   signals:
    void dismissed();

   protected:
    bool eventFilter(QObject* watched, QEvent* event) override;
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;

   private:
    void place();

    Placement m_placement;
    QPixmap m_backdrop;
    QFrame* m_panel = nullptr;
    QVBoxLayout* m_titleLayout = nullptr;
    QVBoxLayout* m_panelLayout = nullptr;
    QVBoxLayout* m_contents = nullptr;
    bool m_dismissed = false;
};
