// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <QString>

class MinecraftInstance;

/// The ECLIPSE Client that comes with the launcher
namespace Aura {
/// Empty if this launcher has none
QString clientPack();
/// The Minecraft version it is for
QString clientGameVersion();
/// Null if it is not installed
MinecraftInstance* clientInstance();
/// Replaces older versions of the client mod. Everything else in the instances belongs to the player.
void updateClientMods();
}  // namespace Aura
