//--------------------------------------------------------------------------------------------------
// File		: savedata.cpp
// Desc		: セーブデータ（バックアップメモリ）のファイルの管理 
//--------------------------------------------------------------------------------------------------
#include "savedata.h"
#include "hostos.h"
#include <algorithm>
#include <filesystem>
#include <stdio.h>
#include <string.h>
#include <time.h>

#define	FOLDER_CARDS	"user/cards"
#define	FOLDER_BACKUP	"user/backup"
#define	FILE_SRAM		"PCFXBACK.RAM"
#define	NAME_MAX_SIZE	(60)				// カードの名前の長さの上限（バイト） 
#define	SUFFIX_BEFORE	"-before"			// 戻す前に、自動で取った控え 

// バックアップメモリの形。値の出典は、huz-c62emu の backup_file.cpp 
#define	SECTOR_SIZE		(128)
#define	MEMORY_MIN		(32 * 1024)
#define	MEMORY_MAX		(8 * 1024 * 1024)
#define	BOOT_CLUSTER	(13)
#define	BOOT_RESERVED	(14)
#define	BOOT_FAT_COUNT	(16)
#define	BOOT_ENTRIES	(17)
#define	BOOT_SECTORS	(19)
#define	BOOT_MEDIA		(21)
#define	BOOT_FAT_LENGTH	(22)
#define	BOOT_TRACK		(24)
#define	BOOT_HEADS		(26)
#define	MEDIA_ID		(0xF9)
#define	CARD_SIZE		(128 * 1024)
#define	CARD_ENTRIES	(252)
#define	CARD_FAT_LENGTH	(12)

// ディレクトリの項目 
#define	ENTRY_SIZE		(32)
#define	ENTRY_ATTR		(11)
#define	ENTRY_DELETED	(0xE5)
#define	ATTR_LABEL		(0x08)

namespace fs = std::filesystem;

