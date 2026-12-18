/*
 * R Memo -- notes that sit on the desktop and look like notes.
 *
 * Each note is a borderless window that draws itself: a coloured sheet with a
 * header strip and a folded bottom-right corner. The header is the drag
 * handle and the fold is the resize grip, so nothing here relies on the
 * window decorator -- which is the point, a note with a title bar reads as a
 * dialog, not as a note.
 *
 * Closing the last note quits the application, and a launch with nothing
 * saved opens one empty note, so there is never a running instance with no
 * visible window and never a visible window with no way back.
 *
 * Alt-F opens a search over every note, filtered as it is typed (case
 * insensitive in any script); Return brings the chosen note to the front
 * with the match selected and Alt-G goes on to the next one. The Deskbar
 * item (RMemoTray.cpp, a program of its own) asks for new notes with
 * "--new" or a message; this application is single launch, so that never
 * makes a second copy.
 *
 * Distributed under the terms of the MIT License.
 */

#include <Alert.h>
#include <Application.h>
#include <Deskbar.h>
#include <Directory.h>
#include <Entry.h>
#include <File.h>
#include <FindDirectory.h>
#include <Font.h>
#include <LayoutBuilder.h>
#include <List.h>
#include <ListItem.h>
#include <ListView.h>
#include <MenuItem.h>
#include <Message.h>
#include <Messenger.h>
#include <Path.h>
#include <PopUpMenu.h>
#include <Roster.h>
#include <Screen.h>
#include <ScrollView.h>
#include <String.h>
#include <StringView.h>
#include <TextControl.h>
#include <TextView.h>
#include <UnicodeChar.h>
#include <View.h>
#include <Window.h>

#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "RMemoCommon.h"


static const uint32 kMsgSetColor	= 'stcl';
static const uint32 kMsgNoteClosed	= 'nclo';
static const uint32 kMsgToggleTray	= 'tgtr';
static const uint32 kMsgSnapshot	= 'snap';
static const uint32 kMsgShowNote	= 'shnt';
static const uint32 kMsgFindInNote	= 'fdnt';
static const uint32 kMsgFindNext	= 'fdnx';
static const uint32 kMsgQueryChanged = 'qchg';
static const uint32 kMsgResultInvoked = 'rinv';
static const uint32 kMsgPresent		= 'prsn';

static const float kHeaderHeight	= 24.0f;
static const float kFoldSize		= 16.0f;
static const float kPadding			= 8.0f;
static const float kButtonSize		= 14.0f;

static const float kMinWidth		= 140.0f;
static const float kMinHeight		= 100.0f;
static const float kDefaultWidth	= 240.0f;
static const float kDefaultHeight	= 200.0f;

// Each new note lands down-right of the previous one so a fresh one is never
// hidden exactly behind the note it was created from.
static const float kCascadeStep		= 26.0f;


// Set once the application itself is going away. Closing a note throws it
// away and is worth confirming; quitting the application saves the notes and
// is not, so without this flag a shutdown asked about every note on screen.
static bool sQuitting = false;

static const char* const* sStrings = kStringsEn;

static inline const char*
T(string_id id)
{
	return sStrings[id];
}


// #pragma mark - colours


struct note_color {
	rgb_color	sheet;
	string_id	name;
};

static const note_color kNoteColors[] = {
	{ { 254, 243, 166, 255 }, kStrYellow },
	{ { 255, 202, 212, 255 }, kStrPink },
	{ { 201, 240, 205, 255 }, kStrGreen },
	{ { 199, 226, 255, 255 }, kStrBlue },
	{ { 255, 216, 168, 255 }, kStrOrange },
	{ { 226, 210, 255, 255 }, kStrPurple },
	{ { 246, 246, 244, 255 }, kStrWhite }
};

static const int32 kNoteColorCount
	= sizeof(kNoteColors) / sizeof(kNoteColors[0]);


// Shades a colour towards black (factor < 1) or white (factor > 1). The
// header strip, the border and the fold are all derived from the sheet colour
// this way, so adding a colour to the table above needs nothing else.
static rgb_color
shade(rgb_color base, float factor)
{
	rgb_color result = base;
	float channel[3] = { (float)base.red, (float)base.green, (float)base.blue };

	for (int32 i = 0; i < 3; i++) {
		float value = factor <= 1.0f
			? channel[i] * factor
			: 255.0f - (255.0f - channel[i]) / factor;
		if (value < 0)
			value = 0;
		if (value > 255)
			value = 255;
		channel[i] = value;
	}

	result.red = (uint8)channel[0];
	result.green = (uint8)channel[1];
	result.blue = (uint8)channel[2];
	return result;
}


// #pragma mark - search


// Reads the character at offset and moves offset past it. Text that is not
// valid UTF-8 is taken a byte at a time, so a damaged note can still be
// searched and the offsets always stay inside the text.
static uint32
next_char(const char* text, int32 length, int32& offset)
{
	const uint8* p = (const uint8*)text + offset;
	uint8 lead = p[0];
	int32 count = 1;
	uint32 c = lead;

	if (lead >= 0xF0 && lead < 0xF8) {
		count = 4;
		c = lead & 0x07;
	} else if (lead >= 0xE0) {
		count = 3;
		c = lead & 0x0F;
	} else if (lead >= 0xC0) {
		count = 2;
		c = lead & 0x1F;
	}

	if (count > 1) {
		if (offset + count > length)
			count = 1;
		for (int32 i = 1; i < count; i++) {
			if ((p[i] & 0xC0) != 0x80) {
				count = 1;
				break;
			}
			c = (c << 6) | (p[i] & 0x3F);
		}
		if (count == 1)
			c = lead;
	}

	offset += count;
	return c;
}


