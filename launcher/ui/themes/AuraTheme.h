// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include "FusionTheme.h"

class AuraTheme : public FusionTheme {
   public:
    virtual ~AuraTheme() {}

    void apply(bool initial) override;
    QString id() override;
    QString name() override;
    QString tooltip() override;
    bool hasStyleSheet() override;
    QString appStyleSheet() override;
    QPalette colorScheme() override;
    double fadeAmount() override;
    QColor fadeColor() override;
};

/// Same as above, with the colors of the Noctalia desktop shell
class NoctaliaTheme : public AuraTheme {
   public:
    static constexpr const char* ID = "noctalia";

    QString id() override;
    QString name() override;
    QString tooltip() override;
};