namespace c62manip {

//--------------------------------------------------------------------------------------------------
// Get16
// Desc		: 2バイトの値を読む（下位が先） 
// Param	: 中身 
//			: 位置 
// Return	: 値 
//--------------------------------------------------------------------------------------------------
static u32 Get16(const std::string &data, u32 pos)
{
	return ((u32)(u8)data[pos] | ((u32)(u8)data[pos + 1] << 8));
}
//--------------------------------------------------------------------------------------------------
// Put16
// Desc		: 2バイトの値を置く（下位が先） 
// Param	: 中身 
//			: 位置 
//			: 値 
// Return	: なし 
//--------------------------------------------------------------------------------------------------
static void Put16(std::string *data, u32 pos, u32 value)
{
	(*data)[pos] = (char)value;
	(*data)[pos + 1] = (char)(value >> 8);
}
//--------------------------------------------------------------------------------------------------
// IsMemory
// Desc		: バックアップメモリのファイルとして、おかしくない大きさか 
// Param	: 中身 
// Return	: 真偽 
//--------------------------------------------------------------------------------------------------
static bool IsMemory(const std::string &data)
{
	return ((data.size() >= MEMORY_MIN) && (data.size() <= MEMORY_MAX) && ((data.size() % SECTOR_SIZE) == 0));
}
//--------------------------------------------------------------------------------------------------
// CountEntries
// Desc		: 一番上のディレクトリにある、データの数を数える 
// Param	: 中身 
// Return	: 数。初期化されていなければ -1 
//--------------------------------------------------------------------------------------------------
static s32 CountEntries(const std::string &data)
{
	if (!IsMemory(data) || (data.compare(3, 4, "PCFX") != 0)) {
		return (-1);
	}
	u32 top = (Get16(data, BOOT_RESERVED) + ((u8)data[BOOT_FAT_COUNT] * Get16(data, BOOT_FAT_LENGTH))) * SECTOR_SIZE;
	u32 entries = Get16(data, BOOT_ENTRIES);
	if (top + (entries * ENTRY_SIZE) > data.size()) {
		return (-1);
	}
	s32 count = 0;
	for (u32 i = 0; i < entries; i++) {
		const char *entry = data.data() + top + (i * ENTRY_SIZE);
		if (entry[0] == 0) {
			break;
		}
		if (((u8)entry[0] != ENTRY_DELETED) && (((u8)entry[ENTRY_ATTR] & ATTR_LABEL) == 0)) {
			count++;
		}
	}
	return (count);
}
//--------------------------------------------------------------------------------------------------
// IsRam
// Desc		: 名前が .RAM で終わるか 
// Param	: ファイル 
// Return	: 真偽 
//--------------------------------------------------------------------------------------------------
static bool IsRam(const fs::path &path)
{
	std::string ext = path.extension().u8string();
	return ((ext == ".RAM") || (ext == ".ram"));
}
//--------------------------------------------------------------------------------------------------
// ToLower
// Desc		: 英字を小文字にする。Windows は、大文字と小文字を区別しないため 
// Param	: 文字列 
// Return	: 文字列 
//--------------------------------------------------------------------------------------------------
static std::string ToLower(std::string text)
{
	for (size_t i = 0; i < text.size(); i++) {
		if ((text[i] >= 'A') && (text[i] <= 'Z')) {
			text[i] += 'a' - 'A';
		}
	}
	return (text);
}
//--------------------------------------------------------------------------------------------------
// IsGoodName
// Desc		: ファイルの名前に使えるか 
// Param	: 名前（拡張子なし） 
// Return	: 真偽 
//--------------------------------------------------------------------------------------------------
static bool IsGoodName(const std::string &name)
{
	static const char *const Reserved[] = { "con", "prn", "aux", "nul" };		// Windows が、機器の名前に使っている 
	if (name.empty() || (name.size() > NAME_MAX_SIZE) || (name.front() == ' ') || (name.front() == '.') ||
		(name.back() == ' ') || (name.back() == '.')) {
		return (false);
	}
	for (size_t i = 0; i < name.size(); i++) {
		if (((u8)name[i] < ' ') || (strchr("\\/:*?\"<>|", name[i]) != nullptr)) {
			return (false);
		}
	}
	std::string lower = ToLower(name.substr(0, name.find('.')));
	for (const char *reserved : Reserved) {
		if (lower == reserved) {
			return (false);
		}
	}
	bool isPort = (lower.size() == 4) && ((lower.compare(0, 3, "com") == 0) || (lower.compare(0, 3, "lpt") == 0)) &&
		(lower[3] >= '0') && (lower[3] <= '9');
	return (!isPort);
}
//--------------------------------------------------------------------------------------------------
// ArchiveName
// Desc		: 控えの、画面に出す名前 
// Param	: フォルダーの名前 
// Return	: 名前。控えのフォルダーでなければ空 
//--------------------------------------------------------------------------------------------------
static std::string ArchiveName(const std::string &folder)
{
	int y, m, d, h, min, s;
	if ((folder.size() < 15) || (sscanf(folder.c_str(), "%4d%2d%2d-%2d%2d%2d", &y, &m, &d, &h, &min, &s) != 6)) {
		return ("");
	}
	char text[64];
	snprintf(text, sizeof(text), "%d年%d月%d日 %02d:%02d:%02d", y, m, d, h, min, s);
	return (std::string(text) + ((folder.find(SUFFIX_BEFORE) != std::string::npos) ? "（戻す前）" : ""));
}

//--------------------------------------------------------------------------------------------------
// load
// Desc		: 今の状態を調べる 
// Param	: huz フォルダー 
//			: 内蔵のパス 
//			: 挿しているカードのパス。空なら、なし 
// Return	: なし 
//--------------------------------------------------------------------------------------------------
void SaveData::load(const std::string &home, const std::string &sram, const std::string &card)
{
	mHome = home;
	mSram = MakeMemory(sram, "内蔵");
	mCards.clear();
	if (hostos::fileExists(Full(SAVEDATA_FIRST_CARD)) || (card == SAVEDATA_FIRST_CARD)) {
		mCards.push_back(MakeMemory(SAVEDATA_FIRST_CARD, "はじめのカード"));
	}
	std::vector<std::string> paths;
	std::error_code error;
	for (fs::directory_iterator it(fs::u8path(Full(FOLDER_CARDS)), error), end; !error && (it != end); it.increment(error)) {
		if (IsRam(it->path())) {
			paths.push_back(std::string(FOLDER_CARDS) + "/" + it->path().filename().u8string());
		}
	}
	std::sort(paths.begin(), paths.end());
	for (const std::string &path : paths) {
		AddCard(path);
	}

	// 設定ファイルに、手で書いたカード 
	if (!card.empty()) {
		AddCard(card);
	}
	FindArchives();
}
//--------------------------------------------------------------------------------------------------
// createCard
// Desc		: 初期化済みの 128KB のカードを作る 
// Param	: 名前 
//			: 作ったカードのパスの出力先 
// Return	: 成功なら true。失敗なら error() に理由 
//--------------------------------------------------------------------------------------------------
bool SaveData::createCard(const std::string &name, std::string *path)
{
	if (!IsGoodName(name)) {
		return (Fail("この名前は使えません。\n\n20文字くらいまでで、記号の \\ / : * ? \" < > | は使えません。"));
	}
	for (const MEMORY &card : mCards) {
		std::string used = fs::u8path(card.path).stem().u8string();
		if (ToLower(used) == ToLower(name)) {
			return (Fail("同じ名前のカードがあります。"));
		}
	}

	std::string data(CARD_SIZE, 0);
	data.replace(0, 11, "\x24\x8A\xDF" "PCFXCard");
	Put16(&data, 11, SECTOR_SIZE);
	data[BOOT_CLUSTER] = 1;
	Put16(&data, BOOT_RESERVED, 1);
	data[BOOT_FAT_COUNT] = 1;
	Put16(&data, BOOT_ENTRIES, CARD_ENTRIES);
	Put16(&data, BOOT_SECTORS, CARD_SIZE / SECTOR_SIZE);
	data[BOOT_MEDIA] = (char)MEDIA_ID;
	Put16(&data, BOOT_FAT_LENGTH, CARD_FAT_LENGTH);
	Put16(&data, BOOT_TRACK, 1);
	Put16(&data, BOOT_HEADS, 1);
	data[SECTOR_SIZE] = (char)MEDIA_ID;			// FAT の先頭の2項目 
	data[SECTOR_SIZE + 1] = (char)0xFF;
	data[SECTOR_SIZE + 2] = (char)0xFF;

	*path = std::string(FOLDER_CARDS) + "/" + name + ".RAM";
	std::error_code error;
	fs::create_directories(fs::u8path(Full(FOLDER_CARDS)), error);
	if (!hostos::writeFile(Full(*path), data)) {
		return (Fail("カードを作れません。"));
	}
	return (true);
}
//--------------------------------------------------------------------------------------------------
// backup
// Desc		: 内蔵と全部のカードの控えを取る 
// Param	: なし 
// Return	: 成功なら true。失敗なら error() に理由 
//--------------------------------------------------------------------------------------------------
bool SaveData::backup()
{
	return (Backup(""));
}
//--------------------------------------------------------------------------------------------------
// restore
// Desc		: 控えに戻す 
// Param	: 控えの番号 
// Return	: 成功なら true。失敗なら error() に理由 
//--------------------------------------------------------------------------------------------------
bool SaveData::restore(s32 index)
{
	struct ITEM {
		std::string path;
		std::string data;
	};
	std::vector<ITEM> items;
	std::string folder = Full(std::string(FOLDER_BACKUP) + "/" + mArchives[index].folder);

	// 先に全部読んで、確かめる。途中まで戻して、止まらないように 
	std::vector<fs::path> files;
	if (hostos::fileExists(folder + "/" + FILE_SRAM)) {
		files.push_back(fs::u8path(folder + "/" + FILE_SRAM));
	}
	size_t cardTop = files.size();
	std::error_code error;
	for (fs::directory_iterator it(fs::u8path(folder + "/cards"), error), end; !error && (it != end); it.increment(error)) {
		if (IsRam(it->path())) {
			files.push_back(it->path());
		}
	}
	for (size_t i = 0; i < files.size(); i++) {
		ITEM item;
		if (!hostos::readFile(files[i].u8string(), &item.data) || !IsMemory(item.data)) {
			return (Fail("控えのファイルが壊れています。何も変えていません。\n\n" + files[i].generic_u8string()));
		}
		std::string name = files[i].filename().u8string();
		item.path = (i < cardTop) ? mSram.path : std::string(FOLDER_CARDS) + "/" + name;
		for (const MEMORY &card : mCards) {
			if ((i >= cardTop) && (ToLower(fs::u8path(card.path).filename().u8string()) == ToLower(name))) {
				item.path = card.path;
			}
		}

		// はじめのカードを消してしまっていても、元の場所に戻す 
		if ((i >= cardTop) && (name == fs::u8path(SAVEDATA_FIRST_CARD).filename().u8string())) {
			item.path = SAVEDATA_FIRST_CARD;
		}
		if (!item.path.empty()) {
			items.push_back(item);
		}
	}
	if (items.empty()) {
		return (Fail("この控えには、何も入っていません。"));
	}

	if (!Backup(SUFFIX_BEFORE)) {
		return (false);
	}
	fs::create_directories(fs::u8path(Full(FOLDER_CARDS)), error);
	for (const ITEM &item : items) {
		if (!hostos::writeFile(Full(item.path), item.data)) {
			return (Fail("書けないファイルがあります。戻す前のものは、控えに残っています。\n\n" + item.path));
		}
	}
	return (true);
}

//--------------------------------------------------------------------------------------------------
// private
//--------------------------------------------------------------------------------------------------
// Full
// Desc		: 絶対パスにする 
// Param	: 設定ファイルに書くパス 
// Return	: 絶対パス 
//--------------------------------------------------------------------------------------------------
std::string SaveData::Full(const std::string &path) const
{
	return ((fs::u8path(mHome) / fs::u8path(path)).lexically_normal().generic_u8string());
}
//--------------------------------------------------------------------------------------------------
// MakeMemory
// Desc		: ファイルを読んで、大きさと、データの数を調べる 
// Param	: 設定ファイルに書くパス 
//			: 画面に出す名前 
// Return	: 調べたもの 
//--------------------------------------------------------------------------------------------------
SaveData::MEMORY SaveData::MakeMemory(const std::string &path, const std::string &name) const
{
	MEMORY memory = { path, name, 0, 0 };
	std::string data;
	if (!path.empty() && hostos::fileExists(Full(path)) && hostos::readFile(Full(path), &data)) {
		memory.sizeKb = (s32)(data.size() / 1024);
		memory.count = CountEntries(data);
	}
	return (memory);
}
//--------------------------------------------------------------------------------------------------
// AddCard
// Desc		: カードを一覧に足す。もうあれば、足さない 
// Param	: 設定ファイルに書くパス 
// Return	: なし 
//--------------------------------------------------------------------------------------------------
void SaveData::AddCard(const std::string &path)
{
	for (const MEMORY &card : mCards) {
		if (Full(card.path) == Full(path)) {
			return;
		}
	}
	mCards.push_back(MakeMemory(path, fs::u8path(path).stem().u8string()));
}
//--------------------------------------------------------------------------------------------------
// FindArchives
// Desc		: 控えの一覧を作る 
// Param	: なし 
// Return	: なし 
//--------------------------------------------------------------------------------------------------
void SaveData::FindArchives()
{
	mArchives.clear();
	std::error_code error;
	for (fs::directory_iterator it(fs::u8path(Full(FOLDER_BACKUP)), error), end; !error && (it != end); it.increment(error)) {
		ARCHIVE archive;
		archive.folder = it->path().filename().u8string();
		archive.name = ArchiveName(archive.folder);
		if (!archive.name.empty()) {
			mArchives.push_back(archive);
		}
	}
	std::sort(mArchives.begin(), mArchives.end(), [](const ARCHIVE &a, const ARCHIVE &b) { return (a.folder > b.folder); });
}
//--------------------------------------------------------------------------------------------------
// Backup
// Desc		: 控えを取る 
// Param	: フォルダーの名前の後ろに付けるもの 
// Return	: 成功なら true。失敗なら、途中まで作ったものを消す 
//--------------------------------------------------------------------------------------------------
bool SaveData::Backup(const char *suffix)
{
	char stamp[32];
	time_t now = time(nullptr);
	strftime(stamp, sizeof(stamp), "%Y%m%d-%H%M%S", localtime(&now));
	std::string folder = Full(std::string(FOLDER_BACKUP) + "/" + stamp + suffix);
	std::error_code error;
	if (fs::exists(fs::u8path(folder), error)) {
		return (Fail("少し待ってから、もう一度やり直してください。"));		// 同じ1秒の間の2回目 
	}
	fs::create_directories(fs::u8path(folder + "/cards"), error);
	bool isOk = !error;
	s32 count = 0;
	for (size_t i = 0; isOk && (i <= mCards.size()); i++) {
		const std::string &path = (i == 0) ? mSram.path : mCards[i - 1].path;
		std::string data;
		if (path.empty() || !hostos::fileExists(Full(path))) {
			continue;		// まだ作られていない 
		}
		std::string file = (i == 0) ? FILE_SRAM : "cards/" + fs::u8path(path).filename().u8string();
		isOk = hostos::readFile(Full(path), &data) && hostos::writeFile(folder + "/" + file, data);
		count++;
	}
	if (!isOk || (count == 0)) {
		fs::remove_all(fs::u8path(folder), error);
		if (isOk && (suffix[0] != 0)) {
			return (true);		// 今のものがないだけなら、戻すほうは続けてよい 
		}
		return (Fail(isOk ? "セーブデータが、まだありません。" : "控えを取れません。"));
	}
	return (true);
}
//--------------------------------------------------------------------------------------------------
// Fail
// Desc		: 失敗の理由を残す 
// Param	: 理由 
// Return	: いつも false 
//--------------------------------------------------------------------------------------------------
bool SaveData::Fail(const std::string &text)
{
	mError = text;
	return (false);
}

}	// c62manip