// Case folding for the search: per character, through the Unicode tables, so
// "É" finds "é" and "Ж" finds "ж" as well as "A" finds "a". Scripts without
// case (Hangul, kana, Han) come back unchanged.
static uint32
fold_char(uint32 c)
{
	if (c < 0x80)
		return (uint32)tolower((int)c);
	return BUnicodeChar::ToLower(c);
}


// A search string as folded characters, made once per search instead of once
// per comparison.
class FoldedQuery {
public:
	FoldedQuery(const char* query)
		:
		fChars(NULL),
		fCount(0)
	{
		int32 length = query != NULL ? strlen(query) : 0;
		if (length == 0)
			return;
		fChars = (uint32*)malloc(sizeof(uint32) * length);
		if (fChars == NULL)
			return;
		int32 offset = 0;
		while (offset < length)
			fChars[fCount++] = fold_char(next_char(query, length, offset));
	}

	~FoldedQuery()
	{
		free(fChars);
	}

	bool IsEmpty() const { return fCount == 0; }

	// Finds the query in text at or after the byte offset from (which must
	// be at a character boundary) and gives the match as byte offsets, the
	// unit BTextView selects in.
	bool Find(const char* text, int32 length, int32 from, int32* start,
		int32* end) const
	{
		if (fCount == 0 || text == NULL)
			return false;

		int32 position = from;
		while (position < length) {
			int32 offset = position;
			int32 matched = 0;
			while (matched < fCount && offset < length) {
				if (fold_char(next_char(text, length, offset))
						!= fChars[matched])
					break;
				matched++;
			}
			if (matched == fCount) {
				*start = position;
				*end = offset;
				return true;
			}
			next_char(text, length, position);
		}
		return false;
	}

private:
	uint32*		fChars;
	int32		fCount;
};


// #pragma mark - NoteView


class NoteView : public BView {
public:
							NoteView(BRect frame, int32 colorIndex);

	virtual	void			AttachedToWindow();
	virtual	void			Draw(BRect updateRect);
	virtual	void			FrameResized(float width, float height);
	virtual	void			MouseDown(BPoint where);
	virtual	void			MouseUp(BPoint where);
	virtual	void			MouseMoved(BPoint where, uint32 code,
								const BMessage* dragMessage);

			void			SetColorIndex(int32 index);
			int32			ColorIndex() const { return fColorIndex; }
			BTextView*		Text() const { return fText; }

private:
			enum drag_mode {
				kNone = 0,
				kMoving,
				kResizing
			};

			BRect			_CloseRect() const;
			BRect			_NewRect() const;
			BRect			_ColorRect() const;
			BRect			_FoldRect() const;
			void			_Layout();
			void			_ApplyColors();
			void			_ShowMenu(BPoint where);

			BTextView*		fText;
			int32			fColorIndex;
			drag_mode		fDragMode;
			BPoint			fDragOffset;
			// The three header buttons are drawn, not real controls, so the
			// tooltip is swapped by hand as the pointer crosses them. Tracked
			// so it is only set when it actually changes -- reassigning it on
			// every mouse move makes it flicker.
			int32			fHoverButton;
};


NoteView::NoteView(BRect frame, int32 colorIndex)
	:
	BView(frame, "note", B_FOLLOW_ALL, B_WILL_DRAW | B_FRAME_EVENTS),
	fText(NULL),
	fColorIndex(colorIndex),
	fDragMode(kNone),
	fHoverButton(-1)
{
	if (fColorIndex < 0 || fColorIndex >= kNoteColorCount)
		fColorIndex = 0;

	BRect textFrame(0, 0, 10, 10);
	fText = new BTextView(textFrame, "text", textFrame, B_FOLLOW_NONE,
		B_WILL_DRAW | B_NAVIGABLE | B_FRAME_EVENTS);
	fText->SetStylable(false);
	fText->SetWordWrap(true);
	AddChild(fText);
}


void
NoteView::AttachedToWindow()
{
	_ApplyColors();
	_Layout();
	fText->MakeFocus(true);
}


void
NoteView::_ApplyColors()
{
	rgb_color sheet = kNoteColors[fColorIndex].sheet;
	rgb_color ink = { 44, 42, 38, 255 };

	SetViewColor(sheet);
	SetLowColor(sheet);

	fText->SetViewColor(sheet);
	fText->SetLowColor(sheet);
	// SetFontAndColor with a NULL font keeps the face and changes only the
	// colour, and it has to be applied to the existing text as well as to
	// what gets typed next.
	fText->SetFontAndColor(be_plain_font, B_FONT_ALL, &ink);

	Invalidate();
	fText->Invalidate();
}


void
NoteView::SetColorIndex(int32 index)
{
	if (index < 0 || index >= kNoteColorCount || index == fColorIndex)
		return;

	fColorIndex = index;
	_ApplyColors();
}


BRect
NoteView::_ColorRect() const
{
	float top = (kHeaderHeight - kButtonSize) / 2;
	return BRect(kPadding, top, kPadding + kButtonSize, top + kButtonSize);
}


BRect
NoteView::_CloseRect() const
{
	float top = (kHeaderHeight - kButtonSize) / 2;
	float right = Bounds().right - kPadding;
	return BRect(right - kButtonSize, top, right, top + kButtonSize);
}


BRect
NoteView::_NewRect() const
{
	BRect close = _CloseRect();
	close.OffsetBy(-(kButtonSize + 8), 0);
	return close;
}


