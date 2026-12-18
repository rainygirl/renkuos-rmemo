#!/bin/sh
# Cross-compiles R Memo and its Deskbar item on a workstation with Docker and
# leaves dist/<arch>/RMemo and dist/<arch>/RMemoTray, resources attached.
# Uses the RenkuOS build trees in local containers, as R AppMarket's and
# R Battery's tools/cross-build.sh do:
#
#   tools/cross-build.sh arm64      gcc 13, the arm64 tree (haiku-builder)
#   tools/cross-build.sh x86_64     gcc 13, an x86_64 sysroot (haiku-chromium)
#   tools/cross-build.sh x86_gcc2   the 32-bit hybrid (vaio-p-builder): R Memo
#                                   with its secondary-architecture gcc 13 (it
#                                   is what the rmemo_x86 package ships), the
#                                   Deskbar item with the primary gcc 2.95 --
#                                   Deskbar there is a gcc2 program and loads
#                                   only gcc2 add-ons
#
#   ARM64_CONTAINER   default haiku-builder
#   ARM64_GENERATED   default /root/renku-arm64-work/generated.arm64
#   X64_CONTAINER     default haiku-chromium
#   X64_SYSROOT       default /root/sysroot-x64
#   X64_CXX           default /root/gen-x64/cross-tools-x86_64/bin/x86_64-unknown-haiku-g++
#   X86_CONTAINER     default vaio-p-builder
#   X86_GENERATED     default /vaio-p/work/generated.x86_gcc2h
#   X86_SOURCE        default /vaio-p/work/renku (Haiku source tree, gcc2 headers)
set -e

ARCH="$1"
HERE="$(cd "$(dirname "$0")/.." && pwd)"
OUT="$HERE/dist/$ARCH"

ARM64_CONTAINER="${ARM64_CONTAINER:-haiku-builder}"
ARM64_GENERATED="${ARM64_GENERATED:-/root/renku-arm64-work/generated.arm64}"
X64_CONTAINER="${X64_CONTAINER:-haiku-chromium}"
X64_SYSROOT="${X64_SYSROOT:-/root/sysroot-x64}"
X64_CXX="${X64_CXX:-/root/gen-x64/cross-tools-x86_64/bin/x86_64-unknown-haiku-g++}"
X86_CONTAINER="${X86_CONTAINER:-vaio-p-builder}"
X86_GENERATED="${X86_GENERATED:-/vaio-p/work/generated.x86_gcc2h}"
X86_SOURCE="${X86_SOURCE:-/vaio-p/work/renku}"

CXXFLAGS="-O2 -Wall -Wno-multichar"

require_container() {
	docker exec "$1" true 2>/dev/null \
		|| { echo "container '$1' is not running" >&2; exit 1; }
}

source_tar() {
	( cd "$HERE" && COPYFILE_DISABLE=1 tar --no-xattrs -cf - \
		RMemo.cpp RMemoTray.cpp RMemoCommon.h )
}

case "$ARCH" in
arm64|x86_64|x86_gcc2) ;;
*)
	echo "usage: $0 arm64|x86_64|x86_gcc2" >&2
	exit 1
	;;
esac

mkdir -p "$OUT"
rm -f "$OUT/RMemo" "$OUT/RMemoTray"

case "$ARCH" in
arm64)
	require_container "$ARM64_CONTAINER"
	G="$ARM64_GENERATED"
	P="$G/objects/haiku/arm64/packaging/packages_build/minimum"
	source_tar | docker exec -i "$ARM64_CONTAINER" sh -c "
		set -e
		W=/tmp/rmemo-cross-\$\$
		mkdir -p \$W/sysroot/boot/system && cd \$W && tar xf -
		ln -sfn $P/hpkg_-haiku_devel.hpkg/contents/develop \$W/sysroot/boot/system/develop
		SYSLIBS=\$(ls -d $G/build_packages/gcc_syslibs-*-arm64/lib | head -1)
		CXX=\"$G/cross-tools-arm64/bin/aarch64-unknown-haiku-g++ --sysroot=\$W/sysroot\"
		for f in RMemo RMemoTray; do
			\$CXX $CXXFLAGS -o \$f \$f.cpp -Xlinker -soname=_APP_ \
				-L$P/hpkg_-haiku.hpkg/contents/lib -L\$SYSLIBS -lbe -lstdc++ >&2
		done
		tar cf - RMemo RMemoTray; cd /; rm -rf \$W" \
		| tar xf - -C "$OUT"
	;;
x86_64)
	require_container "$X64_CONTAINER"
	source_tar | docker exec -i "$X64_CONTAINER" sh -c "
		set -e
		W=/tmp/rmemo-cross-\$\$; mkdir -p \$W && cd \$W && tar xf -
		for f in RMemo RMemoTray; do
			$X64_CXX --sysroot=$X64_SYSROOT $CXXFLAGS -o \$f \$f.cpp \
				-Xlinker -soname=_APP_ \
				-L$X64_SYSROOT/boot/system/develop/lib -L$X64_SYSROOT/boot/system/lib \
				-lbe -lstdc++ >&2
		done
		tar cf - RMemo RMemoTray; cd /; rm -rf \$W" \
		| tar xf - -C "$OUT"
	;;
