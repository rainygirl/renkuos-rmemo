#!/bin/sh
# make-hpkg.sh - turn dist/<arch>/ into an installable package.
#
#   tools/make-hpkg.sh arm64|x86_64|x86_gcc2 [version-revision]
#
#   arm64, x86_64   rmemo-<version>-<arch>.hpkg
#   x86_gcc2        rmemo_x86-<version>-x86_gcc2.hpkg: R Memo built for the
#                   hybrid's secondary architecture, its Deskbar item for the
#                   primary one (Deskbar loads only gcc2 add-ons there)
#
# Build dist/<arch>/ first, with tools/cross-build.sh <arch>. The version
# defaults to package/VERSION. On RenkuOS/Haiku the system's package tool is
# used; anywhere else the Linux build of it in the arm64 RenkuOS build tree
# inside a local Docker container. The package only holds files, so either
# can make the package of any architecture. Writes dist/<name>.hpkg.
#
#   PACKAGER   packager field (default "RENKU <renku@localhost>")
#   VENDOR     vendor field (default "RENKU")
#   ARM64_CONTAINER, ARM64_GENERATED   for the Docker route (default
#              haiku-builder, /root/renku-arm64-work/generated.arm64)
set -eu

ARM64_CONTAINER=${ARM64_CONTAINER:-haiku-builder}
ARM64_GENERATED=${ARM64_GENERATED:-/root/renku-arm64-work/generated.arm64}

die() { echo "error: $*" >&2; exit 1; }

here=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
arch=${1:-}
version=${2:-$(cat "$here/package/VERSION")}
case $version in
	*-*) ;;
	*) die "the version needs a revision, as in 1.1.0-1" ;;
esac
plain=${version%-*}

case $arch in
	arm64|x86_64)
		name=rmemo
		provides="rmemo = $plain"
		requires="haiku"
		replaces=""
		;;
	x86_gcc2)
		name=rmemo_x86
		provides="rmemo_x86 = $plain
	rmemo = $plain"
		requires="haiku_x86
	haiku"
		replaces="replaces {
	rmemo
}"
		;;
	*) die "usage: $0 arm64|x86_64|x86_gcc2 [version-revision]" ;;
esac

if [ "$(uname -s)" = Haiku ]; then
	native=1
else
	native=0
	docker exec "$ARM64_CONTAINER" true 2>/dev/null \
		|| die "not on RenkuOS/Haiku, and container $ARM64_CONTAINER is not running"
fi

dist=$here/dist/$arch
for f in RMemo RMemoTray; do
	[ -f "$dist/$f" ] || die "missing $dist/$f (run tools/cross-build.sh $arch)"
done

stage=$here/dist/.stage-$arch
rm -rf "$stage"
mkdir -p "$stage/apps" "$stage/data/deskbar/menu/Applications" \
	"$stage/data/user_launch" "$stage/documentation/packages/$name"
install -m 0755 "$dist/RMemo" "$stage/apps/R Memo"
install -m 0755 "$dist/RMemoTray" "$stage/apps/RMemoTray"
ln -s "../../../../apps/R Memo" "$stage/data/deskbar/menu/Applications/R Memo"
install -m 0644 "$here/package/rmemo-tray.launch" "$stage/data/user_launch/rmemo-tray"
install -m 0644 "$here"/README*.md "$stage/documentation/packages/$name/"

cat > "$stage/.PackageInfo" <<INFO
name		$name
version		$version
architecture	$arch
summary		"Notes that sit on the desktop and look like notes"
description	"R Memo is a desktop sticky-note application for Haiku. Every note is a borderless window that draws itself, so the notes look like paper instead of like dialogs. Alt-F searches all notes as you type, in any language and without regard to case, and brings the chosen note to the front with the match selected. An optional Deskbar item opens a new note with one click."
packager	"${PACKAGER:-RENKU <renku@localhost>}"
vendor		"${VENDOR:-RENKU}"
copyrights {
	"2026 rainygirl"
}
licenses {
	"MIT"
}
urls {
	"https://github.com/rainygirl/renkuos-rmemo"
}
provides {
	$provides
	app:r_memo = $plain
}
requires {
	$requires
}
$replaces
INFO

out=$here/dist/$name-$version-$arch.hpkg
rm -f "$out"
if [ $native = 1 ]; then
	(cd "$stage" && package create -q "$out")
	package list "$out"
else
	remote=/tmp/rmemo-hpkg.$$
	docker exec "$ARM64_CONTAINER" mkdir -p "$remote/root"
	COPYFILE_DISABLE=1 tar --no-xattrs --no-mac-metadata -cf - -C "$stage" . \
		| docker exec -i "$ARM64_CONTAINER" tar xf - --no-same-owner -C "$remote/root"
	# The Linux build of `package` reads file attributes from its build
	# tree's attribute emulation, <generated>/attributes/<inode>/, which
	# keeps the attributes of deleted files: a staged file that gets a reused
	# inode would carry another file's type, signature or icon into the
	# package. So the tool runs with a private copy of its libraries whose
	# emulation uses an empty directory of this run: the package carries no
	# file attributes (the programs' signatures and icons are their
	# resources), and the shared database is neither read nor changed. The
	# path in the library is replaced by one of the same length.
	docker exec -i "$ARM64_CONTAINER" sh -s "$ARM64_GENERATED/objects/linux/lib" "$remote" <<'EOS'
set -e
mkdir -p "$2/lib" && cp "$1"/*.so "$2/lib/"
old=$(grep -ao '/[[:alnum:]/._-]*/attributes' "$2/lib/libroot_build.so" | head -1)
new="$2/a"; while [ ${#new} -lt ${#old} ]; do new="${new}a"; done
[ -n "$old" ] && [ ${#new} -eq ${#old} ] || { echo "cannot redirect $old" >&2; exit 1; }
OLD=$old NEW=$new perl -0777 -pi -e 's/\Q$ENV{OLD}\E\0/$ENV{NEW}\0/' "$2/lib/libroot_build.so"
grep -q "$new" "$2/lib/libroot_build.so" && mkdir "$new"
EOS
	# arm64 packages are zlib-compressed, as the other R apps' are.
	compression=
	[ "$arch" = arm64 ] && compression="-z zlib"
	docker exec "$ARM64_CONTAINER" sh -c "
		set -e
		export LD_LIBRARY_PATH='$remote/lib'
		P=$ARM64_GENERATED/objects/linux/arm64/release/tools/package/package
		cd '$remote/root' && \$P create -q $compression ../pkg.hpkg && \$P list ../pkg.hpkg
		if \$P list -a ../pkg.hpkg | grep -q '^ *<'; then
			echo 'the package has file attributes:' >&2
			\$P list -a ../pkg.hpkg | grep -B1 '^ *<' >&2; exit 1
		fi"
	docker cp "$ARM64_CONTAINER:$remote/pkg.hpkg" "$out"
	docker exec "$ARM64_CONTAINER" rm -rf "$remote"
fi
rm -rf "$stage"
echo "$out"
