//--------------------------------------------------------------------------------------------------
// File		: padcapture.cpp
// Desc		: 押されたボタンを見つけて、設定ファイルに書く番号にする 
//--------------------------------------------------------------------------------------------------
#include "padcapture.h"
#include <string.h>

namespace c62manip {

//--------------------------------------------------------------------------------------------------
// IsAxisOn
// Desc		: 軸が、ある向きに倒れているか 
// Param	: 値 
//			: 向き（0=−側、1=＋側） 
// Return	: 倒れていれば true 
//--------------------------------------------------------------------------------------------------
static bool IsAxisOn(s16 value, s32 side)
{
	return ((side != 0) ? (value > PADCAP_THRESHOLD) : (value < -PADCAP_THRESHOLD));
}
//--------------------------------------------------------------------------------------------------
// PadCapture
// Desc		: コンストラクタ 
// Param	: なし 
// Return	: なし 
//--------------------------------------------------------------------------------------------------
PadCapture::PadCapture()
{
	memset(&mBase, 0, sizeof(mBase));
	mFound = -1;
}
//--------------------------------------------------------------------------------------------------
// start
// Desc		: 待ち始める 
// Param	: 今の状態 
// Return	: なし 
//--------------------------------------------------------------------------------------------------
void PadCapture::start(const PADSTATE *now)
{
	mBase = *now;
	mFound = -1;
}
//--------------------------------------------------------------------------------------------------
// update
// Desc		: 毎フレーム呼ぶ。押して離されたら、番号を返す 
//			: 離されるのを待つのは、続けて次のボタンを割り当てるときに、同じ1回を2度数えないため 
// Param	: 今の状態 
// Return	: 番号。まだなら -1 
//--------------------------------------------------------------------------------------------------
s32 PadCapture::update(const PADSTATE *now)
{
	if (mFound < 0) {
		mFound = find(&mBase, now);

		// 始めたときに押されていたものは、離されてから見る 
		mBase.button &= now->button;
		mBase.hat &= now->hat;
		return (-1);
	}
	if (find(&mBase, now) >= 0) {
		return (-1);
	}
	s32 found = mFound;
	mFound = -1;
	return (found);
}
//--------------------------------------------------------------------------------------------------
// find
// Desc		: 始めの状態と比べて、新しく押されたものを1つ見つける 
// Param	: 始めの状態 
//			: 今の状態 
// Return	: 番号。なければ -1 
//--------------------------------------------------------------------------------------------------
s32 PadCapture::find(const PADSTATE *base, const PADSTATE *now)
{
	u32 button = now->button & ~base->button;
	for (s32 i = 0; i < PADCAP_BUTTON_MAX; i++) {
		if (((button >> i) & 1) != 0) {
			return (i);
		}
	}
	u32 hat = now->hat & ~base->hat;
	for (s32 i = 0; i < 4; i++) {
		if (((hat >> i) & 1) != 0) {
			return (PADCAP_HAT_FIRST + i);
		}
	}
	for (s32 i = 0; i < PADCAP_AXIS_MAX; i++) {
		for (s32 side = 0; side < 2; side++) {

			// 離しているときに、端に寄っている軸（トリガー）がある。始めの状態から動いたものだけを見る 
			if (IsAxisOn(now->axis[i], side) && !IsAxisOn(base->axis[i], side)) {
				return (PADCAP_AXIS_FIRST + (i * 2) + side);
			}
		}
	}
	return (-1);
}
//--------------------------------------------------------------------------------------------------
// name
// Desc		: コントローラーの番号を、画面に出す名前にする 
// Param	: 番号 
// Return	: 名前 
//--------------------------------------------------------------------------------------------------
std::string PadCapture::name(s32 number)
{
	static const char *const HatName[] = { "十字 上", "十字 右", "十字 下", "十字 左" };
	if ((number >= 0) && (number < PADCAP_BUTTON_MAX)) {
		return ("ボタン " + std::to_string(number + 1));
	}
	if ((number >= PADCAP_HAT_FIRST) && (number < PADCAP_HAT_FIRST + 4)) {
		return (HatName[number - PADCAP_HAT_FIRST]);
	}
	s32 axis = number - PADCAP_AXIS_FIRST;
	if ((axis >= 0) && (axis < PADCAP_AXIS_MAX * 2)) {
		return ("軸 " + std::to_string((axis >> 1) + 1) + (((axis & 1) != 0) ? " ＋" : " −"));
	}
	return ("−");
}

}	// c62manip
