#!/bin/sh
# Instala o ECLIPSE Launcher so para o seu usuario, sem senha.
# O programa vai para ~/.local/opt/eclipse-launcher; fora dali, so o atalho do menu, o icone e um atalho em ~/.local/bin.
set -eu
here=$(dirname "$(readlink -f "$0")")
base="$HOME/.local"
app="$base/opt/eclipse-launcher"
data="${XDG_DATA_HOME:-$base/share}"

missing=$(ldd "$here/bin/eclipse-launcher" 2>&1 | grep 'not found' || true)
if [ -n "$missing" ]; then
    echo "Faltam bibliotecas no sistema:"
    echo "$missing"
    echo "No Arch/CachyOS: sudo pacman -S --needed qt6-base qt6-svg qt6-networkauth qt6-5compat qt6-imageformats cmark libarchive qrencode tomlplusplus"
    exit 1
fi

mkdir -p "$base/opt" "$base/bin" "$data/applications" "$data/icons/hicolor/scalable/apps" "$data/icons/hicolor/256x256/apps"
# A versao nova fica pronta ao lado, e so entao troca de lugar com a antiga
rm -rf "$app.new"
mkdir "$app.new"
cp -r "$here/bin" "$here/share" "$here/uninstall.sh" "$here/LICENSE.md" "$here/LEIA-ME.txt" "$app.new/"
rm -rf "$app"
mv "$app.new" "$app"

# Um link nao serve: o programa procura os arquivos dele a partir do lugar de onde foi aberto
rm -f "$base/bin/eclipse-launcher"
printf '#!/bin/sh\nexec "%s" "$@"\n' "$app/bin/eclipse-launcher" > "$base/bin/eclipse-launcher"
chmod +x "$base/bin/eclipse-launcher"
cp -f "$app/share/icons/hicolor/scalable/apps/eclipse.Launcher.svg" "$data/icons/hicolor/scalable/apps/"
cp -f "$app/share/icons/hicolor/256x256/apps/eclipse.Launcher.png" "$data/icons/hicolor/256x256/apps/"
sed "s|^Exec=.*|Exec=\"$app/bin/eclipse-launcher\"|" "$app/share/applications/eclipse.Launcher.desktop" > "$data/applications/eclipse.Launcher.desktop"
command -v update-desktop-database >/dev/null && update-desktop-database "$data/applications" 2>/dev/null || true
command -v gtk-update-icon-cache >/dev/null && gtk-update-icon-cache -q -t "$data/icons/hicolor" 2>/dev/null || true

echo "Instalado em $app"
echo "Procure por \"ECLIPSE Launcher\" no menu, ou rode: $base/bin/eclipse-launcher"
echo "Para remover: $app/uninstall.sh"
