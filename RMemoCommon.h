/*
 * R Memo -- what the application (RMemo.cpp) and its Deskbar item
 * (RMemoTray.cpp) share: signatures, message codes, the settings folder and
 * the strings.
 *
 * The Deskbar item is built with the Deskbar's own compiler, which on a
 * 32-bit x86 hybrid is gcc 2.95, so this header stays C++98 and uses nothing
 * but plain C strings and the Be API.
 *
 * Distributed under the terms of the MIT License.
 */
#ifndef RMEMO_COMMON_H
#define RMEMO_COMMON_H

#include <LocaleRoster.h>
#include <Message.h>

#include <string.h>


static const char* const kAppSignature = "application/x-vnd.RMemo";
static const char* const kTraySignature = "application/x-vnd.RMemo-Tray";
// The tray item's view name, which is also how Deskbar finds it again.
static const char* const kTrayName = "RMemoTray";
// The Deskbar item's executable: installed next to R Memo itself.
static const char* const kTrayFileName = "RMemoTray";

static const char* const kSettingsDirName = "RMemo";
static const char* const kSettingsFileName = "notes";
// "on" or "off": whether the Deskbar item is wanted. Written by RMemoTray.
static const char* const kTraySettingsFileName = "tray";

// Messages R Memo understands from outside (the Deskbar item sends them).
static const uint32 kMsgNewNote		= 'nwnt';
static const uint32 kMsgOpenSearch	= 'srch';


// #pragma mark - strings


enum string_id {
	kStrNewNote = 0, kStrClose, kStrColor,
	kStrDiscardTitle, kStrDiscardText, kStrKeep, kStrDiscard,
	kStrYellow, kStrPink, kStrGreen, kStrBlue, kStrOrange, kStrPurple,
	kStrWhite,
	kStrSearchTitle, kStrSearchMenu, kStrFind, kStrNoMatches, kStrFound,
	kStrEmptyNote, kStrShowInDeskbar, kStrTrayTip, kStrRemoveFromDeskbar,
	kStrTrayMissing, kStrOK,
	kStringCount
};

