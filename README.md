# ECLIPSE Launcher

Launcher de Minecraft para Linux e Windows, com o ECLIPSE Client incluído.

**[Baixar](https://github.com/ECLIPSE-beep/eclipse-launcher-releases/releases/latest)**

> Baseado no [Prism Launcher](https://prismlauncher.org), mas **não é o Prism Launcher**: não é feito, apoiado nem afiliado ao projeto.
> Problemas com o ECLIPSE Launcher não devem ser relatados a eles.

## O que tem

- **Play**: jogar, trocar de versão e ver as notícias numa tela só.
- **Mods**: cards para ligar, desligar e remover, e busca no Modrinth e no CurseForge sem sair da aba.
- **Skins**: biblioteca de skins, capas e prévia em 3D.
- **Servers**: os servidores de todas as instâncias numa lista só, com MOTD e jogadores online.
- **Settings**: o essencial em cards, e todas as opções do Prism Launcher por categoria.
- **Temas**: o do ECLIPSE, ou as cores do Noctalia no Linux.
- **Atualização**: avisa quando há versão nova, confere o SHA-256 e instala, se você aceitar.

## ECLIPSE Client

Um pacote para Minecraft 26.2 (Fabric), instalado pelo card na tela de versões: mods de desempenho e um mod próprio com HUD, HUD de PvP
e tela inicial. `Shift` direito abre o menu. É uma instância comum, então dá para adicionar e remover mods à vontade.
O client é um programa à parte, que só acompanha o launcher, e o código dele não é aberto.

## Instalar

| Sistema | Arquivo | Como |
| --- | --- | --- |
| Linux | `.tar.gz` | Extraia e rode `./install.sh` (só para o seu usuário, sem senha). Precisa do Qt 6.12 do sistema. |
| Linux | `.AppImage` | Dê permissão de execução e abra. Precisa de glibc 2.43 e de um processador x86-64-v3. |
| Windows 10 e 11 | `-Setup.exe` | Abra o instalador. Ainda é experimental, e não é assinado: o SmartScreen vai avisar. |
| Windows 10 e 11 | `-portable.zip` | Extraia e abra `eclipse-launcher.exe`. |

No Linux, se existir `~/.local/share/PrismLauncher`, o launcher usa as instâncias e contas de lá, com configurações próprias.
Não abra os dois ao mesmo tempo. Para separar, crie `~/.local/share/EclipseLauncher` antes do primeiro uso.

A lista de servidores é compartilhada: cada instância recebe os servidores que faltam nela. O original fica guardado ao lado, como
`servers.dat.12hr-backup`.

## Compilar

É um projeto CMake com Qt 6, como o Prism Launcher. No Arch Linux:

```sh
sudo pacman -S --needed base-devel cmake ninja extra-cmake-modules qt6-base qt6-svg qt6-networkauth qt6-5compat qt6-imageformats cmark libarchive qrencode tomlplusplus jdk17-openjdk
git clone --recurse-submodules https://github.com/ECLIPSE-beep/eclipse-launcher.git
cd eclipse-launcher
JAVA_HOME=/usr/lib/jvm/java-17-openjdk cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF
ninja -C build
```

## Licença

O launcher é distribuído sob a [GPL-3.0](LICENSE), como o Prism Launcher e o MultiMC, de onde ele vem. Veja [COPYING.md](COPYING.md).
A fonte Nunito usa a [SIL Open Font License](launcher/resources/aura/OFL.txt).
O ECLIPSE Client não faz parte do launcher e não está sob essa licença.

Minecraft é da Mojang AB. Este projeto não é afiliado a ela.
