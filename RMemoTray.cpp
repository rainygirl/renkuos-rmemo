/*
 * R Memo's Deskbar item: a small note in the Deskbar tray. A click opens a
 * new note; a secondary click opens a menu (new note, search the notes,
 * remove the item).
 *
 * Like the other R tray items (R Battery, R Temperature, R Weather), this one
 * executable is both the program that puts the item into the tray and the
 * Deskbar add-on that Deskbar loads to draw it (instantiate_deskbar_item).
 * It is a program of its own and not part of R Memo because on a 32-bit x86
 * hybrid Deskbar is a gcc2 program and loads only gcc2 add-ons, while R Memo
 * there is built with the modern compiler. So this file is C++98 and talks
 * to R Memo only with messages: a running R Memo gets them directly, and
 * otherwise it is started with "--new" (it is single launch, so there is
 * never a second copy).
 *
 *   RMemoTray            add the item to the tray and remember that
 *   RMemoTray --remove   take it out of the tray and remember that
 *   RMemoTray --login    add it if it is wanted and not there yet (login)
 *   RMemoTray --unload   take it out without changing the choice (used
 *                        before the executable is replaced)
 *
 * R Memo's "Show in Deskbar" menu item runs the first two. The choice is in
 * ~/config/settings/RMemo/tray; with no such file the item is not wanted.
 *
 * Distributed under the terms of the MIT License.
 */

#include <Application.h>
#include <Deskbar.h>
#include <Directory.h>
#include <Entry.h>
#include <File.h>
#include <FindDirectory.h>
#include <MenuItem.h>
#include <Messenger.h>
#include <OS.h>
#include <Path.h>
#include <PopUpMenu.h>
#include <Roster.h>
#include <View.h>
#include <Window.h>
#include <image.h>

#include <stdio.h>
#include <string.h>

#include "RMemoCommon.h"


static const uint32 kMsgTrayNew		= 'tnew';
static const uint32 kMsgTraySearch	= 'tsrc';
static const uint32 kMsgTrayRemove	= 'trem';

static const char* const* sStrings = kStringsEn;

static inline const char*
T(string_id id)
{
	return sStrings[id];
}


// #pragma mark - the choice


static bool
tray_settings_path(BPath& path, bool create)
{
	if (find_directory(B_USER_SETTINGS_DIRECTORY, &path, create) != B_OK)
		return false;
	if (path.Append(kSettingsDirName) != B_OK)
		return false;
	if (create && create_directory(path.Path(), 0755) != B_OK)
		return false;
	return path.Append(kTraySettingsFileName) == B_OK;
}


static bool
tray_wanted()
{
	BPath path;
	if (!tray_settings_path(path, false))
		return false;
	BFile file(path.Path(), B_READ_ONLY);
	if (file.InitCheck() != B_OK)
		return false;
	char buffer[8];
	ssize_t length = file.Read(buffer, sizeof(buffer) - 1);
	if (length <= 0)
		return false;
	buffer[length] = '\0';
	return strncmp(buffer, "on", 2) == 0;
}


static void
set_tray_wanted(bool wanted)
{
	BPath path;
	if (!tray_settings_path(path, true))
		return;
	BFile file(path.Path(), B_WRITE_ONLY | B_CREATE_FILE | B_ERASE_FILE);
	if (file.InitCheck() != B_OK)
		return;
	const char* value = wanted ? "on\n" : "off\n";
	file.Write(value, strlen(value));
}


// #pragma mark - talking to R Memo


extern "C" _EXPORT BView* instantiate_deskbar_item(float maxWidth,
	float maxHeight);


// R Memo lies next to this executable, which inside Deskbar is one of
// Deskbar's images: the one that holds this very function.
static bool
find_rmemo(entry_ref* ref)
{
	image_info info;
	int32 cookie = 0;
	addr_t self = (addr_t)&instantiate_deskbar_item;
	while (get_next_image_info(B_CURRENT_TEAM, &cookie, &info) == B_OK) {
		addr_t text = (addr_t)info.text;
		if (self < text || self >= text + info.text_size)
			continue;

		BPath path(info.name);
		BPath folder;
		if (path.InitCheck() != B_OK || path.GetParent(&folder) != B_OK
			|| folder.Append("R Memo") != B_OK)
			return false;
		BEntry entry(folder.Path());
		return entry.Exists() && entry.GetRef(ref) == B_OK;
	}
	return false;
}