BRect
NoteView::_FoldRect() const
{
	BRect bounds = Bounds();
	return BRect(bounds.right - kFoldSize, bounds.bottom - kFoldSize,
		bounds.right, bounds.bottom);
}


void
NoteView::_Layout()
{
	BRect bounds = Bounds();
	BRect frame(kPadding, kHeaderHeight + 2,
		bounds.right - kPadding, bounds.bottom - kFoldSize + 4);

	if (frame.Width() < 10 || frame.Height() < 10)
		return;

	fText->MoveTo(frame.LeftTop());
	fText->ResizeTo(frame.Width(), frame.Height());
	// The text rect is inset inside the view rect; leaving them equal puts the
	// caret hard against the edge of the sheet.
	BRect textRect(0, 0, frame.Width() - 4, frame.Height());
	fText->SetTextRect(textRect);
}


void
NoteView::FrameResized(float width, float height)
{
	BView::FrameResized(width, height);
	_Layout();
	Invalidate();
}


void
NoteView::Draw(BRect updateRect)
{
	BRect bounds = Bounds();
	rgb_color sheet = kNoteColors[fColorIndex].sheet;
	rgb_color header = shade(sheet, 0.90f);
	rgb_color edge = shade(sheet, 0.72f);
	rgb_color glyph = shade(sheet, 0.42f);

	SetHighColor(sheet);
	FillRect(bounds);

	// Header strip: the drag handle, and the only thing that stands in for a
	// title bar.
	SetHighColor(header);
	FillRect(BRect(bounds.left, bounds.top, bounds.right, kHeaderHeight - 1));
	SetHighColor(edge);
	StrokeLine(BPoint(bounds.left, kHeaderHeight - 1),
		BPoint(bounds.right, kHeaderHeight - 1));

	// Colour swatch.
	BRect colorRect = _ColorRect();
	SetHighColor(sheet);
	FillEllipse(colorRect);
	SetHighColor(edge);
	StrokeEllipse(colorRect);

	SetPenSize(1.6f);
	SetHighColor(glyph);

	// Plus.
	BRect newRect = _NewRect();
	StrokeLine(BPoint(newRect.left + 2, newRect.top + newRect.Height() / 2),
		BPoint(newRect.right - 2, newRect.top + newRect.Height() / 2));
	StrokeLine(BPoint(newRect.left + newRect.Width() / 2, newRect.top + 2),
		BPoint(newRect.left + newRect.Width() / 2, newRect.bottom - 2));

	// Cross.
	BRect closeRect = _CloseRect();
	closeRect.InsetBy(2.5f, 2.5f);
	StrokeLine(closeRect.LeftTop(), closeRect.RightBottom());
	StrokeLine(closeRect.LeftBottom(), closeRect.RightTop());

	SetPenSize(1.0f);

	// Folded corner. It doubles as the resize grip, which is why it is drawn
	// as a lifted flap rather than the usual diagonal hatch: a fold is
	// something you expect to be able to pull.
	BRect fold = _FoldRect();
	BPoint flap[3];
	flap[0] = BPoint(fold.left, fold.bottom);
	flap[1] = BPoint(fold.right, fold.top);
	flap[2] = BPoint(fold.right, fold.bottom);
	SetHighColor(shade(sheet, 0.82f));
	FillPolygon(flap, 3);
	SetHighColor(edge);
	StrokeLine(flap[0], flap[1]);

	// Outline last so it sits over everything.
	SetHighColor(edge);
	StrokeRect(bounds);
}


void
NoteView::MouseDown(BPoint where)
{
	if (_CloseRect().Contains(where)) {
		Window()->PostMessage(B_QUIT_REQUESTED);
		return;
	}

	if (_NewRect().Contains(where)) {
		be_app->PostMessage(kMsgNewNote);
		return;
	}

	if (_ColorRect().Contains(where)) {
		_ShowMenu(where);
		return;
	}

	// A secondary click on the header opens the same menu as the swatch:
	// the header is the only part of a note that is not text.
	int32 buttons = B_PRIMARY_MOUSE_BUTTON;
	if (Window()->CurrentMessage() != NULL)
		Window()->CurrentMessage()->FindInt32("buttons", &buttons);
	if (where.y < kHeaderHeight && (buttons & B_SECONDARY_MOUSE_BUTTON) != 0) {
		_ShowMenu(where);
		return;
	}

	if (_FoldRect().Contains(where)) {
		fDragMode = kResizing;
		SetMouseEventMask(B_POINTER_EVENTS, B_LOCK_WINDOW_FOCUS);
		return;
	}

	if (where.y < kHeaderHeight) {
		fDragMode = kMoving;
		// Remember where inside the window the pointer grabbed it. Moving the
		// window by a frame-to-frame delta drifts, because each move changes
		// what the next local point means; anchoring to a fixed offset does
		// not.
		fDragOffset = ConvertToScreen(where) - Window()->Frame().LeftTop();
		SetMouseEventMask(B_POINTER_EVENTS, B_LOCK_WINDOW_FOCUS);
		return;
	}
}


void
NoteView::MouseUp(BPoint where)
{
	fDragMode = kNone;
}


void
NoteView::MouseMoved(BPoint where, uint32 code, const BMessage* dragMessage)
{
	if (fDragMode == kNone) {
		int32 hover = -1;
		if (_ColorRect().Contains(where))
			hover = kStrColor;
		else if (_NewRect().Contains(where))
			hover = kStrNewNote;
		else if (_CloseRect().Contains(where))
			hover = kStrClose;

		if (hover != fHoverButton) {
			fHoverButton = hover;
			if (hover < 0)
				SetToolTip((const char*)NULL);
			else
				SetToolTip(T((string_id)hover));
		}
		return;
	}

	BPoint screen = ConvertToScreen(where);

	if (fDragMode == kMoving) {
		Window()->MoveTo(screen - fDragOffset);
		return;
	}

	BRect frame = Window()->Frame();
	float width = screen.x - frame.left;
	float height = screen.y - frame.top;

	if (width < kMinWidth)
		width = kMinWidth;
	if (height < kMinHeight)
		height = kMinHeight;

	Window()->ResizeTo(width, height);
}