x86_gcc2)
	require_container "$X86_CONTAINER"
	G="$X86_GENERATED"
	H="$X86_SOURCE"
	P="$G/objects/haiku/x86_gcc2/packaging/packages_build/regular"
	source_tar | docker exec -i "$X86_CONTAINER" sh -c "
		set -e
		W=/tmp/rmemo-cross-\$\$; mkdir -p \$W && cd \$W && tar xf -

		# R Memo: the secondary architecture's gcc 13, against haiku_x86.
		SYSLIBS=\$(ls -d $G/build_packages/gcc_x86_syslibs-13* | head -1)
		SYSDEVEL=\$(ls -d $G/build_packages/gcc_x86_syslibs_devel-13* | head -1)
		S=\$W/sysroot/boot/system
		mkdir -p \$S/develop/lib
		ln -sfn $P/hpkg_-haiku_devel.hpkg/contents/develop/headers \$S/develop/headers
		cp -a $P/hpkg_-haiku_x86_devel.hpkg/contents/develop/lib/x86 \$S/develop/lib/
		ln -sfn $P/hpkg_-haiku_x86.hpkg/contents/lib \$S/lib
		X86DEV=$P/hpkg_-haiku_x86_devel.hpkg/contents/develop
		CXX=\"$G/cross-tools-x86/bin/i586-pc-haiku-g++ --sysroot=\$S/../..\"
		\$CXX -c RMemo.cpp $CXXFLAGS -I\$X86DEV/headers -o RMemo.o >&2
		\$CXX -o RMemo RMemo.o -Xlinker -soname=_APP_ \
			-B\$S/develop/lib/x86/ -L\$S/develop/lib/x86 \
			-L\$SYSDEVEL/develop/lib/x86 -L\$SYSLIBS/lib/x86 \
			-lbe -lstdc++ -lgcc_s >&2

		# The Deskbar item: gcc 2.95, with the flags jam uses for the
		# hybrid's own gcc2 programs.
		CROSS=$G/cross-tools-x86_gcc2
		GCCLIB=\$(ls -d \$CROSS/lib/gcc-lib/i586-pc-haiku/2.95.3-*)
		O=$G/objects/haiku/x86_gcc2/release
		GCC2LIBS=\$(ls -d $G/build_packages/gcc_syslibs_devel-*/develop/lib | head -1)
		INC=\"-I$H/headers/cpp -I$H/headers/glibc -I$H/headers/posix
			-I$H/headers/build/gcc-2.95.3 -I$H/headers -I$H/headers/os
			-I$H/headers/config\"
		for d in app interface kernel locale storage support; do
			INC=\"\$INC -I$H/headers/os/\$d\"
		done
		\$CROSS/bin/i586-pc-haiku-g++ -c RMemoTray.cpp $CXXFLAGS \
			-march=pentium -nostdinc -DARCH_x86 \$INC -o RMemoTray.o >&2
		\$CROSS/bin/i586-pc-haiku-g++ -nostdlib -Xlinker --no-undefined \
			-Xlinker -soname=_APP_ -o RMemoTray \
			\$O/system/glue/arch/x86/crti.o \$GCCLIB/crtbegin.o \
			\$O/system/glue/start_dyn.o \$O/system/glue/init_term_dyn.o \
			RMemoTray.o \$O/kits/libbe.so \$O/system/libroot/libroot.so \
			$P/hpkg_-haiku.hpkg/contents/lib/libstdc++.r4.so \
			\$GCC2LIBS/libgcc.a \$GCCLIB/crtend.o \$O/system/glue/arch/x86/crtn.o >&2
		tar cf - RMemo RMemoTray; cd /; rm -rf \$W" \
		| tar xf - -C "$OUT"
	;;
esac

for f in RMemo RMemoTray; do
	[ -s "$OUT/$f" ] || { echo "$0: building $f for $ARCH failed" >&2; exit 1; }
done

# Signatures, flags, versions and icons, with the arm64 tree's host rc/xres
# (they work on a Haiku ELF of any architecture).
require_container "$ARM64_CONTAINER"
( cd "$HERE" && COPYFILE_DISABLE=1 tar --no-xattrs -cf - RMemo.rdef RMemoTray.rdef \
	-C "$OUT" RMemo RMemoTray ) \
	| docker exec -i "$ARM64_CONTAINER" sh -c "
		set -e
		W=/tmp/rmemo-res-\$\$; mkdir -p \$W && cd \$W && tar xf -
		T=$ARM64_GENERATED/objects/linux/arm64/release/tools
		RC=\$T/rc/rc; [ -x \$RC ] || RC=\$T/rc
		export LD_LIBRARY_PATH=$ARM64_GENERATED/objects/linux/lib
		for f in RMemo RMemoTray; do
			\$RC -o \$f.rsrc \$f.rdef >&2
			\$T/xres -o \$f \$f.rsrc >&2
		done
		tar cf - RMemo RMemoTray; cd /; rm -rf \$W" \
	| tar xf - -C "$OUT"
chmod +x "$OUT/RMemo" "$OUT/RMemoTray"
file "$OUT/RMemo" "$OUT/RMemoTray"
