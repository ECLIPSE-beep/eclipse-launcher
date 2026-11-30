// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <QString>
#include <array>
#include <utility>

namespace Aura {
/// The "Connect with us" links. Empty ones are not shown; without any, the Prism Launcher community is listed instead.
inline const std::array<std::pair<QString, QString>, 4> LINKS{ {
    { QStringLiteral("Discord"), QString() },
    { QStringLiteral("X"), QString() },
    { QStringLiteral("YouTube"), QString() },
    { QStringLiteral("TikTok"), QString() },
} };
}  // namespace Aura
