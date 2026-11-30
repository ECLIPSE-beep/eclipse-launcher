// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include "ui/dialogs/skins/SkinManageDialog.h"

class QListWidget;

/// The skin manager, as a page of the main window
class AuraSkinsPage : public SkinManageDialog {
    Q_OBJECT
   public:
    AuraSkinsPage(QWidget* parent, MinecraftAccountPtr account);

    /// There is no dialog to close
    void done(int result) override;

    void setPreviewVisible(bool visible);

   private:
    QWidget* createCapes();
    void importFromLine();
    void updateName();

    QLabel* m_nameLabel = nullptr;
    QWidget* m_preview = nullptr;
    QListWidget* m_capeList = nullptr;
};
