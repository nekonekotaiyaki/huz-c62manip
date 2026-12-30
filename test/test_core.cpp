//--------------------------------------------------------------------------------------------------
// File		: test_core.cpp
// Desc		: 画面を使わないところの単体テスト。設定ファイルは、テストの中で作る 
//--------------------------------------------------------------------------------------------------
#include "app/hostos.h"
#include "app/padcapture.h"
#include "app/savedata.h"
#include "app/settings.h"
#include <filesystem>
#include <stdio.h>
#include <string.h>

using namespace c62manip;

static int sFail = 0;

#define	CHECK(cond) \
	do { \
		if (!(cond)) { \
			printf("%s:%d: %s\n", __FILE__, __LINE__, #cond); \
			sFail++; \
		} \
	} while (0)

//--------------------------------------------------------------------------------------------------
// TestCapture
// Desc		: コントローラーの、押したボタンの見つけ方 
// Param	: なし 
// Return	: なし 
//--------------------------------------------------------------------------------------------------
static void TestCapture()
{
	PADSTATE rest;
	memset(&rest, 0, sizeof(rest));
	rest.axis[2] = -32768;				// 離しているとき、端に寄っているトリガー 

	PadCapture cap;
	cap.start(&rest);
	CHECK(cap.update(&rest) == -1);

	// 押して離したら、番号が決まる 
	PADSTATE now = rest;
	now.button = 1 << 5;
	CHECK(cap.update(&now) == -1);
	CHECK(cap.update(&now) == -1);
	CHECK(cap.update(&rest) == 5);
	CHECK(cap.update(&rest) == -1);

	// 十字、軸 
	now = rest;
	now.hat = PADCAP_HAT_LEFT;
	CHECK(PadCapture::find(&rest, &now) == 35);
	now = rest;
	now.axis[1] = -30000;
	CHECK(PadCapture::find(&rest, &now) == 66);
	now.axis[1] = 30000;
	CHECK(PadCapture::find(&rest, &now) == 67);
	now.axis[1] = 10000;
	CHECK(PadCapture::find(&rest, &now) == -1);
	now = rest;
	now.axis[2] = 32767;
	CHECK(PadCapture::find(&rest, &now) == 69);

	// 始めたときに押していたボタンは、離して、もう一度押すまで見ない 
	now = rest;
	now.button = 1;
	cap.start(&now);
	CHECK(cap.update(&now) == -1);
	CHECK(cap.update(&rest) == -1);
	CHECK(cap.update(&now) == -1);
	CHECK(cap.update(&rest) == 0);

	CHECK(PadCapture::name(0) == "ボタン 1");
	CHECK(PadCapture::name(32) == "十字 上");
	CHECK(PadCapture::name(67) == "軸 2 ＋");
	CHECK(PadCapture::name(50) == "−");
}
//--------------------------------------------------------------------------------------------------
// TestSettings
// Desc		: 設定ファイルの読み書き 
// Param	: なし 
// Return	: なし 
//--------------------------------------------------------------------------------------------------
static void TestSettings()
{
	namespace fs = std::filesystem;
	const std::string home = fs::absolute(fs::u8path("t_ソ連 表")).generic_u8string();
	const std::string play = home + "/user/play.cfg";
	fs::remove_all(fs::u8path(home));
	fs::create_directories(fs::u8path(home + "/user"));
	std::string text;

	Settings s;
	CHECK(!s.load(home));				// ファイルがない 
	const std::string first = "// メモ\n{ \"video\": { \"window_scale\": 3 }, \"kp0\": { \"dev\": \"pad00\" }, "
		"\"pad00\": { \"input\": \"keyboard\", \"b1\": 29 }, \"cdrom\": { \"cde\": \"\" }, \"control\": { \"enable\": true } }";
	CHECK(hostos::writeFile(play, first));
	CHECK(hostos::writeFile(home + "/user/dev.cfg", "{ \"rom\": { \"path\": \"rom/rom.bin\" }, \"cdrom\": 1 }"));
	CHECK(s.load(home));
	CHECK(s.discs().empty() && (s.selected() == -1));
	CHECK((s.pad(0).input == PAD_INPUT_KEYBOARD) && (s.pad(0).button[4] == 29) && (s.pad(0).button[5] == -1));
	CHECK(s.pad(1).input == PAD_INPUT_NONE);

	CHECK((s.controlPort(false) == 6272) && (s.controlPort(true) == 0));

	// 変わっていないファイルは、書かない（コメントが残る） 
	CHECK(s.save());
	CHECK(hostos::readFile(play, &text) && (text == first));

	// CD。huz フォルダーの中は、相対パス。同じものは、1つ 
	s.addDisc(home + "/cd/a/CDEM.CDE");
	s.addDisc("cd/b/../a/CDEM.CDE");
	CHECK((s.discs().size() == 1) && (s.discs()[0] == "cd/a/CDEM.CDE") && (s.selected() == 0));
	s.addDisc(home + "2/猫.cde");
	CHECK((s.discs().size() == 2) && (s.discs()[1] == home + "2/猫.cde") && (s.selected() == 1));

	// カード。両方の設定に書く 
	CHECK((s.sram() == "PCFXBACK.RAM") && (s.card() == "PCFXCARD.RAM"));
	s.setCard("user/cards/猫.RAM");
	CHECK(s.card() == "user/cards/猫.RAM");

	// 動いている huz の操作。書いていなければ、使うようにする 
	CHECK((s.controlPort(false) == 6272) && (s.controlPort(true) == 6272));

	// コントローラー。番号の小さい定義から、つないだ順 
	PADSETTING pad = s.pad(1);
	pad.input = PAD_INPUT_CONTROLLER;
	Settings::defaultButtons(PAD_INPUT_CONTROLLER, &pad);
	pad.button[3] = -1;
	s.setPad(1, pad);
	CHECK(s.controllerIndex(1) == 0);
	pad = s.pad(0);
	pad.input = PAD_INPUT_CONTROLLER;
	s.setPad(0, pad);
	CHECK((s.controllerIndex(0) == 0) && (s.controllerIndex(1) == 1));
	CHECK(s.save());

	// 読み直す。知らない項目は、残っている 
	Settings t;
	CHECK(t.load(home));
	CHECK((t.discs() == s.discs()) && (t.selected() == 1));
	CHECK((t.pad(1).input == PAD_INPUT_CONTROLLER) && (memcmp(&t.pad(1), &s.pad(1), sizeof(PADSETTING)) == 0));
	CHECK(hostos::readFile(play, &text) && (text.find("\"window_scale\": 3") != std::string::npos));
	CHECK(hostos::readFile(home + "/user/dev.cfg", &text) && (text.find("rom/rom.bin") != std::string::npos) &&
		(text.find("猫.cde") != std::string::npos) && (text.find("pad10") != std::string::npos));

	// 1P を外すと、2P が1台目になる 
	pad.input = PAD_INPUT_NONE;
	t.setPad(0, pad);
	CHECK(t.controllerIndex(1) == 0);

	// 選んでいる CD を外す 
	t.removeDisc(0);
	CHECK((t.selected() == 0) && (t.discs().size() == 1));
	t.removeDisc(0);
	CHECK((t.selected() == -1) && t.discs().empty());

	// マウスの設定には、触らない 
	CHECK(hostos::writeFile(play, "{ \"kp0\": { \"dev\": \"mouse00\" }, \"control\": { \"enable\": false } }"));
	CHECK(t.load(home) && (t.pad(0).input == PAD_INPUT_OTHER));
	t.setPad(0, t.pad(0));
	CHECK(t.save() && hostos::readFile(play, &text) && (text.find("mouse00") != std::string::npos));
	CHECK(t.controlPort(false) == 0);			// 手で止めてあれば、そのまま 

	// 壊れたファイルは、書き換えない 
	CHECK(hostos::writeFile(play, "{ こわれた"));
	CHECK(!t.load(home) && !t.error().empty());
	CHECK(hostos::readFile(play, &text) && (text == "{ こわれた"));
	fs::remove_all(fs::u8path(home));
}
//--------------------------------------------------------------------------------------------------
// TestSaveData
// Desc		: カードを作る、控えを取る、戻す 
// Param	: なし 
// Return	: なし 
//--------------------------------------------------------------------------------------------------
static void TestSaveData()
{
	namespace fs = std::filesystem;
	const std::string home = fs::absolute(fs::u8path("t_save 表")).generic_u8string();
	const std::string sram = "user/PCFXBACK.RAM";
	fs::remove_all(fs::u8path(home));
	fs::create_directories(fs::u8path(home + "/user"));
	std::string text;
	std::string path;

	// まだ何もない 
	SaveData s;
	s.load(home, sram, SAVEDATA_FIRST_CARD);
	CHECK((s.sram().sizeKb == 0) && (s.cards().size() == 1) && s.archives().empty());
	CHECK(!s.backup() && !s.error().empty());

	// カード 
	CHECK(s.createCard("RPG用 ネコ", &path) && (path == "user/cards/RPG用 ネコ.RAM"));
	CHECK(hostos::readFile(home + "/" + path, &text) && (text.size() == 128 * 1024) && (text.compare(3, 8, "PCFXCard") == 0));
	s.load(home, sram, path);
	CHECK((s.cards().size() == 1) && (s.cards()[0].name == "RPG用 ネコ") && (s.cards()[0].sizeKb == 128) && (s.cards()[0].count == 0));
	static const char *const Bad[] = { "", "a/b", "a:b", "..", " a", "a ", "NUL", "com1", "rpg用 ネコ" };
	for (const char *name : Bad) {
		CHECK(!s.createCard(name, &path));
	}

	// 控えを取って、変えてから、戻す 
	std::string first = text;
	first.replace((1 + 12) * 128, 12, "GAME    FSW\x10");
	CHECK(hostos::writeFile(home + "/" + sram, std::string(32768, 'a')));
	CHECK(hostos::writeFile(home + "/" SAVEDATA_FIRST_CARD, first));
	s.load(home, sram, "");
	CHECK((s.sram().count == -1) && (s.cards().size() == 2) && (s.cards()[0].count == 1));
	CHECK(s.backup());
	CHECK(hostos::writeFile(home + "/" + sram, std::string(32768, 'b')));
	fs::remove(fs::u8path(home + "/" SAVEDATA_FIRST_CARD));
	CHECK(s.createCard("あと", &path));
	s.load(home, sram, "");
	CHECK((s.archives().size() == 1) && (s.cards().size() == 2));
	CHECK(s.restore(0));
	CHECK(hostos::readFile(home + "/" + sram, &text) && (text == std::string(32768, 'a')));
	CHECK(hostos::readFile(home + "/" SAVEDATA_FIRST_CARD, &text) && (text == first));
	s.load(home, sram, "");
	CHECK((s.cards().size() == 3) && (s.archives().size() == 2));

	// 戻す前のものも、控えにある 
	bool isFound = false;
	for (const SaveData::ARCHIVE &archive : s.archives()) {
		if (archive.name.find("戻す前") != std::string::npos) {
			isFound = hostos::readFile(home + "/user/backup/" + archive.folder + "/PCFXBACK.RAM", &text) && (text[0] == 'b');
		}
	}
	CHECK(isFound);

	// 壊れた控えには、戻さない 
	fs::create_directories(fs::u8path(home + "/user/backup/20990101-000000/cards"));
	CHECK(hostos::writeFile(home + "/user/backup/20990101-000000/PCFXBACK.RAM", std::string(32768, 'c')));
	CHECK(hostos::writeFile(home + "/user/backup/20990101-000000/cards/x.RAM", "broken"));
	s.load(home, sram, "");
	CHECK((s.archives().size() == 3) && (s.archives()[0].name == "2099年1月1日 00:00:00"));
	CHECK(!s.restore(0));
	CHECK(hostos::readFile(home + "/" + sram, &text) && (text[0] == 'a'));
	fs::remove_all(fs::u8path(home));
}
//--------------------------------------------------------------------------------------------------
// main
// Desc		: エントリ 
// Param	: なし 
// Return	: 失敗した数 
//--------------------------------------------------------------------------------------------------
int main()
{
	TestCapture();
	TestSettings();
	TestSaveData();
	printf("%s\n", (sFail == 0) ? "OK" : "NG");
	return (sFail);
}