// A running R Memo gets the message; otherwise it is started with the
// matching argument. Either way there is only ever one R Memo (it is single
// launch). It is started by its path: the packaged executable carries no
// signature attribute, so the MIME database may not know where it is.
static void
ask_rmemo(uint32 what, const char* argument)
{
	BMessenger messenger(kAppSignature);
	if (messenger.IsValid() && messenger.SendMessage(what) == B_OK)
		return;

	const char* arguments[] = { argument, NULL };
	entry_ref ref;
	if (find_rmemo(&ref) && be_roster->Launch(&ref, 1, arguments) == B_OK)
		return;
	be_roster->Launch(kAppSignature, 1, arguments);
}


// #pragma mark - TrayView


class TrayView : public BView {
public:
							TrayView(BRect frame);
							TrayView(BMessage* archive);

	static	BArchivable*	Instantiate(BMessage* archive);
	virtual	status_t		Archive(BMessage* archive, bool deep = true) const;

	virtual	void			AttachedToWindow();
	virtual	void			Draw(BRect updateRect);
	virtual	void			MouseDown(BPoint where);
	virtual	void			MessageReceived(BMessage* message);

private:
			void			_Init();
			void			_ShowMenu(BPoint where);
			BRect			_Scaled(float left, float top, float right,
								float bottom) const;
			BPoint			_Scaled(float x, float y) const;
};


TrayView::TrayView(BRect frame)
	:
	BView(frame, kTrayName, B_FOLLOW_NONE, B_WILL_DRAW)
{
	_Init();
}


TrayView::TrayView(BMessage* archive)
	:
	BView(archive)
{
	_Init();
}


void
TrayView::_Init()
{
	sStrings = ChooseLanguage();
	SetViewColor(B_TRANSPARENT_COLOR);
}


BArchivable*
TrayView::Instantiate(BMessage* archive)
{
	if (!validate_instantiation(archive, kTrayName))
		return NULL;
	return new TrayView(archive);
}


status_t
TrayView::Archive(BMessage* archive, bool deep) const
{
	status_t status = BView::Archive(archive, deep);
	if (status == B_OK)
		status = archive->AddString("add_on", kTraySignature);
	if (status == B_OK)
		status = archive->AddString("class", kTrayName);
	return status;
}


void
TrayView::AttachedToWindow()
{
	BView::AttachedToWindow();
	if (Parent() != NULL)
		SetLowColor(Parent()->ViewColor());
	else
		SetLowColor(ui_color(B_MENU_BACKGROUND_COLOR));
	SetToolTip(T(kStrTrayTip));
}


// The glyph is laid out on a 16 px grid and scaled to the view, which is as
// tall as the Deskbar's tray (16 px unless the Deskbar is bigger).
BRect
TrayView::_Scaled(float left, float top, float right, float bottom) const
{
	float scale = (Bounds().Height() + 1) / 16.0f;
	return BRect(left * scale, top * scale, (right + 1) * scale - 1,
		(bottom + 1) * scale - 1);
}


BPoint
TrayView::_Scaled(float x, float y) const
{
	float scale = (Bounds().Height() + 1) / 16.0f;
	return BPoint(x * scale, y * scale);
}


void
TrayView::Draw(BRect updateRect)
{
	FillRect(Bounds(), B_SOLID_LOW);

	// R Memo's yellow note: the sheet, its header strip, the folded corner
	// and a plus for "new note".
	const rgb_color sheet = { 254, 243, 166, 255 };
	const rgb_color header = { 229, 214, 120, 255 };
	const rgb_color fold = { 214, 196, 104, 255 };
	const rgb_color edge = { 128, 108, 40, 255 };
	const rgb_color ink = { 70, 60, 26, 255 };

	BPoint outline[5];
	outline[0] = _Scaled(1, 1);
	outline[1] = _Scaled(14, 1);
	outline[2] = _Scaled(14, 10);
	outline[3] = _Scaled(10, 14);
	outline[4] = _Scaled(1, 14);

	SetHighColor(sheet);
	FillPolygon(outline, 5);
	SetHighColor(header);
	FillRect(_Scaled(2, 2, 13, 4));

	BPoint flap[3];
	flap[0] = _Scaled(10, 14);
	flap[1] = _Scaled(14, 10);
	flap[2] = _Scaled(10, 10);
	SetHighColor(fold);
	FillPolygon(flap, 3);

	SetHighColor(edge);
	StrokePolygon(outline, 5);
	StrokeLine(flap[0], flap[2]);
	StrokeLine(flap[2], flap[1]);

	SetHighColor(ink);
	FillRect(_Scaled(4, 8, 9, 9));
	FillRect(_Scaled(6, 6, 7, 11));
}