void
NoteView::_ShowMenu(BPoint where)
{
	// The swatch's menu: the colours, then what concerns all notes.
	BPopUpMenu* menu = new BPopUpMenu("colors", false, false);

	for (int32 i = 0; i < kNoteColorCount; i++) {
		BMessage* message = new BMessage(kMsgSetColor);
		message->AddInt32("index", i);
		BMenuItem* item = new BMenuItem(T(kNoteColors[i].name), message);
		item->SetMarked(i == fColorIndex);
		menu->AddItem(item);
	}

	menu->AddSeparatorItem();
	menu->AddItem(new BMenuItem(T(kStrSearchMenu), new BMessage(kMsgOpenSearch),
		'F'));
	BMenuItem* tray = new BMenuItem(T(kStrShowInDeskbar),
		new BMessage(kMsgToggleTray));
	tray->SetMarked(BDeskbar().HasItem(kTrayName));
	menu->AddItem(tray);

	BPoint screen = ConvertToScreen(where);
	BMenuItem* chosen = menu->Go(screen, false, true);
	if (chosen != NULL && chosen->Message() != NULL) {
		BMessage* message = chosen->Message();
		int32 index = 0;
		switch (message->what) {
			case kMsgSetColor:
				if (message->FindInt32("index", &index) == B_OK)
					SetColorIndex(index);
				break;
			case kMsgOpenSearch:
				// Through the window, which adds the selected text as the
				// search string, as Alt-F does.
				Window()->PostMessage(kMsgOpenSearch);
				break;
			case kMsgToggleTray:
				be_app->PostMessage(kMsgToggleTray);
				break;
		}
	}

	delete menu;
}


// #pragma mark - NoteWindow


class NoteWindow : public BWindow {
public:
							NoteWindow(BRect frame, int32 colorIndex,
								const char* text);

	virtual	bool			QuitRequested();
	virtual	void			MessageReceived(BMessage* message);

			void			Store(BMessage* into) const;

private:
			bool			_Find(bool fromSelection);

			NoteView*		fNote;
			// The last search shown in this note, for Alt-G.
			BString			fQuery;
};


NoteWindow::NoteWindow(BRect frame, int32 colorIndex, const char* text)
	:
	// No border: the whole point is that a note should not look like a
	// dialog. Everything a decorator would provide -- dragging, resizing,
	// closing -- is drawn and handled by NoteView instead.
	BWindow(frame, "R Memo", B_NO_BORDER_WINDOW_LOOK,
		B_NORMAL_WINDOW_FEEL, B_NOT_ZOOMABLE | B_NOT_MINIMIZABLE),
	fNote(NULL)
{
	fNote = new NoteView(Bounds(), colorIndex);
	AddChild(fNote);

	if (text != NULL && text[0] != '\0')
		fNote->Text()->SetText(text);

	AddShortcut('F', B_COMMAND_KEY, new BMessage(kMsgOpenSearch));
	AddShortcut('G', B_COMMAND_KEY, new BMessage(kMsgFindNext));
}


void
NoteWindow::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case kMsgOpenSearch:
		{
			// Selected text becomes the search string, so "find more of
			// this" is a selection and Alt-F.
			BMessage search(kMsgOpenSearch);
			int32 start = 0;
			int32 end = 0;
			fNote->Text()->GetSelection(&start, &end);
			if (end > start && end - start < 256) {
				char* selected = (char*)malloc(end - start + 1);
				if (selected != NULL) {
					fNote->Text()->GetText(start, end - start, selected);
					if (strchr(selected, '\n') == NULL)
						search.AddString("query", selected);
					free(selected);
				}
			}
			be_app->PostMessage(&search);
			break;
		}

		case kMsgFindInNote:
		{
			const char* query = NULL;
			if (message->FindString("query", &query) == B_OK)
				fQuery = query;
			Activate();
			_Find(false);
			break;
		}

		case kMsgFindNext:
			if (fQuery.Length() == 0)
				PostMessage(kMsgOpenSearch);
			else
				_Find(true);
			break;

		default:
			BWindow::MessageReceived(message);
			break;
	}
}


// Selects the next match of fQuery, from the start of the note or after the
// current selection, wrapping round at the end.
bool
NoteWindow::_Find(bool fromSelection)
{
	BTextView* text = fNote->Text();
	text->MakeFocus(true);

	FoldedQuery query(fQuery.String());
	if (query.IsEmpty())
		return false;

	int32 from = 0;
	if (fromSelection) {
		int32 selectionStart = 0;
		text->GetSelection(&selectionStart, &from);
	}

	int32 start = 0;
	int32 end = 0;
	int32 length = text->TextLength();
	if (!query.Find(text->Text(), length, from, &start, &end)
		&& (from == 0
			|| !query.Find(text->Text(), length, 0, &start, &end)))
		return false;

	text->Select(start, end);
	text->ScrollToSelection();
	return true;
}