static const char* const kStringsEn[kStringCount] = {
	"New note", "Close", "Colour",
	"R Memo", "Throw this note away?", "Keep", "Throw away",
	"Yellow", "Pink", "Green", "Blue", "Orange", "Purple", "White",
	"Search notes", "Search notes\xE2\x80\xA6", "Find:", "No matching notes",
	"Notes found: %d", "(empty note)", "Show in Deskbar",
	"R Memo: click for a new note", "Remove from Deskbar",
	"The Deskbar item was not found next to R Memo.", "OK"
};
static const char* const kStringsKo[kStringCount] = {
	"새 메모", "닫기", "색상",
	"R Memo", "이 메모를 버릴까요?", "그대로 두기", "버리기",
	"노랑", "분홍", "초록", "파랑", "주황", "보라", "흰색",
	"메모 검색", "메모 검색\xE2\x80\xA6", "찾기:", "일치하는 메모가 없습니다",
	"찾은 메모: %d개", "(빈 메모)", "Deskbar에 표시",
	"R Memo: 클릭하면 새 메모", "Deskbar에서 제거",
	"R Memo 옆에서 Deskbar 항목을 찾을 수 없습니다.", "확인"
};
static const char* const kStringsJa[kStringCount] = {
	"新しいメモ", "閉じる", "色",
	"R Memo", "このメモを捨てますか？", "残す", "捨てる",
	"黄色", "ピンク", "緑", "青", "オレンジ", "紫", "白",
	"メモを検索", "メモを検索\xE2\x80\xA6", "検索:", "一致するメモはありません",
	"見つかったメモ: %d件", "(空のメモ)", "Deskbarに表示",
	"R Memo: クリックで新しいメモ", "Deskbarから削除",
	"R Memo と同じ場所に Deskbar 項目が見つかりません。", "OK"
};
static const char* const kStringsZhHans[kStringCount] = {
	"新建便签", "关闭", "颜色",
	"R Memo", "要丢弃这张便签吗？", "保留", "丢弃",
	"黄色", "粉色", "绿色", "蓝色", "橙色", "紫色", "白色",
	"搜索便签", "搜索便签\xE2\x80\xA6", "查找：", "没有匹配的便签",
	"找到便签：%d", "（空便签）", "在 Deskbar 中显示",
	"R Memo：点击新建便签", "从 Deskbar 移除",
	"在 R Memo 旁边找不到 Deskbar 项目。", "确定"
};
static const char* const kStringsZhHant[kStringCount] = {
	"新增便條", "關閉", "顏色",
	"R Memo", "要丟棄這張便條嗎？", "保留", "丟棄",
	"黃色", "粉紅色", "綠色", "藍色", "橙色", "紫色", "白色",
	"搜尋便條", "搜尋便條\xE2\x80\xA6", "尋找：", "沒有符合的便條",
	"找到便條：%d", "（空白便條）", "在 Deskbar 中顯示",
	"R Memo：按一下新增便條", "從 Deskbar 移除",
	"在 R Memo 旁邊找不到 Deskbar 項目。", "確定"
};
static const char* const kStringsRu[kStringCount] = {
	"Новая заметка", "Закрыть", "Цвет",
	"R Memo", "Выбросить эту заметку?", "Оставить", "Выбросить",
	"Жёлтый", "Розовый", "Зелёный", "Синий", "Оранжевый", "Фиолетовый",
	"Белый",
	"Поиск заметок", "Поиск заметок\xE2\x80\xA6", "Найти:",
	"Подходящих заметок нет", "Найдено заметок: %d", "(пустая заметка)",
	"Показывать в Deskbar", "R Memo: щёлкните, чтобы создать заметку",
	"Убрать из Deskbar", "Элемент Deskbar не найден рядом с R Memo.", "OK"
};
static const char* const kStringsTr[kStringCount] = {
	"Yeni not", "Kapat", "Renk",
	"R Memo", "Bu not atılsın mı?", "Kalsın", "At",
	"Sarı", "Pembe", "Yeşil", "Mavi", "Turuncu", "Mor", "Beyaz",
	"Notlarda ara", "Notlarda ara\xE2\x80\xA6", "Ara:", "Eşleşen not yok",
	"Bulunan not: %d", "(boş not)", "Deskbar'da göster",
	"R Memo: yeni not için tıklayın", "Deskbar'dan kaldır",
	"Deskbar öğesi R Memo'nun yanında bulunamadı.", "Tamam"
};
static const char* const kStringsId[kStringCount] = {
	"Catatan baru", "Tutup", "Warna",
	"R Memo", "Buang catatan ini?", "Simpan", "Buang",
	"Kuning", "Merah muda", "Hijau", "Biru", "Oranye", "Ungu", "Putih",
	"Cari catatan", "Cari catatan\xE2\x80\xA6", "Cari:",
	"Tidak ada catatan yang cocok", "Catatan ditemukan: %d",
	"(catatan kosong)", "Tampilkan di Deskbar",
	"R Memo: klik untuk catatan baru", "Hapus dari Deskbar",
	"Item Deskbar tidak ditemukan di samping R Memo.", "OK"
};
static const char* const kStringsPl[kStringCount] = {
	"Nowa notatka", "Zamknij", "Kolor",
	"R Memo", "Wyrzucić tę notatkę?", "Zachowaj", "Wyrzuć",
	"Żółty", "Różowy", "Zielony", "Niebieski", "Pomarańczowy", "Fioletowy",
	"Biały",
	"Szukaj w notatkach", "Szukaj w notatkach\xE2\x80\xA6", "Znajdź:",
	"Brak pasujących notatek", "Znalezione notatki: %d", "(pusta notatka)",
	"Pokaż w Deskbarze", "R Memo: kliknij, aby utworzyć notatkę",
	"Usuń z Deskbara", "Nie znaleziono elementu Deskbara obok R Memo.", "OK"
};
static const char* const kStringsHu[kStringCount] = {
	"Új jegyzet", "Bezárás", "Szín",
	"R Memo", "Eldobja ezt a jegyzetet?", "Megtartás", "Eldobás",
	"Sárga", "Rózsaszín", "Zöld", "Kék", "Narancssárga", "Lila", "Fehér",
	"Keresés a jegyzetekben", "Keresés a jegyzetekben\xE2\x80\xA6",
	"Keresés:", "Nincs egyező jegyzet", "Talált jegyzetek: %d",
	"(üres jegyzet)", "Megjelenítés a Deskbarban",
	"R Memo: kattintson új jegyzethez", "Eltávolítás a Deskbarból",
	"A Deskbar-elem nem található az R Memo mellett.", "OK"
};
static const char* const kStringsDe[kStringCount] = {
	"Neue Notiz", "Schließen", "Farbe",
	"R Memo", "Diese Notiz wegwerfen?", "Behalten", "Wegwerfen",
	"Gelb", "Rosa", "Grün", "Blau", "Orange", "Lila", "Weiß",
	"Notizen durchsuchen", "Notizen durchsuchen\xE2\x80\xA6", "Suchen:",
	"Keine passenden Notizen", "Gefundene Notizen: %d", "(leere Notiz)",
	"In der Deskbar anzeigen", "R Memo: Klicken für eine neue Notiz",
	"Aus der Deskbar entfernen",
	"Das Deskbar-Element wurde neben R Memo nicht gefunden.", "OK"
};
static const char* const kStringsFr[kStringCount] = {
	"Nouvelle note", "Fermer", "Couleur",
	"R Memo", "Jeter cette note ?", "Conserver", "Jeter",
	"Jaune", "Rose", "Vert", "Bleu", "Orange", "Violet", "Blanc",
	"Rechercher dans les notes", "Rechercher dans les notes\xE2\x80\xA6",
	"Rechercher :", "Aucune note correspondante", "Notes trouvées : %d",
	"(note vide)", "Afficher dans la Deskbar",
	"R Memo : cliquez pour une nouvelle note", "Retirer de la Deskbar",
	"L'élément de la Deskbar est introuvable à côté de R Memo.", "OK"
};
static const char* const kStringsVi[kStringCount] = {
	"Ghi chú mới", "Đóng", "Màu sắc",
	"R Memo", "Bỏ ghi chú này?", "Giữ lại", "Bỏ",
	"Vàng", "Hồng", "Xanh lá", "Xanh dương", "Cam", "Tím", "Trắng",
	"Tìm ghi chú", "Tìm ghi chú\xE2\x80\xA6", "Tìm:",
	"Không có ghi chú phù hợp", "Số ghi chú tìm thấy: %d",
	"(ghi chú trống)", "Hiện trong Deskbar",
	"R Memo: bấm để tạo ghi chú mới", "Gỡ khỏi Deskbar",
	"Không tìm thấy mục Deskbar bên cạnh R Memo.", "OK"
};
static const char* const kStringsIt[kStringCount] = {
	"Nuova nota", "Chiudi", "Colore",
	"R Memo", "Buttare via questa nota?", "Conserva", "Butta via",
	"Giallo", "Rosa", "Verde", "Blu", "Arancione", "Viola", "Bianco",
	"Cerca nelle note", "Cerca nelle note\xE2\x80\xA6", "Trova:",
	"Nessuna nota corrispondente", "Note trovate: %d", "(nota vuota)",
	"Mostra nella Deskbar", "R Memo: clic per una nuova nota",
	"Rimuovi dalla Deskbar",
	"Impossibile trovare l'elemento della Deskbar accanto a R Memo.", "OK"
};
static const char* const kStringsEs[kStringCount] = {
	"Nota nueva", "Cerrar", "Color",
	"R Memo", "¿Tirar esta nota?", "Conservar", "Tirar",
	"Amarillo", "Rosa", "Verde", "Azul", "Naranja", "Morado", "Blanco",
	"Buscar en las notas", "Buscar en las notas\xE2\x80\xA6", "Buscar:",
	"No hay notas que coincidan", "Notas encontradas: %d", "(nota vacía)",
	"Mostrar en la Deskbar", "R Memo: haz clic para una nota nueva",
	"Quitar de la Deskbar",
	"No se encontró el elemento de la Deskbar junto a R Memo.", "Aceptar"
};

