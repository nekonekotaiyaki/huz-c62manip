//--------------------------------------------------------------------------------------------------
// File		: manip_app.cpp
// Desc		: マニピュレータの本体。画面と操作 
//--------------------------------------------------------------------------------------------------
#include "manip_app.h"
#include "resource.h"
#include "imgui.h"
#include "imgui_impl_sdl2.h"
#include "imgui_impl_sdlrenderer2.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_syswm.h>
#include <filesystem>
#include <math.h>
#include <string.h>

#define	WINDOW_W		(1000)
#define	WINDOW_H		(680)
#define	FONT_SIZE		(22.0f)
#define	FONT_BIG		(34.0f)
#define	DPI_DEFAULT		(96.0f)			// 拡大率 100% のときの DPI 
#define	TITLE_H			(40)			// タイトルバーの高さの見積もり 
#define	FONT_SMALL		(16.0f)
#define	MARGIN			(20.0f)
#define	SIDE_W			(300.0f)		// 右の、起動するところの幅 
#define	FOOT_H			(84.0f)			// 一覧の下に残す高さ 
#define	CARDS_H			(180.0f)		// カードの一覧の高さ 
#define	ARCHIVE_FOOT_H	(48.0f)
#define	IDLE_WAIT		(100)			// 裏にいるときの待ち（ミリ秒）。huz の邪魔をしないため 
#define	LOG_LINES		(8)				// 知らせに出す、記録の行数 

#define	FILE_LOG		"user/huz.log"
#ifdef _WIN32
#define	FILE_HUZ		"bin/huz.exe"
#else
#define	FILE_HUZ		"bin/huz"
#endif

#define	COLOR_GOLD		ImVec4(1.00f, 0.84f, 0.50f, 1.0f)
#define	COLOR_DIM		ImVec4(0.66f, 0.70f, 0.82f, 1.0f)
#define	COLOR_WARN		ImVec4(1.00f, 0.55f, 0.50f, 1.0f)

namespace c62manip {

//--------------------------------------------------------------------------------------------------
// ReadState
// Desc		: コントローラーの、今の状態を読む 
// Param	: コントローラー。nullptr なら、何も押されていない 
//			: 出力先 
// Return	: なし 
//--------------------------------------------------------------------------------------------------
static void ReadState(SDL_Joystick *joy, PADSTATE *state)
{
	memset(state, 0, sizeof(*state));
	if (!joy) {
		return;
	}
	for (s32 i = 0; (i < SDL_JoystickNumButtons(joy)) && (i < PADCAP_BUTTON_MAX); i++) {
		state->button |= (u32)SDL_JoystickGetButton(joy, i) << i;
	}
	if (SDL_JoystickNumHats(joy) > 0) {
		state->hat = SDL_JoystickGetHat(joy, 0);
	}
	for (s32 i = 0; (i < SDL_JoystickNumAxes(joy)) && (i < PADCAP_AXIS_MAX); i++) {
		state->axis[i] = SDL_JoystickGetAxis(joy, i);
	}
}
//--------------------------------------------------------------------------------------------------
// DiscName
// Desc		: 一覧に出す、CD の名前。cdmake の決まりの名前（CDEM）なら、フォルダーの名前にする 
// Param	: .cde の絶対パス 
// Return	: 名前 
//--------------------------------------------------------------------------------------------------
static std::string DiscName(const std::string &path)
{
	std::filesystem::path file = std::filesystem::u8path(path);
	std::string name = file.stem().u8string();
	if (SDL_strcasecmp(name.c_str(), "CDEM") == 0) {
		std::string folder = file.parent_path().filename().u8string();
		return (folder.empty() ? name : folder);
	}
	return (name);
}
//--------------------------------------------------------------------------------------------------
// IsShared
// Desc		: 同じ番号が、ほかのボタンにも割り当ててあるか 
// Param	: パッドの設定 
//			: ボタン（0〜） 
// Return	: 真偽 
//--------------------------------------------------------------------------------------------------
static bool IsShared(const PADSETTING &pad, s32 button)
{
	for (s32 i = 0; i < SETTINGS_BUTTONS; i++) {
		if ((i != button) && (pad.button[button] >= 0) && (pad.button[i] == pad.button[button])) {
			return (true);
		}
	}
	return (false);
}
//--------------------------------------------------------------------------------------------------
// LastLines
// Desc		: 文章の、最後の何行かを取り出す 
// Param	: 文章 
//			: 行数 
// Return	: 取り出したもの 
//--------------------------------------------------------------------------------------------------
static std::string LastLines(const std::string &text, s32 lines)
{
	size_t end = text.find_last_not_of("\r\n");
	if (end == std::string::npos) {
		return ("");
	}
	end++;
	size_t top = end;
	while (top > 0) {
		if ((text[top - 1] == '\n') && (--lines <= 0)) {
			break;
		}
		top--;
	}
	return (text.substr(top, end - top));
}

//--------------------------------------------------------------------------------------------------
// BigButton
// Desc		: 目立つボタンを出す 
// Param	: 文字 
//			: 幅 
//			: 文字の大きさ 
//			: 画面の拡大率 
// Return	: 押されたら true 
//--------------------------------------------------------------------------------------------------
static bool BigButton(const char *text, f32 w, f32 size, f32 scale)
{
	ImGui::PushFont(nullptr, size);
	ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.62f, 0.44f, 0.14f, 1.0f));
	ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.78f, 0.57f, 0.21f, 1.0f));
	ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImVec4(0.88f, 0.68f, 0.30f, 1.0f));
	bool result = ImGui::Button(text, ImVec2(w, 72.0f * scale));
	ImGui::PopStyleColor(3);
	ImGui::PopFont();
	return (result);
}
//--------------------------------------------------------------------------------------------------
// ManipApp
// Desc		: コンストラクタ 
// Param	: なし 
// Return	: なし 
//--------------------------------------------------------------------------------------------------
ManipApp::ManipApp()
{
	mWindow = nullptr;
	mRenderer = nullptr;
	mBg = nullptr;
	mSplash = nullptr;
	mFont = nullptr;
	mImgui = false;
	mQuit = false;
	mReady = false;
	mRunning = false;
	mIsDev = false;
	mIsInserting = false;
	mScale = 1.0f;
	mIsSaveShown = false;
	mArchive = -1;
	mIsNewCard = false;
	mIsRestore = false;
	mCardName[0] = 0;
	mPlayer = 0;
	mCapture = -1;
	mCaptureAll = false;
	mJoy = nullptr;
}
//--------------------------------------------------------------------------------------------------
// ~ManipApp
// Desc		: デストラクタ 
// Param	: なし 
// Return	: なし 
//--------------------------------------------------------------------------------------------------
ManipApp::~ManipApp()
{
	StopCapture();
	if (mImgui) {
		ImGui_ImplSDLRenderer2_Shutdown();
		ImGui_ImplSDL2_Shutdown();
		ImGui::DestroyContext();
	}
	SDL_DestroyTexture(mBg);
	SDL_DestroyTexture(mSplash);
	SDL_DestroyRenderer(mRenderer);
	SDL_DestroyWindow(mWindow);
	SDL_Quit();
}
//--------------------------------------------------------------------------------------------------
// init
// Desc		: 初期化。ウィンドウを出して、設定を読む 
// Param	: huz フォルダー。nullptr なら、実行ファイルのあるところ 
// Return	: 0=成功 
//			: -1=失敗。理由は SDL_GetError() 
//--------------------------------------------------------------------------------------------------
s32 ManipApp::init(const char *home)
{
	// Windows に引き伸ばさせずに、自分で大きく描く。引き伸ばすと、文字がぼやける 
	SDL_SetHint(SDL_HINT_WINDOWS_DPI_AWARENESS, "system");
	if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_JOYSTICK | SDL_INIT_GAMECONTROLLER) != 0) {
		return (-1);
	}