bool
NoteWindow::QuitRequested()
{
	// Closing a note throws it away, so an accidental click on a note with
	// something written on it should not be silently destructive.
	const char* text = fNote->Text()->Text();
	if (!sQuitting && text != NULL && text[0] != '\0') {
		BAlert* alert = new BAlert(T(kStrDiscardTitle), T(kStrDiscardText),
			T(kStrKeep), T(kStrDiscard), NULL, B_WIDTH_AS_USUAL,
			B_WARNING_ALERT);
		alert->SetShortcut(0, B_ESCAPE);
		if (alert->Go() == 0)
			return false;
	}

	if (!sQuitting) {
		// Tell the application this note is gone; it quits when the last one
		// is. During shutdown the list is needed intact for saving, so it is
		// left alone.
		BMessage notice(kMsgNoteClosed);
		notice.AddPointer("note", this);
		be_app->PostMessage(&notice);
	}

	return true;
}


void
NoteWindow::Store(BMessage* into) const
{
	BMessage note;
	note.AddRect("frame", Frame());
	note.AddInt32("color", fNote->ColorIndex());
	note.AddString("text", fNote->Text()->Text());
	into->AddMessage("note", &note);
}


// #pragma mark - ResultItem


// One note in the search window: its first line, and under it the line the
// match is on (or the second line when nothing is searched for), next to a
// dot of the note's colour so it can be told apart from its neighbours.
class ResultItem : public BListItem {
public:
							ResultItem(void* note, int32 colorIndex,
								const char* title, const char* detail);

	virtual	void			DrawItem(BView* owner, BRect frame,
								bool complete);
	virtual	void			Update(BView* owner, const BFont* font);

			void*			Note() const { return fNote; }

private:
			void*			fNote;
			int32			fColorIndex;
			BString			fTitle;
			BString			fDetail;
			float			fLineHeight;
			float			fAscent;
};


ResultItem::ResultItem(void* note, int32 colorIndex, const char* title,
	const char* detail)
	:
	fNote(note),
	fColorIndex(colorIndex),
	fTitle(title),
	fDetail(detail),
	fLineHeight(14),
	fAscent(11)
{
	if (fColorIndex < 0 || fColorIndex >= kNoteColorCount)
		fColorIndex = 0;
}


void
ResultItem::Update(BView* owner, const BFont* font)
{
	BListItem::Update(owner, font);

	font_height height;
	font->GetHeight(&height);
	fAscent = height.ascent;
	fLineHeight = ceilf(height.ascent + height.descent + height.leading);
	SetHeight(fLineHeight * 2 + 8);
}


void
ResultItem::DrawItem(BView* owner, BRect frame, bool complete)
{
	rgb_color background = ui_color(IsSelected()
		? B_LIST_SELECTED_BACKGROUND_COLOR : B_LIST_BACKGROUND_COLOR);
	rgb_color textColor = ui_color(IsSelected()
		? B_LIST_SELECTED_ITEM_TEXT_COLOR : B_LIST_ITEM_TEXT_COLOR);

	owner->SetHighColor(background);
	owner->FillRect(frame);
	owner->SetLowColor(background);

	float dot = fLineHeight - 4;
	BRect swatch(frame.left + 6, frame.top + 5, frame.left + 6 + dot,
		frame.top + 5 + dot);
	rgb_color sheet = kNoteColors[fColorIndex].sheet;
	owner->SetHighColor(sheet);
	owner->FillEllipse(swatch);
	owner->SetHighColor(shade(sheet, 0.72f));
	owner->StrokeEllipse(swatch);

	float left = swatch.right + 8;
	float width = frame.right - left - 4;

	BFont font;
	owner->GetFont(&font);

	BFont bold(font);
	bold.SetFace(B_BOLD_FACE);
	BString title(fTitle);
	bold.TruncateString(&title, B_TRUNCATE_END, width);
	owner->SetFont(&bold);
	owner->SetHighColor(textColor);
	owner->DrawString(title.String(),
		BPoint(left, frame.top + 4 + fAscent));

	BString detail(fDetail);
	font.TruncateString(&detail, B_TRUNCATE_END, width);
	owner->SetFont(&font);
	owner->SetHighColor(tint_color(textColor,
		IsSelected() ? B_NO_TINT : B_LIGHTEN_1_TINT));
	owner->DrawString(detail.String(),
		BPoint(left, frame.top + 4 + fLineHeight + fAscent));
}


// #pragma mark - SearchWindow


// Searches every open note as the search string is typed. Return (or a
// double click) brings the chosen note to the front with the match
// selected; Alt-G in that note goes on to the next match.
class SearchWindow : public BWindow {
public:
							SearchWindow();
	virtual					~SearchWindow();

	virtual	void			MessageReceived(BMessage* message);
	virtual	void			DispatchMessage(BMessage* message,
								BHandler* handler);
	virtual	void			WindowActivated(bool active);
	virtual	bool			QuitRequested();

private:
			void			_SetQuery(const char* query);
			void			_Update();
			void			_Invoke(int32 index);
			void			_Clear();

			BTextControl*	fField;
			BListView*		fList;
			BStringView*	fStatus;
};


SearchWindow::SearchWindow()
	:
	BWindow(BRect(0, 0, 359, 339), T(kStrSearchTitle), B_TITLED_WINDOW,
		B_NOT_ZOOMABLE | B_AUTO_UPDATE_SIZE_LIMITS | B_ASYNCHRONOUS_CONTROLS
			| B_CLOSE_ON_ESCAPE)
{
	fField = new BTextControl("query", T(kStrFind), "", NULL);
	fField->SetModificationMessage(new BMessage(kMsgQueryChanged));

	fList = new BListView("results", B_SINGLE_SELECTION_LIST);
	fList->SetInvocationMessage(new BMessage(kMsgResultInvoked));
	BScrollView* scroll = new BScrollView("scroll", fList, 0, false, true);
	// A list view asks for almost no room of its own; without this the
	// window opens as narrow as the search field's label.
	float fontSize = be_plain_font->Size();
	scroll->SetExplicitMinSize(BSize(fontSize * 26, fontSize * 20));

	fStatus = new BStringView("status", "");

	BLayoutBuilder::Group<>(this, B_VERTICAL, B_USE_SMALL_SPACING)
		.SetInsets(B_USE_WINDOW_SPACING)
		.Add(fField)
		.Add(scroll, 1.0f)
		.Add(fStatus);

	CenterOnScreen();
	fField->MakeFocus(true);
}


