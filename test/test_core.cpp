//--------------------------------------------------------------------------------------------------
// File		: test_core.cpp
// Desc		: 画面を使わないところの単体テスト。設定ファイルは、テストの中で作る 
//--------------------------------------------------------------------------------------------------
#include "app/hostos.h"
#include "app/padcapture.h"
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
// main
// Desc		: エントリ 
// Param	: なし 
// Return	: 失敗した数 
//--------------------------------------------------------------------------------------------------
int main()
{
	TestCapture();
	TestSettings();
	printf("%s\n", (sFail == 0) ? "OK" : "NG");
	return (sFail);
}