// Matched against the locale's preferred languages, longest code first so the
// two written forms of Chinese are told apart before the bare "zh" catch-all
// can claim either.
struct language_entry {
	const char*			code;
	const char* const*	strings;
};

static const language_entry kLanguages[] = {
	{ "zh_Hant", kStringsZhHant },
	{ "zh_Hans", kStringsZhHans },
	{ "zh_TW",   kStringsZhHant },
	{ "zh_HK",   kStringsZhHant },
	{ "zh_MO",   kStringsZhHant },
	{ "zh",      kStringsZhHans },
	{ "ko",      kStringsKo },
	{ "ja",      kStringsJa },
	{ "ru",      kStringsRu },
	{ "tr",      kStringsTr },
	{ "id",      kStringsId },
	{ "pl",      kStringsPl },
	{ "hu",      kStringsHu },
	{ "de",      kStringsDe },
	{ "fr",      kStringsFr },
	{ "it",      kStringsIt },
	{ "es",      kStringsEs },
	{ "vi",      kStringsVi },
	{ "en",      kStringsEn }
};

static const int32 kLanguageCount
	= sizeof(kLanguages) / sizeof(kLanguages[0]);


// Picks the string table from the locale's preferred languages. The whole
// list is walked, not just the first entry, so a user whose first choice is a
// language this app does not carry still gets their second one instead of
// falling straight back to English.
static const char* const*
ChooseLanguage()
{
	BMessage preferred;
	if (BLocaleRoster::Default()->GetPreferredLanguages(&preferred) != B_OK)
		return kStringsEn;

	const char* language = NULL;
	for (int32 i = 0;
			preferred.FindString("language", i, &language) == B_OK; i++) {
		if (language == NULL)
			continue;

		// Haiku writes these with an underscore, but a hyphen turns up in
		// environment overrides, so both spellings are accepted.
		char code[32];
		strncpy(code, language, sizeof(code) - 1);
		code[sizeof(code) - 1] = '\0';
		for (char* c = code; *c != '\0'; c++) {
			if (*c == '-')
				*c = '_';
		}

		for (int32 j = 0; j < kLanguageCount; j++) {
			size_t length = strlen(kLanguages[j].code);
			if (strncmp(code, kLanguages[j].code, length) != 0)
				continue;
			// Only match on a whole subtag: "ko" must not claim "kok".
			if (code[length] != '\0' && code[length] != '_')
				continue;

			return kLanguages[j].strings;
		}
	}

	return kStringsEn;
}


#endif	// RMEMO_COMMON_H