SearchWindow::~SearchWindow()
{
	_Clear();
}


void
SearchWindow::_SetQuery(const char* query)
{
	fField->SetText(query != NULL ? query : "");
	fField->TextView()->SelectAll();
	fField->MakeFocus(true);
	_Update();
}


void
SearchWindow::_Clear()
{
	for (int32 i = fList->CountItems() - 1; i >= 0; i--)
		delete fList->RemoveItem(i);
}


// The line of text that holds offset, as a string, starting at most a few
// characters before offset so the match stays in view once truncated.
static BString
line_around(const char* text, int32 length, int32 offset)
{
	int32 lineStart = offset;
	while (lineStart > 0 && text[lineStart - 1] != '\n')
		lineStart--;
	int32 lineEnd = offset;
	while (lineEnd < length && text[lineEnd] != '\n')
		lineEnd++;

	BString line;
	int32 from = lineStart;
	if (offset - lineStart > 24) {
		// Back up 16 bytes, then forward to the start of a character.
		from = offset - 16;
		while (from < offset && ((uint8)text[from] & 0xC0) == 0x80)
			from++;
		line = "\xE2\x80\xA6";
	}
	line.Append(text + from, lineEnd - from);
	line.ReplaceAll('\t', ' ');
	return line;
}


void
SearchWindow::_Update()
{
	FoldedQuery query(fField->Text());

	// The notes live in windows of their own; the application reads them
	// under each window's lock and sends their text back.
	BMessage request(kMsgSnapshot);
	BMessage snapshot;
	BMessenger(be_app).SendMessage(&request, &snapshot,
		B_INFINITE_TIMEOUT, 2000000);

	_Clear();

	void* note = NULL;
	for (int32 i = 0; snapshot.FindPointer("note", i, &note) == B_OK; i++) {
		const char* text = NULL;
		int32 colorIndex = 0;
		if (snapshot.FindString("text", i, &text) != B_OK)
			text = "";
		snapshot.FindInt32("color", i, &colorIndex);
		int32 length = strlen(text);

		int32 start = 0;
		int32 end = 0;
		if (!query.IsEmpty()
			&& !query.Find(text, length, 0, &start, &end))
			continue;

		// The title is the first line that is not blank.
		int32 titleStart = 0;
		while (titleStart < length
			&& (text[titleStart] == '\n' || text[titleStart] == ' '
				|| text[titleStart] == '\t'))
			titleStart++;
		int32 titleEnd = titleStart;
		while (titleEnd < length && text[titleEnd] != '\n')
			titleEnd++;

		BString title;
		if (titleEnd > titleStart)
			title.SetTo(text + titleStart, titleEnd - titleStart);
		else
			title = T(kStrEmptyNote);

		BString detail;
		if (!query.IsEmpty() && (start < titleStart || start >= titleEnd))
			detail = line_around(text, length, start);
		else if (titleEnd < length)
			detail = line_around(text, length, titleEnd + 1);

		fList->AddItem(new ResultItem(note, colorIndex, title.String(),
			detail.String()));
	}

	int32 count = fList->CountItems();
	if (count == 0)
		fStatus->SetText(T(kStrNoMatches));
	else {
		char status[128];
		snprintf(status, sizeof(status), T(kStrFound), (int)count);
		fStatus->SetText(status);
		fList->Select(0);
	}
}


void
SearchWindow::_Invoke(int32 index)
{
	ResultItem* item = dynamic_cast<ResultItem*>(fList->ItemAt(index));
	if (item == NULL)
		return;

	BMessage show(kMsgShowNote);
	show.AddPointer("note", item->Note());
	show.AddString("query", fField->Text());
	be_app->PostMessage(&show);
}


void
SearchWindow::DispatchMessage(BMessage* message, BHandler* handler)
{
	// The arrow keys and Return in the search field work the list, so the
	// hands never have to leave the keyboard.
	if (message->what == B_KEY_DOWN && handler == fField->TextView()) {
		const char* bytes = NULL;
		if (message->FindString("bytes", &bytes) == B_OK && bytes != NULL
			&& bytes[1] == '\0') {
			int32 selected = fList->CurrentSelection();
			int32 count = fList->CountItems();
			switch (bytes[0]) {
				case B_UP_ARROW:
					if (selected > 0) {
						fList->Select(selected - 1);
						fList->ScrollToSelection();
					}
					return;
				case B_DOWN_ARROW:
					if (selected + 1 < count) {
						fList->Select(selected + 1);
						fList->ScrollToSelection();
					}
					return;
				case B_ENTER:
					_Invoke(selected >= 0 ? selected : 0);
					return;
			}
		}
	}

	BWindow::DispatchMessage(message, handler);
}


