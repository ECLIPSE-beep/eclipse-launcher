# Monta a pasta de instalacao do Windows, o instalador e o portable:  pack.sh VERSAO
set -e
export PATH=/work/llvm-mingw/bin:$PATH
v=$1
p=/work/pkg-$v; [ ! -e $p ] || { echo "$p ja existe"; exit 1; }
i=$p/install; mkdir -p $i/jars $p/program_info $p/out
B=/work/build; Q=/work/qt/6.11.2/llvm-mingw_64
for e in eclipse-launcher eclipse-launcher_filelink; do
  f=$(find $B -maxdepth 2 -name $e.exe | head -1); cp "$f" $i/; llvm-strip $i/$e.exe
done
cp $B/jars/*.jar $B/jars/eclipse-client.mrpack $i/jars/
for d in platforms styles imageformats iconengines tls networkinformation; do
  mkdir -p $i/$d; find $Q/plugins/$d -name '*.dll' -exec cp {} $i/$d/ \;
done
rmdir $i/* 2>/dev/null || true
printf ' ' > $i/qt.conf
cp /src/launcher/qtlogging.ini $i/
deps() { llvm-objdump -p "$1" | sed -n 's/.*DLL Name: //p'; }
again=1
while [ $again = 1 ]; do
  again=0
  for f in $(find $i -name '*.exe' -o -name '*.dll'); do
    for d in $(deps $f); do
      [ -e $i/$d ] && continue
      # A libc++ do compilador primeiro: a do Qt e mais velha, e a do MSYS2 tem outro conteudo
      for s in /work/llvm-mingw/x86_64-w64-mingw32/bin $Q/bin /work/msys/clang64/bin; do
        if [ -e $s/$d ]; then cp $s/$d $i/; again=1; break; fi
      done
      [ -e $i/$d ] || echo "$d" >> $p/sistema.txt
    done
  done
done
sort -u $p/sistema.txt > $p/s2; echo "DLLs do sistema:"; tr '\n' ' ' < $p/s2; echo
# O Wine abre mesmo com funcao faltando, o Windows nao
python3 -I /src/packaging/check-imports.py $i llvm-objdump
cp /src/program_info/eclipselauncher.ico $p/program_info/
cp /src/COPYING.md $i/LICENSE.md
cd $i && makensis -V2 -NOCD $B/program_info/win_install.nsi
n=eclipse-launcher-$v-windows-x86_64
mv $p/EclipseLauncher-Setup.exe $p/out/$n-Setup.exe
cp -r $i $p/portable; cp /src/program_info/portable.txt $p/portable/
cd $p/portable && 7z a -tzip ../out/$n-portable.zip . >/dev/null
find $i | sort | sed "s#$i##"; ls -la $p/out