void
TrayView::MouseDown(BPoint where)
{
	int32 buttons = B_PRIMARY_MOUSE_BUTTON;
	if (Window() != NULL && Window()->CurrentMessage() != NULL)
		Window()->CurrentMessage()->FindInt32("buttons", &buttons);

	if ((buttons & B_SECONDARY_MOUSE_BUTTON) != 0
		|| (modifiers() & B_CONTROL_KEY) != 0) {
		_ShowMenu(where);
		return;
	}

	ask_rmemo(kMsgNewNote, "--new");
}


void
TrayView::_ShowMenu(BPoint where)
{
	BPopUpMenu* menu = new BPopUpMenu("rmemo", false, false);
	menu->AddItem(new BMenuItem(T(kStrNewNote), new BMessage(kMsgTrayNew)));
	menu->AddItem(new BMenuItem(T(kStrSearchMenu),
		new BMessage(kMsgTraySearch)));
	menu->AddSeparatorItem();
	menu->AddItem(new BMenuItem(T(kStrRemoveFromDeskbar),
		new BMessage(kMsgTrayRemove)));
	menu->SetTargetForItems(this);
	menu->SetAsyncAutoDestruct(true);

	ConvertToScreen(&where);
	BRect clickToOpen(where.x - 4, where.y - 4, where.x + 4, where.y + 4);
	menu->Go(where, true, true, clickToOpen, true);
}


void
TrayView::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case kMsgTrayNew:
			ask_rmemo(kMsgNewNote, "--new");
			break;

		case kMsgTraySearch:
			ask_rmemo(kMsgOpenSearch, "--search");
			break;

		case kMsgTrayRemove:
		{
			set_tray_wanted(false);
			// Deskbar removes the item - and with it this view - after this
			// message has been handled.
			BDeskbar deskbar;
			deskbar.RemoveItem(kTrayName);
			break;
		}

		default:
			BView::MessageReceived(message);
			break;
	}
}


// #pragma mark - Deskbar add-on entry point


extern "C" _EXPORT BView*
instantiate_deskbar_item(float maxWidth, float maxHeight)
{
	float size = maxHeight - 1;
	if (size < 15)
		size = 15;
	if (maxWidth > 0 && size > maxWidth - 1)
		size = maxWidth - 1;
	return new TrayView(BRect(0, 0, size, size));
}


// #pragma mark - the program


enum tray_mode {
	kModeAdd = 0,
	kModeRemove,
	kModeLogin,
	kModeUnload
};


class TrayApp : public BApplication {
public:
	TrayApp(tray_mode mode)
		:
		BApplication(kTraySignature),
		fMode(mode),
		fStatus(0)
	{
	}

	virtual void ReadyToRun()
	{
		BDeskbar deskbar;

		if (fMode == kModeRemove || fMode == kModeUnload) {
			if (fMode == kModeRemove)
				set_tray_wanted(false);
			if (deskbar.HasItem(kTrayName))
				deskbar.RemoveItem(kTrayName);
			Quit();
			return;
		}

		if (fMode == kModeLogin) {
			if (!tray_wanted()) {
				Quit();
				return;
			}
			// Deskbar starts with the desktop; give it a little time.
			for (int i = 0; i < 60 && !deskbar.IsRunning(); i++)
				snooze(500000);
			if (deskbar.HasItem(kTrayName)) {
				// Deskbar restored it itself.
				Quit();
				return;
			}
		} else {
			set_tray_wanted(true);
			// Load the current copy of the add-on.
			if (deskbar.HasItem(kTrayName))
				deskbar.RemoveItem(kTrayName);
		}

		app_info info;
		if (GetAppInfo(&info) == B_OK) {
			int32 id;
			if (deskbar.AddItem(&info.ref, &id) != B_OK) {
				fprintf(stderr, "could not add the item to the Deskbar\n");
				fStatus = 1;
			}
		}
		Quit();
	}

	int Status() const { return fStatus; }

private:
	tray_mode	fMode;
	int			fStatus;
};


int
main(int argc, char** argv)
{
	tray_mode mode = kModeAdd;
	for (int i = 1; i < argc; i++) {
		if (strcmp(argv[i], "--remove") == 0)
			mode = kModeRemove;
		else if (strcmp(argv[i], "--login") == 0)
			mode = kModeLogin;
		else if (strcmp(argv[i], "--unload") == 0)
			mode = kModeUnload;
		else {
			fprintf(stderr, "usage: %s [--remove | --login | --unload]\n",
				argv[0]);
			return 2;
		}
	}

	TrayApp app(mode);
	app.Run();
	return app.Status();
}
