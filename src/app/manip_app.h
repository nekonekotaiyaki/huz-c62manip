//--------------------------------------------------------------------------------------------------
// File		: manip_app.h
// Desc		: マニピュレータの本体。画面と操作 
//--------------------------------------------------------------------------------------------------
#ifndef	__C62MANIP_MANIP_APP_H__
#define	__C62MANIP_MANIP_APP_H__

#include "control.h"
#include "hostos.h"
#include "padcapture.h"
#include "savedata.h"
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
	void DrawSaveTab();
	void DrawCards();
	void DrawArchives();
	void DrawNewCard();
	void DrawRestore();
	void DrawLaunch();
	void DrawStartButtons(f32 w);
	void DrawRunButtons(f32 w);
	void DrawCapture();
	void DrawMessage();

	void Save();
	void Launch(bool isDev);
	void Insert();
	void UpdateControl();
	void CheckProcess();
	void ShowMessage(const std::string &text);

	void LoadSaveData();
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
	f32 mScale;					// 画面の拡大率（Windows の設定。100% なら 1） 

	std::string mHome;			// huz フォルダー 
	bool mReady;				// 設定が読めたか 
	Settings mSettings;

	Process mHuz;
	bool mRunning;				// huz が動いているか 
	bool mIsDev;				// 開発で起動したか 
	Control mControl;			// 動いている huz への依頼 
	std::string mInserted;		// 今、huz に入っている CD（絶対パス）。空なら、なし 
	std::string mInserting;		// 入れ替えを頼んでいる CD 
	bool mIsInserting;

	SaveData mSaveData;
	bool mIsSaveShown;			// 前のフレームで、セーブデータの画面を出していたか 
	s32 mArchive;				// 選んでいる控え。-1 なら、なし 
	bool mIsNewCard;			// カードの名前を聞いているか 
	bool mIsRestore;			// 控えに戻してよいか、聞いているか 
	char mCardName[64];

	s32 mPlayer;				// 画面に出しているパッド（0=1P） 
	s32 mCapture;				// 割り当て中のボタン。-1 なら、割り当て中ではない 
	bool mCaptureAll;			// 続けて割り当てるか 
	PadCapture mPadCapture;
	struct _SDL_Joystick *mJoy;	// 割り当て中のコントローラー 

	std::string mMessage;		// 知らせ。空なら、出さない 
};

}	// c62manip

#endif	// __C62MANIP_MANIP_APP_H__
