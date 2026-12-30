#!/usr/bin/env bash
# Fait l'exe publié : _essai/publie/sesame.exe. Différences avec « blood build » :
# - tourne sur tout processeur accepté par Windows 11 (Blood vise AVX2, ici SSE4.2 suffit) ;
# - n'a pas besoin de VCRUNTIME140.dll, absent d'un Windows neuf ;
# - porte l'icône et le numéro de version.
# « bash publier.sh -DSESAME_ESSAI » fait la même en version d'essai (voir essai.sh), à ne jamais publier.
# Il faut blood, clang et llvm-rc dans le PATH, sous Git Bash.
set -e
cd "$(dirname "$0")"
export MSYS2_ARG_CONV_EXCL='*'
D=_essai/publie; mkdir -p $D; rm -rf $D/*; mkdir $D/obj
blood build sesame.main --emit ir -o $D/ir
cd $D
grep -q -- '-march=x86-64-v3' ir/MANIFEST.txt
C="$(sed -n 's/^cflags: //p' ir/MANIFEST.txt | tr -d '\r' | sed 's/-march=x86-64-v3/-march=x86-64-v2/; s/-fms-runtime-lib=dll/-fms-runtime-lib=static/')"
N="$(sed -n 's/^native-cflags: //p' ir/MANIFEST.txt | tr -d '\r' | sed 's/-march=x86-64-v3/-march=x86-64-v2/; s/-fms-runtime-lib=dll/-fms-runtime-lib=static/')"
sed -i 's/"target-cpu"="x86-64-v3"/"target-cpu"="x86-64-v2"/' ir/*.ll
# La seule instruction AVX2 demandée par nom : la même, en deux moitiés de 16 octets.
for f in $(grep -l 'llvm\.x86\.avx2\.pshuf\.b' ir/*.ll); do
  sed -i '/^declare .*@llvm\.x86\.avx2\.pshuf\.b(/d; s/@llvm\.x86\.avx2\.pshuf\.b(/@pshufb_en_deux(/g' "$f"
  grep -q '^declare .*@llvm\.x86\.ssse3\.pshuf\.b\.128(' "$f" || echo 'declare <16 x i8> @llvm.x86.ssse3.pshuf.b.128(<16 x i8>, <16 x i8>)' >> "$f"
  cat >> "$f" <<'IR'
define internal <32 x i8> @pshufb_en_deux(<32 x i8> %a, <32 x i8> %m) alwaysinline {
  %a0 = shufflevector <32 x i8> %a, <32 x i8> poison, <16 x i32> <i32 0, i32 1, i32 2, i32 3, i32 4, i32 5, i32 6, i32 7, i32 8, i32 9, i32 10, i32 11, i32 12, i32 13, i32 14, i32 15>
  %a1 = shufflevector <32 x i8> %a, <32 x i8> poison, <16 x i32> <i32 16, i32 17, i32 18, i32 19, i32 20, i32 21, i32 22, i32 23, i32 24, i32 25, i32 26, i32 27, i32 28, i32 29, i32 30, i32 31>
  %m0 = shufflevector <32 x i8> %m, <32 x i8> poison, <16 x i32> <i32 0, i32 1, i32 2, i32 3, i32 4, i32 5, i32 6, i32 7, i32 8, i32 9, i32 10, i32 11, i32 12, i32 13, i32 14, i32 15>
  %m1 = shufflevector <32 x i8> %m, <32 x i8> poison, <16 x i32> <i32 16, i32 17, i32 18, i32 19, i32 20, i32 21, i32 22, i32 23, i32 24, i32 25, i32 26, i32 27, i32 28, i32 29, i32 30, i32 31>
  %r0 = call <16 x i8> @llvm.x86.ssse3.pshuf.b.128(<16 x i8> %a0, <16 x i8> %m0)
  %r1 = call <16 x i8> @llvm.x86.ssse3.pshuf.b.128(<16 x i8> %a1, <16 x i8> %m1)
  %r = shufflevector <16 x i8> %r0, <16 x i8> %r1, <32 x i32> <i32 0, i32 1, i32 2, i32 3, i32 4, i32 5, i32 6, i32 7, i32 8, i32 9, i32 10, i32 11, i32 12, i32 13, i32 14, i32 15, i32 16, i32 17, i32 18, i32 19, i32 20, i32 21, i32 22, i32 23, i32 24, i32 25, i32 26, i32 27, i32 28, i32 29, i32 30, i32 31>
  ret <32 x i8> %r
}
IR
done
for f in ir/*.ll; do clang -c $C "$f" -o "obj/$(basename "$f").obj"; done
(cd ir && clang -c $N $1 -D_CRT_SECURE_NO_WARNINGS native/p0000/natif/sesame_win.c -o ../obj/natif.obj)
llvm-rc /I ../../natif /FO sesame.res ../../natif/sesame.rc
clang -fms-runtime-lib=static -fuse-ld=lld -Wl,/Brepro -Wl,/STACK:8388608 -Wl,/OPT:REF -Wl,/OPT:ICF -Wl,/DEBUG:NONE -Wl,/MANIFEST:NO \
  -Wl,/NODEFAULTLIB:libucrt -Wl,/NODEFAULTLIB:msvcrt -Wl,/NODEFAULTLIB:vcruntime -o sesame.exe obj/*.obj sesame.res \
  -lkernel32 -luser32 -lgdi32 -lole32 -loleaut32 -ladvapi32 -luuid -lsynchronization -lbcrypt -lws2_32 -llegacy_stdio_definitions -llibcmt -lucrt -llibvcruntime
llvm-objdump -p sesame.exe | grep 'DLL Name' | sort
if llvm-objdump -p sesame.exe | grep -qiE 'DLL Name: (vcruntime|msvcp)'; then echo "dépend encore de VCRUNTIME"; exit 1; fi
echo "lignes AVX (le C de Microsoft en a, derrière un test du processeur) : $(llvm-objdump -d --no-show-raw-insn sesame.exe | grep -cE '%[yz]mm' || true)"
sha256sum sesame.exe; ls -l sesame.exe
