//--------------------------------------------------------------------------------------------------
// File		: settings.cpp
// Desc		: 設定ファイルの読み書き 
//--------------------------------------------------------------------------------------------------
#include "settings.h"
#include "control.h"
#include "hostos.h"
#include <filesystem>

#define	FILE_PLAY	"user/play.cfg"
#define	FILE_DEV	"user/dev.cfg"
#define	FILE_MANIP	"user/manip.cfg"

namespace c62manip {

struct BUTTONDEF {
	const char *key;		// 設定ファイルの名前 
	const char *name;		// 画面に出す名前 
	s32 keyboard;			// はじめの割り当て 
	s32 controller;
};

// 並びは、画面に出す順で、続けて割り当てるときの順。後ろの2つは、モードスイッチ 
// コントローラーの、はじめの割り当ては、XInput のコントローラーで合う値 
static const BUTTONDEF sButton[SETTINGS_BUTTONS] = {
	{ "u",		"上",		82,	32 },
	{ "r",		"右",		79,	33 },
	{ "d",		"下",		81,	34 },
	{ "l",		"左",		80,	35 },
	{ "b1",		"Ⅰ",		29,	0 },		// Z 
	{ "b2",		"Ⅱ",		27,	1 },		// X 
	{ "b3",		"Ⅲ",		6,	2 },		// C 
	{ "b4",		"Ⅳ",		4,	3 },		// A 
	{ "b5",		"Ⅴ",		22,	4 },		// S 
	{ "b6",		"Ⅵ",		7,	5 },		// D 
	{ "sel",	"SELECT",	44,	6 },		// スペース 
	{ "run",	"RUN",		40,	7 },		// Enter 
	{ "mode1",	"モード1",	-1,	-1 },
	{ "mode2",	"モード2",	-1,	-1 },
};

//--------------------------------------------------------------------------------------------------
// GetString
// Desc		: 文字列の項目を読む 
// Param	: データ 
//			: セクション 
//			: キー 
// Return	: 値。なければ空 
//--------------------------------------------------------------------------------------------------
static std::string GetString(const nlohmann::ordered_json &data, const std::string &section, const char *key)
{
	if (!data.contains(section) || !data[section].is_object()) {
		return ("");
	}
	const nlohmann::ordered_json &s = data[section];
	return ((s.contains(key) && s[key].is_string()) ? s[key].get<std::string>() : "");
}
//--------------------------------------------------------------------------------------------------
// HasBackup
// Desc		: [backup] に、項目が書いてあるか。なければ、huz は決まった名前のファイルを使う 
// Param	: データ 
//			: キー 
// Return	: 真偽 
//--------------------------------------------------------------------------------------------------
static bool HasBackup(const nlohmann::ordered_json &data, const char *key)
{
	return (data.contains("backup") && data["backup"].is_object() && data["backup"].contains(key));
}
//--------------------------------------------------------------------------------------------------
// Section
// Desc		: 書き換えるセクションを出す。なければ作る 
// Param	: データ 
//			: セクション 
// Return	: セクション 
//--------------------------------------------------------------------------------------------------
static nlohmann::ordered_json &Section(nlohmann::ordered_json *data, const std::string &section)
{
	nlohmann::ordered_json &s = (*data)[section];
	if (!s.is_object()) {
		s = nlohmann::ordered_json::object();
	}
	return (s);
}
//--------------------------------------------------------------------------------------------------
// IsPadName
// Desc		: パッドの定義の名前（pad00〜pad05、pad10〜pad15）か 
// Param	: 名前 
// Return	: 真偽 
//--------------------------------------------------------------------------------------------------
static bool IsPadName(const std::string &name)
{
	return ((name.size() == 5) && (name.compare(0, 3, "pad") == 0) && ((name[3] == '0') || (name[3] == '1')) &&
		(name[4] >= '0') && (name[4] <= '5'));
}
//--------------------------------------------------------------------------------------------------
// Settings
// Desc		: コンストラクタ 
// Param	: なし 
// Return	: なし 
//--------------------------------------------------------------------------------------------------
Settings::Settings()
{
	mSelected = -1;
	for (s32 i = 0; i < SETTINGS_PLAYERS; i++) {
		mPad[i].input = PAD_INPUT_NONE;
		defaultButtons(PAD_INPUT_KEYBOARD, &mPad[i]);
	}
}
//--------------------------------------------------------------------------------------------------
// load
// Desc		: 全部の設定ファイルを読む 
// Param	: huz フォルダー 
// Return	: 成功なら true。失敗なら error() に理由 
//--------------------------------------------------------------------------------------------------
bool Settings::load(const std::string &home)
{
	mHome = home;
	mError.clear();
	if (!LoadFile(FILE_PLAY, &mPlay) || !LoadFile(FILE_DEV, &mDev)) {
		return (false);
	}

	// 自分の設定は、まだなくてもよい 
	mManip = JSON::object();
	if (hostos::fileExists(mHome + "/" + FILE_MANIP) && !LoadFile(FILE_MANIP, &mManip)) {
		return (false);
	}
	mSavedPlay = mPlay;
	mSavedDev = mDev;
	mSavedManip = mManip;

	mDiscs.clear();
	mSelected = -1;
	if (mManip.contains("discs") && mManip["discs"].is_array()) {
		for (const JSON &disc : mManip["discs"]) {
			if (disc.is_string()) {
				mDiscs.push_back(disc.get<std::string>());
			}
		}
	}
	std::string current = GetString(mPlay, "cdrom", "cde");
	if (!current.empty()) {
		addDisc(current);
	}
	for (s32 i = 0; i < SETTINGS_PLAYERS; i++) {
		ReadPad(i);
	}
	return (true);
}
//--------------------------------------------------------------------------------------------------
// save
// Desc		: 変わったファイルだけを書く 
// Param	: なし 
// Return	: 成功なら true。失敗なら error() に理由 
//--------------------------------------------------------------------------------------------------
bool Settings::save()
{
	std::string disc = (mSelected >= 0) ? mDiscs[mSelected] : "";
	Section(&mPlay, "cdrom")["cde"] = disc;
	Section(&mDev, "cdrom")["cde"] = disc;
	EnableControl(&mPlay);
	EnableControl(&mDev);
	mManip["discs"] = mDiscs;
	mError.clear();
	return (SaveFile(FILE_PLAY, mPlay, &mSavedPlay) && SaveFile(FILE_DEV, mDev, &mSavedDev) &&
		SaveFile(FILE_MANIP, mManip, &mSavedManip));
}
//--------------------------------------------------------------------------------------------------
// addDisc
// Desc		: CD を一覧に足して、選ぶ。もうあれば、選ぶだけ 
// Param	: .cde のパス 
// Return	: なし 
//--------------------------------------------------------------------------------------------------
void Settings::addDisc(const std::string &path)
{
	std::string full = fullPath(path);
	for (size_t i = 0; i < mDiscs.size(); i++) {
		if (fullPath(mDiscs[i]) == full) {
			mSelected = (s32)i;
			return;
		}
	}

	// huz フォルダーの中のものは、相対パスにする。フォルダーごと動かしても、使えるように 
	std::string top = fullPath("");
	mDiscs.push_back((full.compare(0, top.size(), top) == 0) ? full.substr(top.size()) : full);
	mSelected = (s32)mDiscs.size() - 1;
}
//--------------------------------------------------------------------------------------------------
// removeDisc
// Desc		: CD を一覧から外す。ファイルは消さない 
// Param	: 番号 
// Return	: なし 
//--------------------------------------------------------------------------------------------------
void Settings::removeDisc(s32 index)
{
	if ((index < 0) || (index >= (s32)mDiscs.size())) {
		return;
	}
	mDiscs.erase(mDiscs.begin() + index);
	if (mSelected == index) {
		mSelected = -1;
	}
	else if (mSelected > index) {
		mSelected--;
	}
}
//--------------------------------------------------------------------------------------------------
// selectDisc
// Desc		: CD を選ぶ 
// Param	: 番号。-1 なら、CD なし 
// Return	: なし 
//--------------------------------------------------------------------------------------------------
void Settings::selectDisc(s32 index)
{
	mSelected = ((index >= 0) && (index < (s32)mDiscs.size())) ? index : -1;
}
//--------------------------------------------------------------------------------------------------
// fullPath
// Desc		: huz フォルダーから数えたパスを、絶対パスにする 
// Param	: パス 
// Return	: 絶対パス。区切りは '/' 
//--------------------------------------------------------------------------------------------------
std::string Settings::fullPath(const std::string &path) const
{
	std::filesystem::path full = std::filesystem::u8path(mHome) / std::filesystem::u8path(path);
	return (full.lexically_normal().generic_u8string());
}
//--------------------------------------------------------------------------------------------------
// sram
// Desc		: 内蔵のバックアップメモリのファイル 
// Param	: なし 
// Return	: パス。空なら、なし 
//--------------------------------------------------------------------------------------------------
std::string Settings::sram() const
{
	return (HasBackup(mPlay, "sram") ? GetString(mPlay, "backup", "sram") : "PCFXBACK.RAM");
}
//--------------------------------------------------------------------------------------------------
// card
// Desc		: 挿しているカードのファイル 
// Param	: なし 
// Return	: パス。空なら、なし 
//--------------------------------------------------------------------------------------------------
std::string Settings::card() const
{
	return (HasBackup(mPlay, "card") ? GetString(mPlay, "backup", "card") : "PCFXCARD.RAM");
}
//--------------------------------------------------------------------------------------------------
// setCard
// Desc		: カードを差し替える 
// Param	: パス。空なら、挿さない 
// Return	: なし 
//--------------------------------------------------------------------------------------------------
void Settings::setCard(const std::string &path)
{
	Section(&mPlay, "backup")["card"] = path;
	Section(&mDev, "backup")["card"] = path;
}
//--------------------------------------------------------------------------------------------------
// controlPort
// Desc		: 動いている huz を操作するための、ポート番号 
// Param	: 開発の設定なら true 
// Return	: ポート番号。設定で止めてあれば 0 
//--------------------------------------------------------------------------------------------------
s32 Settings::controlPort(bool isDev) const
{
	const JSON &data = isDev ? mDev : mPlay;
	if (!data.contains("control") || !data["control"].is_object()) {
		return (0);
	}
	const JSON &control = data["control"];
	if (!control.contains("enable") || (control["enable"] != true)) {
		return (0);
	}
	bool hasPort = control.contains("port") && control["port"].is_number_integer();
	return (hasPort ? control["port"].get<s32>() : CONTROL_PORT_DEFAULT);
}
//--------------------------------------------------------------------------------------------------
// setPad
// Desc		: パッドの設定を変える 
// Param	: プレイヤー（0〜） 
//			: 設定 
// Return	: なし 
//--------------------------------------------------------------------------------------------------
void Settings::setPad(s32 player, const PADSETTING &pad)
{
	mPad[player] = pad;
	ApplyPad(player, &mPlay);
	ApplyPad(player, &mDev);
}
//--------------------------------------------------------------------------------------------------
// controllerIndex
// Desc		: このプレイヤーが使うのは、つないだ順で何台目のコントローラーか 
//			: huz は、controller と書いた定義に、番号の小さい順で、つないだ順に割り当てる 
// Param	: プレイヤー（0〜） 
// Return	: 0〜 
//--------------------------------------------------------------------------------------------------
s32 Settings::controllerIndex(s32 player) const
{
	s32 index = 0;
	for (auto it = mPlay.begin(); it != mPlay.end(); ++it) {
		if (IsPadName(it.key()) && (it.key() < mPadName[player]) && (GetString(mPlay, it.key(), "input") == "controller")) {
			index++;
		}
	}
	return (index);
}
//--------------------------------------------------------------------------------------------------
// buttonName
// Desc		: 画面に出すボタンの名前 
// Param	: ボタン（0〜） 
// Return	: 名前 
//--------------------------------------------------------------------------------------------------
const char *Settings::buttonName(s32 button)
{
	return (sButton[button].name);
}
//--------------------------------------------------------------------------------------------------
// defaultButtons
// Desc		: はじめの割り当てにする。入力の種類は変えない 
// Param	: 入力の種類 
//			: 出力先 
// Return	: なし 
//--------------------------------------------------------------------------------------------------
void Settings::defaultButtons(PadInput input, PADSETTING *pad)
{
	for (s32 i = 0; i < SETTINGS_BUTTONS; i++) {
		pad->button[i] = (input == PAD_INPUT_CONTROLLER) ? sButton[i].controller : sButton[i].keyboard;
	}
}
//--------------------------------------------------------------------------------------------------
// LoadFile
// Desc		: 設定ファイルを1つ読む 
// Param	: ファイル 
//			: 出力先 
// Return	: 成功なら true 
//--------------------------------------------------------------------------------------------------
bool Settings::LoadFile(const char *name, JSON *data)
{
	std::string text;
	if (!hostos::readFile(mHome + "/" + name, &text)) {
		mError = std::string(name) + " が読めません。";
		return (false);
	}

	// メモ帳などが付ける、先頭の印（BOM）は、読み込みが飛ばす 
	*data = JSON::parse(text, nullptr, false, true);
	if (!data->is_object()) {
		mError = std::string(name) + " の書き方に、間違いがあります。直すまで、書き換えません。";
		return (false);
	}
	return (true);
}
//--------------------------------------------------------------------------------------------------
// SaveFile
// Desc		: 設定ファイルを1つ書く。前と同じなら、書かない 
// Param	: ファイル 
//			: データ 
//			: ファイルの中身（書いたら新しくする） 
// Return	: 成功なら true 
//--------------------------------------------------------------------------------------------------
bool Settings::SaveFile(const char *name, const JSON &data, JSON *saved)
{
	if (data == *saved) {
		return (true);
	}
	std::string text = "// マニピュレータが書いたファイル。手で直してもよいが、コメントは、次に書き換えるときに消える\n";
	text += data.dump(1, '\t', false, JSON::error_handler_t::replace) + "\n";
	if (!hostos::writeFile(mHome + "/" + name, text)) {
		mError = std::string(name) + " に書けません。";
		return (false);
	}
	*saved = data;
	return (true);
}
//--------------------------------------------------------------------------------------------------
// ReadPad
// Desc		: play.cfg から、パッドの設定を読む 
// Param	: プレイヤー（0〜） 
// Return	: なし 
//--------------------------------------------------------------------------------------------------
void Settings::ReadPad(s32 player)
{
	std::string port = "kp" + std::to_string(player);
	std::string dev = GetString(mPlay, port, "dev");
	PADSETTING *pad = &mPad[player];
	mPadName[player] = IsPadName(dev) ? dev : "pad" + std::to_string(player) + "0";
	pad->input = PAD_INPUT_NONE;
	defaultButtons(PAD_INPUT_KEYBOARD, pad);
	if (dev.empty()) {
		return;
	}
	std::string input = GetString(mPlay, mPadName[player], "input");
	if (IsPadName(dev) && (input == "keyboard")) {
		pad->input = PAD_INPUT_KEYBOARD;
	}
	else if (IsPadName(dev) && (input == "controller")) {
		pad->input = PAD_INPUT_CONTROLLER;
	}
	else {
		pad->input = PAD_INPUT_OTHER;
		return;
	}
	const JSON &section = mPlay[mPadName[player]];
	for (s32 i = 0; i < SETTINGS_BUTTONS; i++) {
		const char *key = sButton[i].key;
		pad->button[i] = (section.contains(key) && section[key].is_number_integer()) ? section[key].get<s32>() : -1;
	}
}
//--------------------------------------------------------------------------------------------------
// EnableControl
// Desc		: 動いている huz を操作できるようにする。手で false と書いてあれば、そのままにする 
// Param	: 書き先 
// Return	: なし 
//--------------------------------------------------------------------------------------------------
void Settings::EnableControl(JSON *data)
{
	JSON &control = Section(data, "control");
	if (!control.contains("enable")) {
		control["enable"] = true;
	}
}
//--------------------------------------------------------------------------------------------------
// ApplyPad
// Desc		: パッドの設定を、データに書く 
// Param	: プレイヤー（0〜） 
//			: 書き先 
// Return	: なし 
//--------------------------------------------------------------------------------------------------
void Settings::ApplyPad(s32 player, JSON *data)
{
	const PADSETTING &pad = mPad[player];
	if (pad.input == PAD_INPUT_OTHER) {
		return;
	}
	Section(data, "kp" + std::to_string(player))["dev"] = (pad.input == PAD_INPUT_NONE) ? "" : mPadName[player];
	JSON &section = Section(data, mPadName[player]);
	if (pad.input == PAD_INPUT_NONE) {

		// 使わない定義に controller が残っていると、huz が、そちらにコントローラーを割り当ててしまう 
		section["input"] = "";
		return;
	}
	section["input"] = (pad.input == PAD_INPUT_KEYBOARD) ? "keyboard" : "controller";
	for (s32 i = 0; i < SETTINGS_BUTTONS; i++) {
		if (pad.button[i] >= 0) {
			section[sButton[i].key] = pad.button[i];
		}
		else {
			section.erase(sButton[i].key);
		}
	}
}

}	// c62manip