#ifdef _WIN32
	f32 dpi = 0.0f;
	if (SDL_GetDisplayDPI(0, nullptr, &dpi, nullptr) == 0) {
		mScale = fmaxf(dpi / DPI_DEFAULT, 1.0f);
	}

	// 画面からはみ出すなら、小さくする 
	SDL_Rect area;
	if (SDL_GetDisplayUsableBounds(0, &area) == 0) {
		mScale = fminf(mScale, fminf((f32)area.w / WINDOW_W, (f32)area.h / (WINDOW_H + TITLE_H)));
	}
#endif
	s32 w = (s32)(WINDOW_W * mScale);
	s32 h = (s32)(WINDOW_H * mScale);
	mWindow = SDL_CreateWindow("Huz マニピュレータ", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, w, h,
		SDL_WINDOW_RESIZABLE);
	if (!mWindow) {
		return (-1);
	}
	SDL_SetWindowMinimumSize(mWindow, w, h);
	mRenderer = SDL_CreateRenderer(mWindow, -1, SDL_RENDERER_PRESENTVSYNC);
	if (!mRenderer) {
		return (-1);
	}
	SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "linear");
	mBg = LoadTexture(gManipBg, gManipBgEnd);
	mSplash = LoadTexture(gManipSplash, gManipSplashEnd);

	ImGui::CreateContext();
	ImGuiIO &io = ImGui::GetIO();
	io.IniFilename = nullptr;
	io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard | ImGuiConfigFlags_NavEnableGamepad;
	ImGui_ImplSDL2_InitForSDLRenderer(mWindow, mRenderer);
	ImGui_ImplSDLRenderer2_Init(mRenderer);
	mImgui = true;

	ImFontConfig font;
	font.FontDataOwnedByAtlas = false;
	mFont = io.Fonts->AddFontFromMemoryTTF((void *)gManipFont, (int)(gManipFontEnd - gManipFont), FONT_SIZE, &font);
	SetStyle();

	if (!FindHome(home)) {
		ShowMessage("huz フォルダーが見つかりません。\n\nこのアプリは、huz フォルダー（bin や rom のあるところ）に置いてください。");
		return (0);
	}
	mReady = mSettings.load(mHome);
	if (!mReady) {
		ShowMessage(mSettings.error());
	}
	return (0);
}
//--------------------------------------------------------------------------------------------------
// run
// Desc		: 閉じられるまで動かす 
// Param	: なし 
// Return	: なし 
//--------------------------------------------------------------------------------------------------
void ManipApp::run()
{
	while (!mQuit) {
		SDL_Event ev;
		while (SDL_PollEvent(&ev)) {
			HandleEvent(&ev);
		}
		CheckProcess();
		UpdateControl();
		UpdateCapture();
		if ((SDL_GetWindowFlags(mWindow) & SDL_WINDOW_MINIMIZED) == 0) {
			Frame();
		}
		if ((SDL_GetWindowFlags(mWindow) & SDL_WINDOW_INPUT_FOCUS) == 0) {
			SDL_WaitEventTimeout(nullptr, IDLE_WAIT);
		}
	}
}

