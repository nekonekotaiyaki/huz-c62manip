//--------------------------------------------------------------------------------------------------
// File		: manip_app.h
// Desc		: マニピュレータの本体。画面と操作 
//--------------------------------------------------------------------------------------------------
#ifndef	__C62MANIP_MANIP_APP_H__
#define	__C62MANIP_MANIP_APP_H__

#include "hostos.h"
#include "padcapture.h"
#include "settings.h"
#include <string>

struct SDL_Window;
struct SDL_Renderer;
struct SDL_Texture;
struct _SDL_Joystick;
union SDL_Event;
struct ImFont;

namespace c62manip {

class ManipApp {
public:
	ManipApp();
	~ManipApp();

	s32 init(const char *home);
	void run();

private:
	bool FindHome(const char *home);
	SDL_Texture *LoadTexture(const unsigned char *data, const unsigned char *end);
	void SetStyle();
	void HandleEvent(const SDL_Event *ev);
	void Frame();

	void DrawBackground();
	void DrawTabs();
	void DrawDiscTab();
	void DrawPadTab();
	void DrawLaunch();
	void DrawCapture();
	void DrawMessage();

	void Save();
	void Launch(bool isDev);
	void CheckProcess();
	void ShowMessage(const std::string &text);

	void SetInput(PadInput input);
	std::string ButtonText(const PADSETTING &pad, s32 button) const;
	void StartCapture(s32 button, bool isAll);
	void StopCapture();
	void UpdateCapture();
	void Assign(s32 number);

	SDL_Window *mWindow;
	SDL_Renderer *mRenderer;
	SDL_Texture *mBg;
	SDL_Texture *mSplash;
	ImFont *mFont;
	bool mImgui;				// ImGui を始めたか 
	bool mQuit;

	std::string mHome;			// huz フォルダー 
	bool mReady;				// 設定が読めたか 
	Settings mSettings;

	Process mHuz;
	bool mRunning;				// huz が動いているか 
	bool mIsDev;				// 開発で起動したか 

	s32 mPlayer;				// 画面に出しているパッド（0=1P） 
	s32 mCapture;				// 割り当て中のボタン。-1 なら、割り当て中ではない 
	bool mCaptureAll;			// 続けて割り当てるか 
	PadCapture mPadCapture;
	struct _SDL_Joystick *mJoy;	// 割り当て中のコントローラー 

	std::string mMessage;		// 知らせ。空なら、出さない 
};

}	// c62manip

#endif	// __C62MANIP_MANIP_APP_H__
