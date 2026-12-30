//--------------------------------------------------------------------------------------------------
// File		: settings.h
// Desc		: 設定ファイルの読み書き 
//			: user/play.cfg、user/dev.cfg : huz の設定。CD とパッドのところだけを書き換えて、ほかの項目は、そのまま残す 
//			: user/manip.cfg              : マニピュレータの設定。CD の一覧 
//			: パスは、すべて UTF-8。設定ファイルの中の相対パスは、huz フォルダーから数える 
//--------------------------------------------------------------------------------------------------
#ifndef	__C62MANIP_SETTINGS_H__
#define	__C62MANIP_SETTINGS_H__

#include "types.h"
#include <nlohmann/json.hpp>
#include <string>
#include <vector>

#define	SETTINGS_PLAYERS	(2)			// 1P、2P（kp0、kp1） 
#define	SETTINGS_BUTTONS	(14)
#define	SETTINGS_MODES		(12)		// ここから後ろは、モードスイッチ 

namespace c62manip {

// パッドの入力 
enum PadInput {
	PAD_INPUT_NONE = 0,			// つながない 
	PAD_INPUT_KEYBOARD,
	PAD_INPUT_CONTROLLER,
	PAD_INPUT_OTHER				// マウスやマルチタップ。ここでは触らない 
};

struct PADSETTING {
	PadInput input;
	s32 button[SETTINGS_BUTTONS];	// Settings::buttonName の順。-1 は割り当てなし 
};

class Settings {
public:
	Settings();

	bool load(const std::string &home);
	bool save();

	const std::string &error() const { return (mError); }
	const std::vector<std::string> &discs() const { return (mDiscs); }
	s32 selected() const { return (mSelected); }

	void addDisc(const std::string &path);
	void removeDisc(s32 index);
	void selectDisc(s32 index);
	std::string fullPath(const std::string &path) const;

	// バックアップメモリのファイル。空なら、なし 
	std::string sram() const;
	std::string card() const;
	void setCard(const std::string &path);

	// 動いている huz を操作するための、ポート番号。設定で止めてあれば 0 
	s32 controlPort(bool isDev) const;

	const PADSETTING &pad(s32 player) const { return (mPad[player]); }
	void setPad(s32 player, const PADSETTING &pad);
	s32 controllerIndex(s32 player) const;

	static const char *buttonName(s32 button);
	static void defaultButtons(PadInput input, PADSETTING *pad);

private:
	typedef nlohmann::ordered_json JSON;		// 項目の順番を、変えないため 

	bool LoadFile(const char *name, JSON *data);
	bool SaveFile(const char *name, const JSON &data, JSON *saved);
	void ReadPad(s32 player);
	void EnableControl(JSON *data);
	void ApplyPad(s32 player, JSON *data);

	std::string mHome;
	std::string mError;
	JSON mPlay;
	JSON mDev;
	JSON mManip;
	JSON mSavedPlay;							// ファイルの中身。同じなら書かない（コメントを残すため） 
	JSON mSavedDev;
	JSON mSavedManip;
	std::vector<std::string> mDiscs;
	s32 mSelected;								// -1 は、CD なし 
	PADSETTING mPad[SETTINGS_PLAYERS];
	std::string mPadName[SETTINGS_PLAYERS];		// 使っている定義の名前（"pad00"） 
};

}	// c62manip

#endif	// __C62MANIP_SETTINGS_H__