//--------------------------------------------------------------------------------------------------
// private
//--------------------------------------------------------------------------------------------------
// FindHome
// Desc		: huz フォルダーを決める 
// Param	: 引数で渡されたフォルダー。nullptr なら、実行ファイルのあるところ 
// Return	: 見つかれば true 
//--------------------------------------------------------------------------------------------------
bool ManipApp::FindHome(const char *home)
{
	std::string folder;
	if (home) {
		folder = home;
	}
	else {
		char *base = SDL_GetBasePath();
		folder = base ? base : "";
		SDL_free(base);
	}

	// 動かすフォルダーを変えても使えるように、絶対パスにしておく 
	std::error_code error;
	std::filesystem::path path = std::filesystem::absolute(std::filesystem::u8path(folder), error);
	mHome = path.lexically_normal().generic_u8string();
	while (!mHome.empty() && (mHome.back() == '/')) {
		mHome.pop_back();
	}
	return (hostos::fileExists(mHome + "/" + FILE_HUZ));
}
//--------------------------------------------------------------------------------------------------
// LoadTexture
// Desc		: 埋め込んだ .bmp を、テクスチャーにする 
// Param	: 先頭 
//			: 終わりの次 
// Return	: テクスチャー。失敗なら nullptr（絵が出ないだけ） 
//--------------------------------------------------------------------------------------------------
SDL_Texture *ManipApp::LoadTexture(const unsigned char *data, const unsigned char *end)
{
	SDL_Surface *surface = SDL_LoadBMP_RW(SDL_RWFromConstMem(data, (int)(end - data)), 1);
	if (!surface) {
		return (nullptr);
	}
	SDL_Texture *texture = SDL_CreateTextureFromSurface(mRenderer, surface);
	SDL_FreeSurface(surface);
	return (texture);
}
//--------------------------------------------------------------------------------------------------
// SetStyle
// Desc		: 画面の色と形を決める。夜空の色に、前照灯の金色 
// Param	: なし 
// Return	: なし 
//--------------------------------------------------------------------------------------------------
void ManipApp::SetStyle()
{
	ImGuiStyle &style = ImGui::GetStyle();
	style.WindowPadding = ImVec2(16.0f, 14.0f);
	style.FramePadding = ImVec2(14.0f, 8.0f);
	style.ItemSpacing = ImVec2(10.0f, 10.0f);
	style.WindowRounding = 6.0f;
	style.ChildRounding = 6.0f;
	style.FrameRounding = 4.0f;
	style.PopupRounding = 6.0f;
	style.TabRounding = 4.0f;
	style.FrameBorderSize = 1.0f;
	style.WindowBorderSize = 0.0f;
	style.ScaleAllSizes(mScale);
	style.FontScaleDpi = mScale;

	ImVec4 *color = style.Colors;
	color[ImGuiCol_Text] = ImVec4(0.93f, 0.94f, 1.00f, 1.0f);
	color[ImGuiCol_ChildBg] = ImVec4(0.03f, 0.04f, 0.12f, 0.80f);
	color[ImGuiCol_PopupBg] = ImVec4(0.05f, 0.06f, 0.17f, 0.98f);
	color[ImGuiCol_ModalWindowDimBg] = ImVec4(0.0f, 0.0f, 0.03f, 0.65f);
	color[ImGuiCol_Border] = ImVec4(0.45f, 0.52f, 0.80f, 0.45f);
	color[ImGuiCol_FrameBg] = ImVec4(0.12f, 0.15f, 0.33f, 0.90f);
	color[ImGuiCol_FrameBgHovered] = ImVec4(0.20f, 0.25f, 0.50f, 1.0f);
	color[ImGuiCol_FrameBgActive] = ImVec4(0.27f, 0.33f, 0.62f, 1.0f);
	color[ImGuiCol_Button] = ImVec4(0.13f, 0.17f, 0.38f, 0.95f);
	color[ImGuiCol_ButtonHovered] = ImVec4(0.22f, 0.28f, 0.56f, 1.0f);
	color[ImGuiCol_ButtonActive] = ImVec4(0.30f, 0.37f, 0.68f, 1.0f);
	color[ImGuiCol_Header] = ImVec4(0.45f, 0.34f, 0.12f, 0.85f);
	color[ImGuiCol_HeaderHovered] = ImVec4(0.22f, 0.28f, 0.56f, 0.80f);
	color[ImGuiCol_HeaderActive] = ImVec4(0.55f, 0.42f, 0.16f, 0.95f);
	color[ImGuiCol_Tab] = ImVec4(0.09f, 0.11f, 0.27f, 0.95f);
	color[ImGuiCol_TabHovered] = ImVec4(0.55f, 0.42f, 0.16f, 0.95f);
	color[ImGuiCol_TabSelected] = ImVec4(0.45f, 0.34f, 0.12f, 1.0f);
	color[ImGuiCol_TabSelectedOverline] = COLOR_GOLD;
	color[ImGuiCol_CheckMark] = COLOR_GOLD;
	color[ImGuiCol_NavCursor] = COLOR_GOLD;
}
//--------------------------------------------------------------------------------------------------
// HandleEvent
// Desc		: SDL の知らせを処理する 
// Param	: 知らせ 
// Return	: なし 
//--------------------------------------------------------------------------------------------------
void ManipApp::HandleEvent(const SDL_Event *ev)
{
	if (ev->type == SDL_QUIT) {
		mQuit = true;
	}
	if ((ev->type == SDL_DROPFILE) && mReady) {
		std::string path = std::filesystem::u8path(ev->drop.file).generic_u8string();
		size_t dot = path.rfind('.');
		if ((dot != std::string::npos) && (SDL_strcasecmp(path.c_str() + dot, ".cde") == 0)) {
			mSettings.addDisc(path);
			Save();
			Insert();			// 動いていれば、そのまま入れ替える 
		}
		else {
			ShowMessage("CD として使えるのは、.cde ファイルだけです。");
		}
		SDL_free(ev->drop.file);
		return;
	}

	// 割り当て中のキーは、画面の操作には使わない 
	bool isKey = (ev->type == SDL_KEYDOWN) || (ev->type == SDL_KEYUP) || (ev->type == SDL_TEXTINPUT);
	if ((mCapture >= 0) && isKey) {
		if ((ev->type != SDL_KEYDOWN) || (ev->key.repeat != 0)) {
			if (ev->type == SDL_KEYUP) {
				ImGui_ImplSDL2_ProcessEvent(ev);	// 始めるときに押していたキーを、離したことにする 
			}
			return;
		}
		if (ev->key.keysym.scancode == SDL_SCANCODE_ESCAPE) {
			StopCapture();
		}
		else if (mSettings.pad(mPlayer).input == PAD_INPUT_KEYBOARD) {
			Assign((s32)ev->key.keysym.scancode);
		}
		return;
	}
	ImGui_ImplSDL2_ProcessEvent(ev);
}
//--------------------------------------------------------------------------------------------------
// Frame
// Desc		: 1フレーム分の画面を作って、出す 
// Param	: なし 
// Return	: なし 
//--------------------------------------------------------------------------------------------------
void ManipApp::Frame()
{
	ImGuiIO &io = ImGui::GetIO();
	if (mCapture >= 0) {
		io.ConfigFlags &= ~ImGuiConfigFlags_NavEnableGamepad;
	}
	else {
		io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;
	}
	ImGui_ImplSDLRenderer2_NewFrame();
	ImGui_ImplSDL2_NewFrame();
	ImGui::NewFrame();

	const ImGuiViewport *view = ImGui::GetMainViewport();
	ImGui::SetNextWindowPos(view->WorkPos);
	ImGui::SetNextWindowSize(view->WorkSize);
	ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(MARGIN * mScale, MARGIN * mScale));
	ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
	ImGui::Begin("main", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoBackground |
		ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus);
	ImGui::PopStyleVar(2);

	ImGui::BeginDisabled(!mReady);
	f32 w = ImGui::GetContentRegionAvail().x - ((SIDE_W + MARGIN) * mScale);
	ImGui::BeginChild("left", ImVec2(w, 0.0f), ImGuiChildFlags_Borders);
	DrawTabs();
	ImGui::EndChild();
	ImGui::SameLine(0.0f, MARGIN * mScale);
	ImGui::BeginChild("right", ImVec2(0.0f, 0.0f), ImGuiChildFlags_Borders, ImGuiWindowFlags_NoScrollbar);
	DrawLaunch();
	ImGui::EndChild();
	ImGui::EndDisabled();

	DrawCapture();
	DrawNewCard();
	DrawRestore();
	DrawMessage();
	ImGui::End();

	ImGui::Render();
	SDL_SetRenderDrawColor(mRenderer, 6, 8, 26, 255);
	SDL_RenderClear(mRenderer);
	DrawBackground();
	ImGui_ImplSDLRenderer2_RenderDrawData(ImGui::GetDrawData(), mRenderer);
	SDL_RenderPresent(mRenderer);
}
//--------------------------------------------------------------------------------------------------
// DrawBackground
// Desc		: 背景の絵を、ウィンドウいっぱいに出す。縦横の比は変えず、はみ出したところは切る 
// Param	: なし 
// Return	: なし 
//--------------------------------------------------------------------------------------------------
void ManipApp::DrawBackground()
{
	int w = 0;
	int h = 0;
	SDL_Rect image = { 0, 0, 0, 0 };
	SDL_GetRendererOutputSize(mRenderer, &w, &h);
	if (!mBg || (SDL_QueryTexture(mBg, nullptr, nullptr, &image.w, &image.h) != 0)) {
		return;
	}
	f32 scale = fmaxf((f32)w / image.w, (f32)h / image.h);
	SDL_FRect rect;
	rect.w = image.w * scale;
	rect.h = image.h * scale;
	rect.x = (w - rect.w) / 2.0f;
	rect.y = (h - rect.h) / 2.0f;
	SDL_RenderCopyF(mRenderer, mBg, nullptr, &rect);
}
//--------------------------------------------------------------------------------------------------
// DrawTabs
// Desc		: 左の、設定するところ 
// Param	: なし 
// Return	: なし 
//--------------------------------------------------------------------------------------------------
void ManipApp::DrawTabs()
{
	if (!ImGui::BeginTabBar("tabs")) {
		return;
	}
	if (ImGui::BeginTabItem("CD")) {
		DrawDiscTab();
		ImGui::EndTabItem();
	}
	if (ImGui::BeginTabItem("パッド")) {
		DrawPadTab();
		ImGui::EndTabItem();
	}
	bool isShown = ImGui::BeginTabItem("セーブデータ");
	if (isShown) {
		if (!mIsSaveShown) {
			LoadSaveData();			// 遊んだあとは、変わっている 
		}
		DrawSaveTab();
		ImGui::EndTabItem();
	}
	mIsSaveShown = isShown;
	ImGui::EndTabBar();
}
//--------------------------------------------------------------------------------------------------
// DrawDiscTab
// Desc		: CD を選ぶ画面 
// Param	: なし 
// Return	: なし 
//--------------------------------------------------------------------------------------------------
void ManipApp::DrawDiscTab()
{
	const std::vector<std::string> &discs = mSettings.discs();
	s32 select = mSettings.selected();

	ImGui::BeginChild("discs", ImVec2(0.0f, -FOOT_H * mScale), ImGuiChildFlags_Borders | ImGuiChildFlags_NavFlattened);
	f32 rowH = (ImGui::GetTextLineHeight() * 2.0f) + (6.0f * mScale);
	for (s32 i = -1; i < (s32)discs.size(); i++) {
		ImGui::PushID(i);
		std::string path = (i < 0) ? "" : mSettings.fullPath(discs[i]);
		std::string name = (i < 0) ? "CD を入れない" : DiscName(path);
		bool isLost = (i >= 0) && !hostos::fileExists(path);

		// 1行の中に、名前とパスを重ねて書く 
		ImVec2 pos = ImGui::GetCursorScreenPos();
		if (ImGui::Selectable("##disc", mSettings.selected() == i, 0, ImVec2(0.0f, rowH))) {
			select = i;
		}
		ImDrawList *draw = ImGui::GetWindowDrawList();
		std::string note = (i < 0) ? "メニューだけを動かす" : (isLost ? "見つかりません: " + path : path);
		draw->AddText(ImVec2(pos.x + (10.0f * mScale), pos.y + mScale), ImGui::GetColorU32(ImGuiCol_Text), name.c_str());
		draw->AddText(mFont, FONT_SMALL * mScale,
			ImVec2(pos.x + (10.0f * mScale), pos.y + ImGui::GetTextLineHeight() + (5.0f * mScale)),
			ImGui::GetColorU32(isLost ? COLOR_WARN : COLOR_DIM), note.c_str());
		ImGui::PopID();
	}
	ImGui::EndChild();
	if (select != mSettings.selected()) {
		mSettings.selectDisc(select);
		Save();
	}

	if (ImGui::Button("CD を追加…")) {
		SDL_SysWMinfo info;
		SDL_VERSION(&info.version);
		void *window = nullptr;
#ifdef _WIN32
		if (SDL_GetWindowWMInfo(mWindow, &info)) {
			window = info.info.win.window;
		}
#endif
		std::string path;
		if (hostos::openDialog(window, &path)) {
			mSettings.addDisc(path);
			Save();
		}
	}
	ImGui::SameLine();
	ImGui::BeginDisabled(mSettings.selected() < 0);
	if (ImGui::Button("一覧から外す")) {
		mSettings.removeDisc(mSettings.selected());
		Save();
	}
	ImGui::EndDisabled();
	ImGui::PushFont(nullptr, FONT_SMALL);
	ImGui::TextColored(COLOR_DIM, ".cde ファイルを、このウィンドウにドロップしても、追加できます。");
	ImGui::PopFont();
}
//--------------------------------------------------------------------------------------------------
// DrawPadTab
// Desc		: パッドを割り当てる画面 
// Param	: なし 
// Return	: なし 
//--------------------------------------------------------------------------------------------------
void ManipApp::DrawPadTab()
{
	for (s32 i = 0; i < SETTINGS_PLAYERS; i++) {
		if (i > 0) {
			ImGui::SameLine();
		}
		if (ImGui::RadioButton((i == 0) ? "1P" : "2P", mPlayer == i)) {
			mPlayer = i;
		}
	}
	const PADSETTING &pad = mSettings.pad(mPlayer);
	static const char *const InputName[] = { "つながない", "キーボード", "コントローラー", "そのほか（設定ファイル）" };
	ImGui::SameLine(0.0f, 30.0f * mScale);
	ImGui::SetNextItemWidth(-1.0f);
	if (ImGui::BeginCombo("##input", InputName[pad.input])) {
		for (s32 i = PAD_INPUT_NONE; i <= PAD_INPUT_CONTROLLER; i++) {
			if (ImGui::Selectable(InputName[i], pad.input == i) && (pad.input != i)) {
				SetInput((PadInput)i);
			}
		}
		ImGui::EndCombo();
	}

	if (pad.input == PAD_INPUT_OTHER) {
		ImGui::TextWrapped("マウスやマルチタップの設定は、user/play.cfg と user/dev.cfg で変えてください。");
		return;
	}
	if (pad.input == PAD_INPUT_NONE) {
		ImGui::TextWrapped("上の欄で、使うものを選んでください。");
		return;
	}
	ImGui::PushFont(nullptr, FONT_SMALL);
	if (pad.input == PAD_INPUT_CONTROLLER) {
		s32 index = mSettings.controllerIndex(mPlayer);
		if (index < SDL_NumJoysticks()) {
			const char *name = SDL_JoystickNameForIndex(index);
			ImGui::TextColored(COLOR_DIM, "%d台目: %s", index + 1, name ? name : "名前なし");
		}
		else {
			ImGui::TextColored(COLOR_WARN, "%d台目のコントローラーが、つながっていません。", index + 1);
		}
	}
	else {
		ImGui::TextColored(COLOR_DIM, "変えたいボタンを選んで、キーを押します。");
	}
	ImGui::PopFont();

	// 左の列と右の列に、半分ずつ並べる 
	ImGui::BeginChild("buttons", ImVec2(0.0f, -(FOOT_H - 30.0f) * mScale), ImGuiChildFlags_NavFlattened);
	if (ImGui::BeginTable("table", 2)) {
		const s32 half = SETTINGS_BUTTONS / 2;
		for (s32 i = 0; i < SETTINGS_BUTTONS; i++) {
			s32 button = ((i & 1) * half) + (i >> 1);
			ImGui::TableNextColumn();
			ImGui::PushID(button);
			ImGui::AlignTextToFramePadding();
			ImGui::TextUnformatted(Settings::buttonName(button));
			ImGui::SameLine(95.0f * mScale);

			// 同じものを2つのボタンに割り当てていたら、赤くして知らせる 
			ImGui::PushStyleColor(ImGuiCol_Text, IsShared(pad, button) ? COLOR_WARN : ImGui::GetStyleColorVec4(ImGuiCol_Text));
			if (ImGui::Button((ButtonText(pad, button) + "##assign").c_str(), ImVec2(-8.0f * mScale, 0.0f))) {
				StartCapture(button, false);
			}
			ImGui::PopStyleColor();
			ImGui::PopID();
		}
		ImGui::EndTable();
	}
	ImGui::EndChild();

	if (ImGui::Button("順番に割り当てる")) {
		StartCapture(0, true);
	}
	ImGui::SameLine();
	if (ImGui::Button("はじめの割り当てに戻す")) {
		PADSETTING reset = pad;
		Settings::defaultButtons(pad.input, &reset);
		mSettings.setPad(mPlayer, reset);
		Save();
	}
}
//--------------------------------------------------------------------------------------------------
// DrawRow
// Desc		: 一覧の1行を出す。名前の右に、説明を小さく出す 
// Param	: 名前 
//			: 説明 
//			: 選んでいるか 
//			: 画面の拡大率 
// Return	: 押されたら true 
//--------------------------------------------------------------------------------------------------
static bool DrawRow(const char *name, const char *note, bool isSelected, f32 scale)
{
	bool result = ImGui::Selectable("##row", isSelected, 0, ImVec2(0.0f, ImGui::GetTextLineHeight() + (4.0f * scale)));
	ImVec2 min = ImGui::GetItemRectMin();
	ImVec2 max = ImGui::GetItemRectMax();
	ImDrawList *draw = ImGui::GetWindowDrawList();
	draw->AddText(ImVec2(min.x + (10.0f * scale), min.y + (4.0f * scale)), ImGui::GetColorU32(ImGuiCol_Text), name);
	ImGui::PushFont(nullptr, FONT_SMALL);
	f32 w = ImGui::CalcTextSize(note).x;
	draw->AddText(ImVec2(max.x - w - (10.0f * scale), min.y + (8.0f * scale)), ImGui::GetColorU32(COLOR_DIM), note);
	ImGui::PopFont();
	return (result);
}
//--------------------------------------------------------------------------------------------------
// MemoryNote
// Desc		: バックアップメモリの説明 
// Param	: バックアップメモリ 
// Return	: 説明 
//--------------------------------------------------------------------------------------------------
static std::string MemoryNote(const SaveData::MEMORY &memory)
{
	if (memory.path.empty()) {
		return ("使わない設定です");
	}
	if (memory.sizeKb == 0) {
		return ("次の起動で作られます");
	}
	std::string size = std::to_string(memory.sizeKb) + "KB  ";
	return (size + ((memory.count < 0) ? "初期化されていません" : "データ " + std::to_string(memory.count) + "個"));
}
//--------------------------------------------------------------------------------------------------
// DrawSaveTab
// Desc		: セーブデータの画面。動いている間は、触れない 
// Param	: なし 
// Return	: なし 
//--------------------------------------------------------------------------------------------------
void ManipApp::DrawSaveTab()
{
	ImGui::BeginDisabled(mRunning);
	DrawCards();
	DrawArchives();
	ImGui::EndDisabled();
}
//--------------------------------------------------------------------------------------------------
// DrawCards
// Desc		: カードを選ぶところ 
// Param	: なし 
// Return	: なし 
//--------------------------------------------------------------------------------------------------
void ManipApp::DrawCards()
{
	ImGui::Text("内蔵");
	ImGui::SameLine();
	ImGui::TextColored(COLOR_DIM, "%s", MemoryNote(mSaveData.sram()).c_str());

	std::string card = mSettings.card();
	const std::vector<SaveData::MEMORY> &cards = mSaveData.cards();
	std::string select = card;
	ImGui::BeginChild("cards", ImVec2(0.0f, CARDS_H * mScale), ImGuiChildFlags_Borders | ImGuiChildFlags_NavFlattened);
	for (s32 i = -1; i < (s32)cards.size(); i++) {
		ImGui::PushID(i);
		std::string path = (i < 0) ? "" : cards[i].path;
		if (DrawRow((i < 0) ? "カードを挿さない" : cards[i].name.c_str(), (i < 0) ? "" : MemoryNote(cards[i]).c_str(),
			(path == card), mScale)) {
			select = path;
		}
		ImGui::PopID();
	}
	ImGui::EndChild();
	if (select != card) {
		mSettings.setCard(select);
		Save();
	}
	if (ImGui::Button("新しいカード…")) {
		mCardName[0] = 0;
		mIsNewCard = true;
	}
}
//--------------------------------------------------------------------------------------------------
// DrawArchives
// Desc		: 控えを取る、戻すところ 
// Param	: なし 
// Return	: なし 
//--------------------------------------------------------------------------------------------------
void ManipApp::DrawArchives()
{
	ImGui::Separator();
	ImGui::Text("控え");
	ImGui::SameLine();
	ImGui::TextColored(COLOR_DIM, "内蔵と、全部のカードを、まるごと残します");

	const std::vector<SaveData::ARCHIVE> &archives = mSaveData.archives();
	ImGui::BeginChild("archives", ImVec2(0.0f, -ARCHIVE_FOOT_H * mScale), ImGuiChildFlags_Borders | ImGuiChildFlags_NavFlattened);
	for (s32 i = 0; i < (s32)archives.size(); i++) {
		ImGui::PushID(i);
		if (DrawRow(archives[i].name.c_str(), "", mArchive == i, mScale)) {
			mArchive = i;
		}
		ImGui::PopID();
	}
	ImGui::EndChild();

	if (ImGui::Button("控えを取る")) {
		if (!mSaveData.backup()) {
			ShowMessage(mSaveData.error());
		}
		LoadSaveData();
	}
	ImGui::SameLine();
	ImGui::BeginDisabled(mArchive < 0);
	if (ImGui::Button("選んだ控えに戻す…")) {
		mIsRestore = true;
	}
	ImGui::EndDisabled();
}
//--------------------------------------------------------------------------------------------------
// DrawNewCard
// Desc		: 新しいカードの名前を聞く 
// Param	: なし 
// Return	: なし 
//--------------------------------------------------------------------------------------------------
void ManipApp::DrawNewCard()
{
	if (mIsNewCard && !ImGui::IsPopupOpen("newcard")) {
		ImGui::OpenPopup("newcard");
	}
	ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
	if (!ImGui::BeginPopupModal("newcard", nullptr, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoTitleBar)) {
		return;
	}
	ImGui::TextUnformatted("新しいカードの名前（128KB。初期化して作ります）");
	if (ImGui::IsWindowAppearing()) {
		ImGui::SetKeyboardFocusHere();
	}
	ImGui::SetNextItemWidth(480.0f * mScale);
	bool isOk = ImGui::InputText("##name", mCardName, sizeof(mCardName), ImGuiInputTextFlags_EnterReturnsTrue);
	isOk = ImGui::Button("作る", ImVec2(160.0f * mScale, 0.0f)) || isOk;
	ImGui::SameLine();
	if (ImGui::Button("やめる", ImVec2(160.0f * mScale, 0.0f)) || ImGui::IsKeyPressed(ImGuiKey_Escape)) {
		mIsNewCard = false;
	}
	if (isOk && mIsNewCard) {
		mIsNewCard = false;
		std::string path;
		if (mSaveData.createCard(mCardName, &path)) {
			mSettings.setCard(path);
			Save();
			LoadSaveData();
		}
		else {
			ShowMessage(mSaveData.error());
		}
	}
	if (!mIsNewCard) {
		ImGui::CloseCurrentPopup();
	}
	ImGui::EndPopup();
}
//--------------------------------------------------------------------------------------------------
// DrawRestore
// Desc		: 控えに戻してよいか聞く 
// Param	: なし 
// Return	: なし 
//--------------------------------------------------------------------------------------------------
void ManipApp::DrawRestore()
{
	if (mIsRestore && !ImGui::IsPopupOpen("restore")) {
		ImGui::OpenPopup("restore");
	}
	ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
	if (!ImGui::BeginPopupModal("restore", nullptr, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoTitleBar)) {
		return;
	}
	const std::string name = (mArchive < 0) ? "" : mSaveData.archives()[mArchive].name;
	ImGui::TextColored(COLOR_GOLD, "%s", name.c_str());
	ImGui::TextUnformatted("内蔵とカードを、この控えに戻します。\n今のものも、戻す前に控えを取ります。");
	ImGui::Dummy(ImVec2(0.0f, 6.0f * mScale));
	if (ImGui::Button("戻す", ImVec2(160.0f * mScale, 0.0f))) {
		mIsRestore = false;
		ShowMessage(mSaveData.restore(mArchive) ? "戻しました。" : mSaveData.error());
		LoadSaveData();
	}
	ImGui::SameLine();
	if (ImGui::Button("やめる", ImVec2(160.0f * mScale, 0.0f)) || ImGui::IsKeyPressed(ImGuiKey_Escape)) {
		mIsRestore = false;
	}
	if (!mIsRestore) {
		ImGui::CloseCurrentPopup();
	}
	ImGui::EndPopup();
}
//--------------------------------------------------------------------------------------------------
// DrawLaunch
// Desc		: 右の、起動するところ。動いている間は、ディスクの交換とリセットになる 
// Param	: なし 
// Return	: なし 
//--------------------------------------------------------------------------------------------------
void ManipApp::DrawLaunch()
{
	f32 w = ImGui::GetContentRegionAvail().x;
	if (mSplash) {
		ImGui::Image((ImTextureID)(intptr_t)mSplash, ImVec2(w, w * 240.0f / 256.0f));
	}
	if (mRunning) {
		DrawRunButtons(w);
	}
	else {
		DrawStartButtons(w);
	}
	if (ImGui::Button("開発用のコマンド画面", ImVec2(w, 0.0f))) {
		if (!hostos::openShell(mHome)) {
			ShowMessage("コマンド画面を開けません。");
		}
	}

	std::string disc = mInserted;
	if (!mRunning) {
		disc = (mSettings.selected() < 0) ? "" : mSettings.fullPath(mSettings.discs()[mSettings.selected()]);
	}
	ImGui::PushFont(nullptr, FONT_SMALL);
	ImGui::PushTextWrapPos(0.0f);
	if (mRunning) {
		ImGui::TextColored(COLOR_GOLD, mIsDev ? "開発で動いています" : "遊んでいます");
	}
	ImGui::TextColored(COLOR_DIM, mRunning ? "入っている CD: %s" : "CD: %s", disc.empty() ? "なし" : DiscName(disc).c_str());
	if (mRunning) {
		ImGui::TextColored(COLOR_DIM, "パッドの変更は、次の起動から使われます。セーブデータの操作は、終わってからできます。");
	}
	ImGui::PopTextWrapPos();
	ImGui::PopFont();
}
//--------------------------------------------------------------------------------------------------
// DrawStartButtons
// Desc		: 止まっているときのボタン 
// Param	: 幅 
// Return	: なし 
//--------------------------------------------------------------------------------------------------
void ManipApp::DrawStartButtons(f32 w)
{
	if (BigButton("遊ぶ", w, FONT_BIG, mScale)) {
		Launch(false);
	}
	if (ImGui::Button("開発（デバッガを待つ）", ImVec2(w, 0.0f))) {
		Launch(true);
	}
}
//--------------------------------------------------------------------------------------------------
// DrawRunButtons
// Desc		: 動いているときのボタン 
// Param	: 幅 
// Return	: なし 
//--------------------------------------------------------------------------------------------------
void ManipApp::DrawRunButtons(f32 w)
{
	// 一覧で選んだだけでは入れ替えない。遊んでいる途中で、うっかり抜かないように 
	s32 select = mSettings.selected();
	std::string disc = (select < 0) ? "" : mSettings.fullPath(mSettings.discs()[select]);
	bool isReady = mControl.isReady() && !mControl.isBusy();
	ImGui::BeginDisabled(!isReady || (disc == mInserted));
	if (BigButton(disc.empty() ? "CD を取り出す" : "CD を入れ替える", w, FONT_SIZE + 4.0f, mScale)) {
		Insert();
	}
	ImGui::EndDisabled();
	ImGui::BeginDisabled(!isReady || mIsDev);
	if (ImGui::Button("リセット", ImVec2(w, 0.0f))) {
		mControl.reset();
	}
	ImGui::EndDisabled();
}
//--------------------------------------------------------------------------------------------------
// DrawCapture
// Desc		: 割り当て中の案内 
// Param	: なし 
// Return	: なし 
//--------------------------------------------------------------------------------------------------
void ManipApp::DrawCapture()
{
	if ((mCapture >= 0) && !ImGui::IsPopupOpen("capture")) {
		ImGui::OpenPopup("capture");
	}
	ImVec2 center = ImGui::GetMainViewport()->GetCenter();
	ImGui::SetNextWindowPos(center, ImGuiCond_Always, ImVec2(0.5f, 0.5f));
	if (!ImGui::BeginPopupModal("capture", nullptr, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoTitleBar)) {
		return;
	}
	if (mCapture < 0) {
		ImGui::CloseCurrentPopup();
		ImGui::EndPopup();
		return;
	}
	const PADSETTING &pad = mSettings.pad(mPlayer);
	ImGui::PushFont(nullptr, FONT_BIG);
	ImGui::TextColored(COLOR_GOLD, "%dP の「%s」", mPlayer + 1, Settings::buttonName(mCapture));
	ImGui::PopFont();
	ImGui::TextUnformatted((pad.input == PAD_INPUT_KEYBOARD) ? "にするキーを、押してください。" : "にするボタンを、押して離してください。");
	ImGui::TextColored(COLOR_DIM, "今は: %s", ButtonText(pad, mCapture).c_str());
	if ((pad.input == PAD_INPUT_CONTROLLER) && !mJoy) {
		ImGui::TextColored(COLOR_WARN, "コントローラーが、つながっていません。");
	}
	ImGui::Dummy(ImVec2(420.0f * mScale, 6.0f * mScale));
	if (ImGui::Button("割り当てなし")) {
		Assign(-1);
	}
	if (mCaptureAll) {
		ImGui::SameLine();
		if (ImGui::Button("変えずに次へ") && (mCapture >= 0)) {
			Assign(mSettings.pad(mPlayer).button[mCapture]);
		}
	}
	ImGui::SameLine();
	if (ImGui::Button("やめる（Esc）")) {
		StopCapture();
	}
	ImGui::EndPopup();
}
//--------------------------------------------------------------------------------------------------
// DrawMessage
// Desc		: 知らせ 
// Param	: なし 
// Return	: なし 
//--------------------------------------------------------------------------------------------------
void ManipApp::DrawMessage()
{
	if (!mMessage.empty() && !ImGui::IsPopupOpen("message")) {
		ImGui::OpenPopup("message");
	}
	ImVec2 center = ImGui::GetMainViewport()->GetCenter();
	ImGui::SetNextWindowPos(center, ImGuiCond_Always, ImVec2(0.5f, 0.5f));
	if (!ImGui::BeginPopupModal("message", nullptr, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoTitleBar)) {
		return;
	}
	ImGui::PushTextWrapPos(WINDOW_W * 0.7f * mScale);
	ImGui::TextUnformatted(mMessage.c_str());
	ImGui::PopTextWrapPos();
	ImGui::Dummy(ImVec2(0.0f, 6.0f * mScale));
	if (ImGui::Button("閉じる", ImVec2(160.0f * mScale, 0.0f))) {
		mMessage.clear();
		ImGui::CloseCurrentPopup();
	}
	ImGui::EndPopup();
}
//--------------------------------------------------------------------------------------------------
// Save
// Desc		: 設定を書く。できなければ知らせる 
// Param	: なし 
// Return	: なし 
//--------------------------------------------------------------------------------------------------
void ManipApp::Save()
{
	if (!mSettings.save()) {
		ShowMessage(mSettings.error());
	}
}
//--------------------------------------------------------------------------------------------------
// Launch
// Desc		: huz を起動する 
// Param	: 開発なら true、遊ぶなら false 
// Return	: なし 
//--------------------------------------------------------------------------------------------------
void ManipApp::Launch(bool isDev)
{
	if (!mSettings.save()) {
		ShowMessage(mSettings.error());
		return;
	}

	// 遊ぶときは、コンソールを出さずに、出力をファイルに残す 
	std::string log = isDev ? "" : mHome + "/" + FILE_LOG;
	if (!mHuz.start(mHome + "/" + FILE_HUZ, isDev ? "user/dev.cfg" : "user/play.cfg", mHome, log)) {
		ShowMessage("huz を起動できません。");
		return;
	}
	mRunning = true;
	mIsDev = isDev;
	s32 select = mSettings.selected();
	mInserted = (select < 0) ? "" : mSettings.fullPath(mSettings.discs()[select]);
	if (!hostos::fileExists(mInserted)) {
		mInserted.clear();
	}
	mIsInserting = false;
	mControl.start(mSettings.controlPort(isDev));
}
//--------------------------------------------------------------------------------------------------
// Insert
// Desc		: 動いている huz のディスクを、一覧で選んでいるものに入れ替える。結果は UpdateControl で見る 
// Param	: なし 
// Return	: なし 
//--------------------------------------------------------------------------------------------------
void ManipApp::Insert()
{
	if (!mRunning || !mControl.isReady() || mControl.isBusy()) {
		return;
	}
	s32 select = mSettings.selected();
	mInserting = (select < 0) ? "" : mSettings.fullPath(mSettings.discs()[select]);
	mIsInserting = true;
	mControl.disc(mInserting);
}
//--------------------------------------------------------------------------------------------------
// UpdateControl
// Desc		: huz との通信を進めて、頼んだことの結果を見る。毎フレーム呼ぶ 
// Param	: なし 
// Return	: なし 
//--------------------------------------------------------------------------------------------------
void ManipApp::UpdateControl()
{
	mControl.update();
	bool isOk;
	while (mControl.reply(&isOk)) {
		if (mIsInserting && isOk) {
			mInserted = mInserting;
		}
		else if (mIsInserting) {
			ShowMessage("この CD は使えません。\n\n" + mInserting);
		}
		mIsInserting = false;
	}
}
//--------------------------------------------------------------------------------------------------
// CheckProcess
// Desc		: huz が終わったかを見る。失敗で終わっていたら、記録の最後を出す 
// Param	: なし 
// Return	: なし 
//--------------------------------------------------------------------------------------------------
void ManipApp::CheckProcess()
{
	if (!mRunning || mHuz.isRunning()) {
		return;
	}
	mRunning = false;
	mControl.stop();
	mIsSaveShown = false;			// 画面に出していれば、調べ直す 
	if (mHuz.exitCode() == 0) {
		return;
	}
	char code[64];
	snprintf(code, sizeof(code), "huz が、エラーで終わりました（%d）。", mHuz.exitCode());
	std::string message = code;
	std::string log;
	if (!mIsDev && hostos::readFile(mHome + "/" + FILE_LOG, &log)) {
		message += "\n\n" + LastLines(log, LOG_LINES) + "\n\n全部の記録: " + FILE_LOG;
	}
	ShowMessage(message);
}
//--------------------------------------------------------------------------------------------------
// ShowMessage
// Desc		: 知らせを出す 
// Param	: 文 
// Return	: なし 
//--------------------------------------------------------------------------------------------------
void ManipApp::ShowMessage(const std::string &text)
{
	mMessage = text;
}
//--------------------------------------------------------------------------------------------------
// LoadSaveData
// Desc		: セーブデータの今の状態を調べる 
// Param	: なし 
// Return	: なし 
//--------------------------------------------------------------------------------------------------
void ManipApp::LoadSaveData()
{
	mArchive = -1;
	mSaveData.load(mHome, mSettings.sram(), mSettings.card());
}
//--------------------------------------------------------------------------------------------------
// SetInput
// Desc		: パッドにつなぐものを変える。種類で番号の意味が違うので、はじめの割り当てにする 
// Param	: 種類 
// Return	: なし 
//--------------------------------------------------------------------------------------------------
void ManipApp::SetInput(PadInput input)
{
	PADSETTING pad = mSettings.pad(mPlayer);
	pad.input = input;
	Settings::defaultButtons(input, &pad);
	mSettings.setPad(mPlayer, pad);
	Save();
}
//--------------------------------------------------------------------------------------------------
// ButtonText
// Desc		: 割り当ててあるボタンの、画面に出す名前 
// Param	: パッドの設定 
//			: ボタン（0〜） 
// Return	: 名前 
//--------------------------------------------------------------------------------------------------
std::string ManipApp::ButtonText(const PADSETTING &pad, s32 button) const
{
	s32 number = pad.button[button];
	if (number < 0) {
		return ("−");
	}
	if (pad.input == PAD_INPUT_KEYBOARD) {
		static const char *const Arrow[] = { "→", "←", "↓", "↑" };
		if ((number >= SDL_SCANCODE_RIGHT) && (number <= SDL_SCANCODE_UP)) {
			return (Arrow[number - SDL_SCANCODE_RIGHT]);
		}
		std::string name = (number < SDL_NUM_SCANCODES) ? SDL_GetScancodeName((SDL_Scancode)number) : "";
		return (name.empty() ? "キー " + std::to_string(number) : name);
	}
	return (PadCapture::name(number));
}
//--------------------------------------------------------------------------------------------------
// StartCapture
// Desc		: ボタンの割り当てを始める 
// Param	: 始めのボタン（0〜） 
//			: 続けて割り当てるか 
// Return	: なし 
//--------------------------------------------------------------------------------------------------
void ManipApp::StartCapture(s32 button, bool isAll)
{
	StopCapture();
	mCapture = button;
	mCaptureAll = isAll;
	if (mSettings.pad(mPlayer).input == PAD_INPUT_CONTROLLER) {
		s32 index = mSettings.controllerIndex(mPlayer);
		mJoy = (index < SDL_NumJoysticks()) ? SDL_JoystickOpen(index) : nullptr;
		SDL_JoystickUpdate();
		PADSTATE state;
		ReadState(mJoy, &state);
		mPadCapture.start(&state);
	}
}
//--------------------------------------------------------------------------------------------------
// StopCapture
// Desc		: ボタンの割り当てを終わる 
// Param	: なし 
// Return	: なし 
//--------------------------------------------------------------------------------------------------
void ManipApp::StopCapture()
{
	mCapture = -1;
	mCaptureAll = false;
	if (mJoy) {
		SDL_JoystickClose(mJoy);
		mJoy = nullptr;
	}
}
//--------------------------------------------------------------------------------------------------
// UpdateCapture
// Desc		: 割り当て中なら、コントローラーのボタンを見る。毎フレーム呼ぶ 
// Param	: なし 
// Return	: なし 
//--------------------------------------------------------------------------------------------------
void ManipApp::UpdateCapture()
{
	if ((mCapture < 0) || !mJoy) {
		return;
	}
	PADSTATE state;
	ReadState(mJoy, &state);
	s32 number = mPadCapture.update(&state);
	if (number >= 0) {
		Assign(number);
	}
}
//--------------------------------------------------------------------------------------------------
// Assign
// Desc		: 割り当て中のボタンを決めて、続けるなら、次へ進む。モードスイッチは、続けるときには飛ばす 
// Param	: 番号。-1 なら、割り当てなし 
// Return	: なし 
//--------------------------------------------------------------------------------------------------
void ManipApp::Assign(s32 number)
{
	PADSETTING pad = mSettings.pad(mPlayer);
	pad.button[mCapture] = number;
	mSettings.setPad(mPlayer, pad);
	Save();
	mCapture++;
	if (!mCaptureAll || (mCapture >= SETTINGS_MODES)) {
		StopCapture();
	}
}

}	// c62manip
