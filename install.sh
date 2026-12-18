#!/bin/sh
#
# Builds R Memo and its Deskbar item and installs them; R Memo goes into the
# Deskbar's Applications menu. Run this on the Haiku machine itself -- nothing
# here needs a cross-compiler. The Deskbar item is built with the default g++,
# which on a 32-bit x86 hybrid is gcc2: Deskbar there loads only gcc2 add-ons.
#
# Usage:
#   ./install.sh              build and install
#   ./install.sh --uninstall  remove it again
#   ./install.sh --build-only build in place, install nothing

set -e

APP="R Memo"
SRC="RMemo.cpp"
RDEF="RMemo.rdef"
LIBS="-lbe -llocalestub -lroot"
TRAY="RMemoTray"

APPS_DIR="$HOME/config/non-packaged/apps"
# Deskbar does not read ~/config/settings/deskbar/menu directly: it follows the
# search list in /boot/system/data/deskbar/menu_entries, and this is the
# user-writable entry in that list. A symlink here is what makes the app show
# up under Deskbar -> Applications.
MENU_DIR="$HOME/config/non-packaged/data/deskbar/menu/Applications"
DESKTOP_DIR="$HOME/Desktop"

cd "$(dirname "$0")"

if [ "$(uname -s)" != "Haiku" ]; then
	echo "This builds a Haiku application; run it on Haiku." >&2
	exit 1
fi

if [ "$1" = "--uninstall" ]; then
	# Out of the Deskbar first: Deskbar has the item's executable loaded.
	[ -x "$APPS_DIR/$TRAY" ] && "$APPS_DIR/$TRAY" --unload >/dev/null 2>&1 || true
	rm -f "$APPS_DIR/$APP" "$APPS_DIR/$TRAY" "$MENU_DIR/$APP" "$DESKTOP_DIR/$APP"
	echo "Removed $APP."
	exit 0
fi

echo "Compiling..."
g++ -O2 -o "$APP" "$SRC" $LIBS
g++ -O2 -o "$TRAY" "$TRAY.cpp" -lbe

# The resource file is not optional. B_SINGLE_LAUNCH has to come from the app's
# resources rather than a check inside main(): the roster registers the team
# under the signature *before* the binary starts, so an app that asks "am I
# already running?" at startup finds itself and quits -- which looks exactly
# like the Deskbar entry doing nothing at all. Attributes are no substitute
# either; mimeset -F clears a signature attached with addattr.
echo "Attaching resources..."
rc -o RMemo.rsrc "$RDEF"
xres -o "$APP" RMemo.rsrc
mimeset -f "$APP"
rc -o "$TRAY.rsrc" "$TRAY.rdef"
xres -o "$TRAY" "$TRAY.rsrc"
mimeset -f "$TRAY"
rm -f RMemo.rsrc "$TRAY.rsrc"

if [ "$1" = "--build-only" ]; then
	echo "Built ./$APP and ./$TRAY (not installed)."
	exit 0
fi

echo "Installing..."
mkdir -p "$APPS_DIR" "$MENU_DIR" "$DESKTOP_DIR"
# Stop a running copy first: overwriting the binary underneath it leaves the
# Deskbar entry pointing at a file the running team no longer matches.
quit application/x-vnd.RMemo >/dev/null 2>&1 || true
# Deskbar maps the item's executable while the item is shown; overwriting it
# underneath crashes Deskbar. Take the item out first (the choice to show it
# is kept) and put it back below.
[ -x "$APPS_DIR/$TRAY" ] && "$APPS_DIR/$TRAY" --unload >/dev/null 2>&1 || true
cp -f "$APP" "$APPS_DIR/$APP"
cp -f "$TRAY" "$APPS_DIR/$TRAY"

# Tracker draws a blank document icon unless two attributes are right, and cp
# sets neither: recent Haiku no longer sniffs ELF files, so the copy inherits
# BEOS:TYPE "application/octet-stream" and carries no BEOS:ICON at all. resattr
# copies the icon out of the binary's own resources, and BEOS:TYPE has to say
# this is an executable.
resattr -O -o "$APPS_DIR/$APP" "$APPS_DIR/$APP" 2>/dev/null \
	|| echo "install.sh: resattr failed; the icon may show as a blank document" >&2
addattr -t mime BEOS:TYPE application/x-vnd.be-elfexecutable "$APPS_DIR/$APP" 2>/dev/null || true
resattr -O -o "$APPS_DIR/$TRAY" "$APPS_DIR/$TRAY" 2>/dev/null || true
addattr -t mime BEOS:TYPE application/x-vnd.be-elfexecutable "$APPS_DIR/$TRAY" 2>/dev/null || true
ln -sf "$APPS_DIR/$APP" "$MENU_DIR/$APP"
ln -sf "$APPS_DIR/$APP" "$DESKTOP_DIR/$APP"
rm -f "$APP" "$TRAY"
# Back into the Deskbar, if it was turned on with "Show in Deskbar".
"$APPS_DIR/$TRAY" --login >/dev/null 2>&1 &

echo "Installed to $APPS_DIR/$APP"
echo "Find it in Deskbar -> Applications -> $APP"