void
SearchWindow::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case kMsgQueryChanged:
			_Update();
			break;

		case kMsgPresent:
		{
			// Sent by the application, which never locks this window: the
			// search asks the application for the notes and waits for the
			// answer, so a lock held the other way round would stall both.
			const char* query = NULL;
			if (message->FindString("query", &query) == B_OK)
				_SetQuery(query);
			if (IsHidden())
				Show();
			Activate();
			fField->MakeFocus(true);
			break;
		}

		case kMsgResultInvoked:
		{
			int32 index = -1;
			if (message->FindInt32("index", &index) == B_OK)
				_Invoke(index);
			break;
		}

		default:
			BWindow::MessageReceived(message);
			break;
	}
}


void
SearchWindow::WindowActivated(bool active)
{
	BWindow::WindowActivated(active);
	// Notes may have been written, coloured or thrown away meanwhile.
	if (active)
		_Update();
}


bool
SearchWindow::QuitRequested()
{
	// Closing only hides it: it is not a note, and the application must not
	// count it as one or end with it.
	if (sQuitting)
		return true;
	if (!IsHidden())
		Hide();
	return false;
}


// #pragma mark - NoteApp


class NoteApp : public BApplication {
public:
							NoteApp();

	virtual	void			ArgvReceived(int32 argc, char** argv);
	virtual	void			ReadyToRun();
	virtual	void			MessageReceived(BMessage* message);
	virtual	bool			QuitRequested();

private:
			void			_NewNote();
			NoteWindow*		_AddNote(BRect frame, int32 colorIndex,
								const char* text);
			void			_NoteClosed(NoteWindow* note);
			void			_ShowSearch(const char* query);
			void			_Snapshot(BMessage* reply);
			void			_ShowNote(BMessage* message);
			void			_ToggleTray();
			status_t		_SettingsPath(BPath& path, bool create) const;
			void			_Load();
			void			_Save();

			BList			fNotes;
			BPoint			fNextPosition;
			SearchWindow*	fSearch;
			// Command line requests that arrive before the notes are loaded
			// (a launch with arguments), carried out in ReadyToRun().
			bool			fReady;
			bool			fPendingNew;
			bool			fPendingSearch;
			BString			fPendingQuery;
};


NoteApp::NoteApp()
	:
	BApplication(kAppSignature),
	fNextPosition(120, 120),
	fSearch(NULL),
	fReady(false),
	fPendingNew(false),
	fPendingSearch(false)
{
}


// "R Memo --new" opens a new note and "R Memo --search [text]" the search
// window; the Deskbar item uses the first. The application is single launch,
// so on a running copy the roster hands these to it instead of starting a
// second one.
void
NoteApp::ArgvReceived(int32 argc, char** argv)
{
	for (int32 i = 1; i < argc; i++) {
		if (strcmp(argv[i], "--new") == 0) {
			if (fReady)
				_NewNote();
			else
				fPendingNew = true;
		} else if (strcmp(argv[i], "--search") == 0) {
			const char* query = "";
			if (i + 1 < argc && strncmp(argv[i + 1], "--", 2) != 0)
				query = argv[++i];
			if (fReady)
				_ShowSearch(query);
			else {
				fPendingSearch = true;
				fPendingQuery = query;
			}
		}
	}
}


void
NoteApp::ReadyToRun()
{
	_Load();

	// A running application with no window would have no way to reach it, so
	// an empty set always becomes one empty note. Asked for a new note at
	// launch, that one note is it: an empty set must not give two.
	if (fNotes.CountItems() == 0 || fPendingNew)
		_NewNote();

	fReady = true;
	if (fPendingSearch)
		_ShowSearch(fPendingQuery.String());
}


void
NoteApp::_NewNote()
{
	BScreen screen;
	BRect screenFrame = screen.Frame();

	BRect frame(fNextPosition.x, fNextPosition.y,
		fNextPosition.x + kDefaultWidth, fNextPosition.y + kDefaultHeight);

	// Walk back to the top-left once the cascade would put a note off screen,
	// rather than opening it somewhere the user cannot reach.
	if (frame.right > screenFrame.right || frame.bottom > screenFrame.bottom) {
		fNextPosition.Set(120, 120);
		frame.OffsetTo(fNextPosition);
	}

	fNextPosition += BPoint(kCascadeStep, kCascadeStep);

	int32 colorIndex = 0;
	if (fNotes.CountItems() > 0) {
		NoteWindow* last = (NoteWindow*)fNotes.ItemAt(fNotes.CountItems() - 1);
		BMessage stored;
		last->Store(&stored);
		BMessage note;
		if (stored.FindMessage("note", &note) == B_OK)
			note.FindInt32("color", &colorIndex);
	}

	NoteWindow* window = _AddNote(frame, colorIndex, NULL);
	// Asked for from the Deskbar, R Memo is usually not the active
	// application; the new note has to come to the front to be typed in.
	window->Activate();
}


NoteWindow*
NoteApp::_AddNote(BRect frame, int32 colorIndex, const char* text)
{
	NoteWindow* window = new NoteWindow(frame, colorIndex, text);
	fNotes.AddItem(window);
	window->Show();
	return window;
}


void
NoteApp::_ShowSearch(const char* query)
{
	if (fSearch == NULL) {
		fSearch = new SearchWindow();
		fSearch->Show();
	}

	BMessage present(kMsgPresent);
	if (query != NULL)
		present.AddString("query", query);
	fSearch->PostMessage(&present);
}


void
NoteApp::_Snapshot(BMessage* reply)
{
	for (int32 i = 0; i < fNotes.CountItems(); i++) {
		NoteWindow* window = (NoteWindow*)fNotes.ItemAt(i);
		// A note busy with a menu or the discard alert holds its lock for as
		// long as that is open; it is left out rather than waited for.
		if (window->LockWithTimeout(200000) != B_OK)
			continue;
		BMessage stored;
		window->Store(&stored);
		window->Unlock();

		BMessage note;
		if (stored.FindMessage("note", &note) != B_OK)
			continue;
		const char* text = "";
		int32 colorIndex = 0;
		note.FindString("text", &text);
		note.FindInt32("color", &colorIndex);
		reply->AddPointer("note", window);
		reply->AddString("text", text);
		reply->AddInt32("color", colorIndex);
	}
}


