//--------------------------------------------------------------------------------------------------
// File		: hostos.h
// Desc		: OS に頼る処理。ファイル、アプリの起動、ファイルを選ぶ画面 
//			: パスは、すべて UTF-8 
//--------------------------------------------------------------------------------------------------
#ifndef	__C62MANIP_HOSTOS_H__
#define	__C62MANIP_HOSTOS_H__

#include "types.h"
#include <string>

namespace c62manip {
namespace hostos {

bool fileExists(const std::string &path);
bool readFile(const std::string &path, std::string *text);
bool writeFile(const std::string &path, const std::string &text);

// .cde を選ぶ画面を出す。やめたときと、この OS では出せないときは、false 
bool openDialog(void *window, std::string *path);

// 開発用のコマンド画面を開く。bin に PATH を通しておく 
bool openShell(const std::string &home);

}	// hostos

// 起動したアプリ 
class Process {
public:
	Process();
	~Process();

	// logPath が空なら、新しいコンソールを開いて、そこに出力する 
	bool start(const std::string &exe, const std::string &arg, const std::string &folder, const std::string &logPath);
	bool isRunning();
	s32 exitCode() const { return (mExitCode); }

private:
	void Close();

	void *mHandle;			// Windows のハンドル 
	s32 mPid;				// ほかの OS の番号 
	s32 mExitCode;
};

}	// c62manip

#endif	// __C62MANIP_HOSTOS_H__
