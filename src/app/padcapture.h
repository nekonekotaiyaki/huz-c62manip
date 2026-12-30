//--------------------------------------------------------------------------------------------------
// File		: padcapture.h
// Desc		: 押されたボタンを見つけて、設定ファイルに書く番号にする 
//			: 番号の決まりは、huz-c62emu の sdl2_input.h と同じ: 
//			:   コントローラー : ボタン 0〜31、十字 32〜35（上、右、下、左）、軸 64〜95（64 + 軸の番号 × 2。＋側は、さらに +1） 
//			:   キーボード     : USB HID の Usage ID（SDL のスキャンコードと同じ） 
//			: SDL を使わないので、テストできる 
//--------------------------------------------------------------------------------------------------
#ifndef	__C62MANIP_PADCAPTURE_H__
#define	__C62MANIP_PADCAPTURE_H__

#include "types.h"
#include <string>

#define	PADCAP_BUTTON_MAX	(32)
#define	PADCAP_AXIS_MAX		(16)
#define	PADCAP_HAT_FIRST	(32)
#define	PADCAP_AXIS_FIRST	(64)
#define	PADCAP_THRESHOLD	(16384)		// 軸を倒したとみなす値。huz と同じ 

// 十字キーのビット（SDL_HAT_* と同じ並び） 
#define	PADCAP_HAT_UP		(1)
#define	PADCAP_HAT_RIGHT	(2)
#define	PADCAP_HAT_DOWN		(4)
#define	PADCAP_HAT_LEFT		(8)

namespace c62manip {

// コントローラーの、ある瞬間の状態 
struct PADSTATE {
	u32 button;						// ビットごとに、押されていれば 1 
	u8 hat;							// PADCAP_HAT_* 
	s16 axis[PADCAP_AXIS_MAX];
};

class PadCapture {
public:
	PadCapture();

	void start(const PADSTATE *now);
	s32 update(const PADSTATE *now);

	static s32 find(const PADSTATE *base, const PADSTATE *now);
	static std::string name(s32 number);

private:
	PADSTATE mBase;					// 始めたときの状態。もう押されているものは、見ない 
	s32 mFound;						// 見つけた番号。離されるまで待つ。-1 なら、まだ 
};

}	// c62manip

#endif	// __C62MANIP_PADCAPTURE_H__