void
NoteApp::_ShowNote(BMessage* message)
{
	void* pointer = NULL;
	if (message->FindPointer("note", &pointer) != B_OK)
		return;
	// The search window's list can be older than the note: only a note
	// that is still open is told anything.
	if (!fNotes.HasItem(pointer))
		return;

	BMessage find(kMsgFindInNote);
	const char* query = NULL;
	if (message->FindString("query", &query) == B_OK)
		find.AddString("query", query);
	((NoteWindow*)pointer)->PostMessage(&find);
}


// Shows or hides the Deskbar item. That is RMemoTray's job, which also
// remembers the choice; it lies next to this executable.
void
NoteApp::_ToggleTray()
{
	bool shown = BDeskbar().HasItem(kTrayName);

	app_info info;
	BEntry self;
	BEntry folder;
	BPath path;
	entry_ref ref;
	status_t status = GetAppInfo(&info);
	if (status == B_OK)
		status = self.SetTo(&info.ref);
	if (status == B_OK)
		status = self.GetParent(&folder);
	if (status == B_OK)
		status = folder.GetPath(&path);
	if (status == B_OK)
		status = path.Append(kTrayFileName);
	BEntry tray(path.Path());
	if (status == B_OK && !tray.Exists())
		status = B_ENTRY_NOT_FOUND;
	if (status == B_OK)
		status = tray.GetRef(&ref);
	if (status == B_OK) {
		const char* remove[] = { "--remove", NULL };
		status = be_roster->Launch(&ref, shown ? 1 : 0,
			shown ? remove : NULL);
	}

	if (status != B_OK && status != B_ALREADY_RUNNING) {
		BAlert* alert = new BAlert(T(kStrDiscardTitle), T(kStrTrayMissing),
			T(kStrOK), NULL, NULL, B_WIDTH_AS_USUAL, B_STOP_ALERT);
		alert->Go(NULL);
	}
}


void
NoteApp::_NoteClosed(NoteWindow* note)
{
	fNotes.RemoveItem(note);

	if (fNotes.CountItems() == 0)
		PostMessage(B_QUIT_REQUESTED);
}


void
NoteApp::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case kMsgNewNote:
			_NewNote();
			break;

		case kMsgNoteClosed:
		{
			void* pointer = NULL;
			if (message->FindPointer("note", &pointer) == B_OK)
				_NoteClosed((NoteWindow*)pointer);
			break;
		}

		case kMsgOpenSearch:
		{
			const char* query = NULL;
			message->FindString("query", &query);
			_ShowSearch(query);
			break;
		}

		case kMsgSnapshot:
		{
			BMessage reply(B_REPLY);
			_Snapshot(&reply);
			message->SendReply(&reply);
			break;
		}

		case kMsgShowNote:
			_ShowNote(message);
			break;

		case kMsgToggleTray:
			_ToggleTray();
			break;

		default:
			BApplication::MessageReceived(message);
			break;
	}
}


bool
NoteApp::QuitRequested()
{
	// Runs before the windows are torn down, which is the only point where
	// their contents can still be read.
	_Save();
	sQuitting = true;
	return BApplication::QuitRequested();
}


status_t
NoteApp::_SettingsPath(BPath& path, bool create) const
{
	status_t status = find_directory(B_USER_SETTINGS_DIRECTORY, &path, create);
	if (status != B_OK)
		return status;

	status = path.Append(kSettingsDirName);
	if (status != B_OK)
		return status;

	if (create) {
		status = create_directory(path.Path(), 0755);
		if (status != B_OK)
			return status;
	}

	return path.Append(kSettingsFileName);
}


void
NoteApp::_Load()
{
	BPath path;
	if (_SettingsPath(path, false) != B_OK)
		return;

	BFile file(path.Path(), B_READ_ONLY);
	if (file.InitCheck() != B_OK)
		return;

	BMessage saved;
	if (saved.Unflatten(&file) != B_OK)
		return;

	BMessage note;
	for (int32 i = 0; saved.FindMessage("note", i, &note) == B_OK; i++) {
		BRect frame(120, 120, 120 + kDefaultWidth, 120 + kDefaultHeight);
		int32 colorIndex = 0;
		const char* text = NULL;

		note.FindRect("frame", &frame);
		note.FindInt32("color", &colorIndex);
		note.FindString("text", &text);

		_AddNote(frame, colorIndex, text);
		fNextPosition = frame.LeftTop() + BPoint(kCascadeStep, kCascadeStep);
	}
}


void
NoteApp::_Save()
{
	BPath path;
	if (_SettingsPath(path, true) != B_OK)
		return;

	BMessage saved;
	for (int32 i = 0; i < fNotes.CountItems(); i++) {
		NoteWindow* window = (NoteWindow*)fNotes.ItemAt(i);
		if (window->Lock()) {
			window->Store(&saved);
			window->Unlock();
		}
	}

	BFile file(path.Path(), B_WRITE_ONLY | B_CREATE_FILE | B_ERASE_FILE);
	if (file.InitCheck() != B_OK)
		return;

	saved.Flatten(&file);
}


// #pragma mark -


int
main(void)
{
	sStrings = ChooseLanguage();

	NoteApp app;
	app.Run();
	return 0;
}
