#!/bin/sh
# Remove so o programa. Instancias, contas e configuracoes ficam.
set -eu
base="$HOME/.local"
data="${XDG_DATA_HOME:-$base/share}"
rm -f "$base/bin/eclipse-launcher" "$data/applications/eclipse.Launcher.desktop" \
    "$data/icons/hicolor/scalable/apps/eclipse.Launcher.svg" "$data/icons/hicolor/256x256/apps/eclipse.Launcher.png"
rm -rf "$base/opt/eclipse-launcher"
command -v update-desktop-database >/dev/null && update-desktop-database "$data/applications" 2>/dev/null || true
echo "ECLIPSE Launcher removido. Seus mundos, instancias e contas continuam no lugar."
