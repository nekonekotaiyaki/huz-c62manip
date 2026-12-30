//--------------------------------------------------------------------------------------------------
// File		: hostos.cpp
// Desc		: OS に頼る処理 
//			: CAUTION: Windows でないほうは、開発のときに画面を確かめるためのもの 
//--------------------------------------------------------------------------------------------------
#include "hostos.h"
#include <filesystem>
#include <fstream>
#include <sstream>
#ifdef _WIN32
#include <windows.h>
#include <commdlg.h>
#else
#include <fcntl.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

#define	PATH_SIZE	(4096)

namespace c62manip {

#ifdef _WIN32
//--------------------------------------------------------------------------------------------------
// ToWide
// Desc		: UTF-8 を UTF-16 にする 
// Param	: 文字列 
// Return	: UTF-16 の文字列 
//--------------------------------------------------------------------------------------------------
static std::wstring ToWide(const std::string &text)
{
	int size = MultiByteToWideChar(CP_UTF8, 0, text.c_str(), (int)text.size(), nullptr, 0);
	std::wstring wide(size, 0);
	MultiByteToWideChar(CP_UTF8, 0, text.c_str(), (int)text.size(), &wide[0], size);
	return (wide);
}
//--------------------------------------------------------------------------------------------------
// NativePath
// Desc		: Windows の区切りに直した UTF-16 のパス 
// Param	: パス 
// Return	: パス 
//--------------------------------------------------------------------------------------------------
static std::wstring NativePath(const std::string &path)
{
	std::wstring wide = ToWide(path);
	for (size_t i = 0; i < wide.size(); i++) {
		if (wide[i] == L'/') {
			wide[i] = L'\\';
		}
	}
	return (wide);
}
#endif

namespace hostos {

//--------------------------------------------------------------------------------------------------
// fileExists
// Desc		: ファイルがあるか 
// Param	: パス 
// Return	: 真偽 
//--------------------------------------------------------------------------------------------------
bool fileExists(const std::string &path)
{
	std::error_code error;
	return (std::filesystem::is_regular_file(std::filesystem::u8path(path), error));
}
//--------------------------------------------------------------------------------------------------
// readFile
// Desc		: ファイルを全部読む 
// Param	: パス 
//			: 出力先 
// Return	: 成功なら true 
//--------------------------------------------------------------------------------------------------
bool readFile(const std::string &path, std::string *text)
{
	std::ifstream file(std::filesystem::u8path(path), std::ios::binary);
	if (!file.is_open()) {
		return (false);
	}
	std::stringstream buffer;
	buffer << file.rdbuf();
	*text = buffer.str();
	return (true);
}
//--------------------------------------------------------------------------------------------------
// writeFile
// Desc		: ファイルを書く。途中で失敗しても、前の中身が残るように、別の名前で書いてから置き換える 
// Param	: パス 
//			: 中身 
// Return	: 成功なら true 
//--------------------------------------------------------------------------------------------------
bool writeFile(const std::string &path, const std::string &text)
{
	std::filesystem::path temp = std::filesystem::u8path(path + ".tmp");
	std::ofstream file(temp, std::ios::binary);
	file << text;
	file.close();
	std::error_code error;
	if (!file.fail()) {
		std::filesystem::rename(temp, std::filesystem::u8path(path), error);
		if (!error) {
			return (true);
		}
	}
	std::filesystem::remove(temp, error);
	return (false);
}
//--------------------------------------------------------------------------------------------------
// openDialog
// Desc		: .cde を選ぶ画面を出す 
// Param	: 親のウィンドウ 
//			: 選んだパスの出力先 
// Return	: 選んだら true 
//--------------------------------------------------------------------------------------------------
bool openDialog(void *window, std::string *path)
{
#ifdef _WIN32
	wchar_t name[PATH_SIZE] = L"";
	OPENFILENAMEW dialog = {};
	dialog.lStructSize = sizeof(dialog);
	dialog.hwndOwner = (HWND)window;
	dialog.lpstrFilter = L"CD (*.cde)\0*.cde\0";
	dialog.lpstrFile = name;
	dialog.nMaxFile = PATH_SIZE;
	dialog.Flags = OFN_FILEMUSTEXIST | OFN_HIDEREADONLY | OFN_NOCHANGEDIR;
	if (!GetOpenFileNameW(&dialog)) {
		return (false);
	}
	*path = std::filesystem::path(name).generic_u8string();
	return (true);
#else
	(void)window;
	(void)path;
	return (false);
#endif
}
//--------------------------------------------------------------------------------------------------
// openShell
// Desc		: 開発用のコマンド画面を開く 
// Param	: huz フォルダー 
// Return	: 成功なら true 
//--------------------------------------------------------------------------------------------------
bool openShell(const std::string &home)
{
#ifdef _WIN32
	// 開いた画面だけに、PATH を通す。自分の環境変数を一時的に変えて、引き継がせる 
	std::wstring old(32768, 0);
	DWORD size = GetEnvironmentVariableW(L"PATH", &old[0], (DWORD)old.size());
	old.resize((size < old.size()) ? size : 0);
	SetEnvironmentVariableW(L"PATH", (NativePath(home + "/bin") + L";" + old).c_str());

	STARTUPINFOW info = {};
	info.cb = sizeof(info);
	PROCESS_INFORMATION process = {};
	wchar_t command[] = L"cmd.exe /k title huz";
	BOOL result = CreateProcessW(nullptr, command, nullptr, nullptr, FALSE, CREATE_NEW_CONSOLE, nullptr,
		NativePath(home).c_str(), &info, &process);
	SetEnvironmentVariableW(L"PATH", old.c_str());
	if (!result) {
		return (false);
	}
	CloseHandle(process.hThread);
	CloseHandle(process.hProcess);
	return (true);
#else
	(void)home;
	return (false);
#endif
}

}	// hostos

//--------------------------------------------------------------------------------------------------
// Process
// Desc		: コンストラクタ 
// Param	: なし 
// Return	: なし 
//--------------------------------------------------------------------------------------------------
Process::Process()
{
	mHandle = nullptr;
	mPid = 0;
	mExitCode = 0;
}
//--------------------------------------------------------------------------------------------------
// ~Process
// Desc		: デストラクタ。起動したアプリは、そのまま動き続ける 
// Param	: なし 
// Return	: なし 
//--------------------------------------------------------------------------------------------------
Process::~Process()
{
	Close();
}
//--------------------------------------------------------------------------------------------------
// start
// Desc		: アプリを起動する 
// Param	: 実行ファイル 
//			: 引数 
//			: 動かすフォルダー 
//			: 出力を書くファイル。空なら、コンソールを開く 
// Return	: 成功なら true 
//--------------------------------------------------------------------------------------------------
bool Process::start(const std::string &exe, const std::string &arg, const std::string &folder, const std::string &logPath)
{
	Close();
	mExitCode = 0;
#ifdef _WIN32
	STARTUPINFOW info = {};
	info.cb = sizeof(info);
	HANDLE log = INVALID_HANDLE_VALUE;
	if (!logPath.empty()) {
		SECURITY_ATTRIBUTES inherit = {};
		inherit.nLength = sizeof(inherit);
		inherit.bInheritHandle = TRUE;
		log = CreateFileW(NativePath(logPath).c_str(), GENERIC_WRITE, FILE_SHARE_READ, &inherit, CREATE_ALWAYS,
			FILE_ATTRIBUTE_NORMAL, nullptr);
	}
	BOOL hasLog = (log != INVALID_HANDLE_VALUE);
	if (hasLog) {
		info.dwFlags = STARTF_USESTDHANDLES;
		info.hStdOutput = log;
		info.hStdError = log;
	}
	PROCESS_INFORMATION process = {};
	std::wstring command = L"\"" + NativePath(exe) + L"\" \"" + ToWide(arg) + L"\"";
	BOOL result = CreateProcessW(NativePath(exe).c_str(), &command[0], nullptr, nullptr, hasLog,
		logPath.empty() ? CREATE_NEW_CONSOLE : CREATE_NO_WINDOW, nullptr, NativePath(folder).c_str(), &info, &process);
	if (hasLog) {
		CloseHandle(log);
	}
	if (!result) {
		return (false);
	}
	CloseHandle(process.hThread);
	mHandle = process.hProcess;
	return (true);
#else
	pid_t pid = fork();
	if (pid < 0) {
		return (false);
	}
	if (pid == 0) {
		int fd = logPath.empty() ? -1 : open(logPath.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
		if (fd >= 0) {
			dup2(fd, 1);
			dup2(fd, 2);
		}
		if (chdir(folder.c_str()) == 0) {
			execl(exe.c_str(), exe.c_str(), arg.c_str(), (char *)nullptr);
		}
		_exit(127);
	}
	mPid = pid;
	return (true);
#endif
}
//--------------------------------------------------------------------------------------------------
// isRunning
// Desc		: まだ動いているか。終わっていたら、exitCode を決める 
// Param	: なし 
// Return	: 真偽 
//--------------------------------------------------------------------------------------------------
bool Process::isRunning()
{
#ifdef _WIN32
	if (mHandle == nullptr) {
		return (false);
	}
	if (WaitForSingleObject((HANDLE)mHandle, 0) == WAIT_TIMEOUT) {
		return (true);
	}
	DWORD code = 0;
	GetExitCodeProcess((HANDLE)mHandle, &code);
	mExitCode = (s32)code;
#else
	if (mPid == 0) {
		return (false);
	}
	int status = 0;
	if (waitpid(mPid, &status, WNOHANG) == 0) {
		return (true);
	}
	mExitCode = WIFEXITED(status) ? WEXITSTATUS(status) : -1;
#endif
	Close();
	return (false);
}
//--------------------------------------------------------------------------------------------------
// Close
// Desc		: アプリを見張るのをやめる 
// Param	: なし 
// Return	: なし 
//--------------------------------------------------------------------------------------------------
void Process::Close()
{
#ifdef _WIN32
	if (mHandle != nullptr) {
		CloseHandle((HANDLE)mHandle);
	}
#endif
	mHandle = nullptr;
	mPid = 0;
}

}	// c62manip
