#!/bin/sh
# Compila, empacota e publica uma versao:  packaging/release.sh 1.0.1 "O que mudou"
# Com --dry-run no fim, para antes de publicar. Os arquivos ficam em ../dist/<versao>.
set -eu
[ $# -ge 2 ] || { echo "Uso: $0 VERSAO \"O que mudou\" [--dry-run]"; exit 1; }
version=$1
notes=$2
dry=${3:-}
echo "$version" | grep -Eq '^[0-9]+\.[0-9]+\.[0-9]+$' || { echo "A versao tem que ser como 1.2.3"; exit 1; }

repo=ECLIPSE-beep/eclipse-launcher-releases
root=$(readlink -f "$(dirname "$(readlink -f "$0")")/..")
base=$(dirname "$root")
tools="$base/.tools"
build="$base/build"
dist="$base/dist/$version"
name="eclipse-launcher-$version-linux-x86_64"
jdk="$tools/j25/root/usr/lib/jvm/java-25-openjdk"
gradle="$tools/j25/root/usr/share/java/gradle/bin/gradle"
cd "$root"

[ ! -e "$dist" ] || { echo "$dist ja existe. Apague a pasta para refazer."; exit 1; }
if [ "$dry" != "--dry-run" ]; then
    [ -z "$(git status --porcelain)" ] || { echo "Ha mudancas sem commit."; exit 1; }
    ! gh release view "v$version" -R "$repo" >/dev/null 2>&1 || { echo "A versao $version ja foi publicada."; exit 1; }
fi

echo "== Client"
JAVA_HOME="$jdk" GRADLE_USER_HOME="$tools/gradle-home" "$gradle" -p "$base/eclipse-client" --console=plain -q build
python3 "$base/eclipse-client/pack/make_mrpack.py" "$base/eclipse-client/dist/eclipse-client.mrpack"

echo "== Launcher"
echo "$version" > ECLIPSE_VERSION
# Nada do que ficou guardado na pasta de compilacao pode ir para uma versao publicada
cmake -S . -B "$build" -U ECLIPSE_UPDATE_URL -U Launcher_NEWS_RSS_URL -U Launcher_NEWS_OPEN_URL -U Launcher_BUG_TRACKER_URL -DLauncher_APP_BINARY_NAME=eclipse-launcher >/dev/null
ninja -C "$build" -j3
mkdir -p "$dist/$name"
cmake --install "$build" --strip --prefix "$dist/$name" >/dev/null
cp packaging/install.sh packaging/uninstall.sh packaging/LEIA-ME.txt "$dist/$name/"
cp COPYING.md "$dist/$name/LICENSE.md"
tar -C "$dist" --owner=0 --group=0 -czf "$dist/$name.tar.gz" "$name"

echo "== AppImage"
export APPIMAGE_EXTRACT_AND_RUN=1 NO_STRIP=1 ARCH=x86_64 QMAKE=/usr/bin/qmake6 EXTRA_PLATFORM_PLUGINS="libqwayland.so;libqoffscreen.so"
PATH="$tools/appimage:$PATH"
app="$dist/AppDir"
mkdir -p "$app/usr"
cp -r "$dist/$name/bin" "$dist/$name/share" "$app/usr/"
cp COPYING.md "$app/usr/share/EclipseLauncher/LICENSE.md"
linuxdeploy-x86_64.AppImage --appdir "$app" -e "$app/usr/bin/eclipse-launcher" -d "$app/usr/share/applications/eclipse.Launcher.desktop" \
    -i "$app/usr/share/icons/hicolor/256x256/apps/eclipse.Launcher.png" >"$dist/appimage.log" 2>&1
linuxdeploy-x86_64.AppImage --appdir "$app" --plugin qt >>"$dist/appimage.log" 2>&1
plugins="$app/usr/plugins"
mkdir -p "$plugins/iconengines" "$plugins/wayland-graphics-integration-client"
cp /usr/lib/qt6/plugins/iconengines/libqsvgicon.so "$plugins/iconengines/"
cp /usr/lib/qt6/plugins/wayland-graphics-integration-client/*.so "$plugins/wayland-graphics-integration-client/"
linuxdeploy-x86_64.AppImage --appdir "$app" --deploy-deps-only="$plugins/iconengines" \
    --deploy-deps-only="$plugins/wayland-graphics-integration-client" >>"$dist/appimage.log" 2>&1
# Um link nao serve: o programa procura os arquivos dele a partir do lugar de onde foi aberto
cp --remove-destination packaging/AppRun "$app/AppRun"
appimagetool-x86_64.AppImage --no-appstream "$app" "$dist/$name.AppImage" >>"$dist/appimage.log" 2>&1

windows=""
if [ -x "$tools/win/d.sh" ]; then
    echo "== Windows"
    "$tools/win/d.sh" sh -c 'sh /w/conf.sh && sh /w/make.sh' >"$dist/windows.log" 2>&1
    "$tools/win/d.sh" bash /src/packaging/pack-windows.sh "$version" >>"$dist/windows.log" 2>&1
    cp "$tools/win/work/pkg-$version/out/"* "$dist/"
    windows="eclipse-launcher-$version-windows-x86_64-Setup.exe eclipse-launcher-$version-windows-x86_64-portable.zip"
fi

echo "== Codigo-fonte do launcher (GPL-3.0)"
if [ "$dry" != "--dry-run" ] && [ -n "$(git status --porcelain)" ]; then
    git commit -q -am "Release $version"
fi
source="eclipse-launcher-$version-source"
git archive --prefix="$source/" -o "$dist/source.tar" HEAD
git -C libraries/libnbtplusplus archive --prefix="$source/libraries/libnbtplusplus/" -o "$dist/libnbt.tar" HEAD
tar -Af "$dist/source.tar" "$dist/libnbt.tar"
gzip -c "$dist/source.tar" > "$dist/$source.tar.gz"
cp "$base/eclipse-client/dist/eclipse-client.mrpack" "$dist/eclipse-client-$version.mrpack"
(cd "$dist" && sha256sum "$name.tar.gz" "$name.AppImage" "$source.tar.gz" "eclipse-client-$version.mrpack" $windows > SHA256SUMS && cat SHA256SUMS)

if [ "$dry" = "--dry-run" ]; then
    echo "Nada foi publicado. Os arquivos estao em $dist"
    exit 0
fi
git push origin master
cd "$dist"
gh release create "v$version" -R "$repo" --title "ECLIPSE Launcher $version" --notes "$notes" \
    "$name.tar.gz" "$name.AppImage" "$source.tar.gz" "eclipse-client-$version.mrpack" $windows SHA256SUMS
