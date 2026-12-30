//--------------------------------------------------------------------------------------------------
// File		: control.h
// Desc		: 動いている huz に、ディスクの交換とリセットを頼む 
//			: 通信の約束は、huz-c62emu の docs/control-protocol.md。どの関数も待たない 
//--------------------------------------------------------------------------------------------------
#ifndef	__C62MANIP_CONTROL_H__
#define	__C62MANIP_CONTROL_H__

#include "types.h"
#include <deque>
#include <string>

#define	CONTROL_PORT_DEFAULT	(6272)

namespace c62manip {

class Control {
public:
	Control();
	~Control();

	// つなぎ始める。huz の準備ができるまで、update() のたびに試す 
	void start(s32 port);
	void stop();
	void update();

	bool isReady() const { return (mState == STATE_READY); }
	bool isBusy() const { return (mRequest > 0); }		// 返事を待っているか 

	void disc(const std::string &path);		// 空なら、取り出す 
	void reset();

	// 返事を1つ取り出す。来ていなければ false 
	bool reply(bool *isOk);

private:
	enum State {
		STATE_STOP = 0,
		STATE_WAIT,			// 次につなぐまで待っている 
		STATE_CONNECT,		// つないでいる途中 
		STATE_HELLO,		// 名乗りの返事を待っている 
		STATE_READY
	};
	void Connect();
	void Close();
	void Send(const std::string &line);
	bool Receive();

	// コピー禁止 
	Control(const Control &);
	Control &operator=(const Control &);

	State mState;
	long long mSocket;		// -1 は、なし 
	s32 mPort;
	s32 mWait;				// 次につなぐまでの、update() の回数 
	std::string mRecv;
	std::string mSend;		// 送りきれていない分 
	s32 mRequest;			// 返事を待っている依頼の数 
	std::deque<bool> mReply;
};

}	// c62manip

#endif	// __C62MANIP_CONTROL_H__
