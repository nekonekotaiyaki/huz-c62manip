//--------------------------------------------------------------------------------------------------
// File		: control.cpp
// Desc		: 動いている huz に、ディスクの交換とリセットを頼む 
//--------------------------------------------------------------------------------------------------
#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>
#endif
#include "control.h"
#include <string.h>

#define	HELLO		"huz-control 1"
#define	RETRY_WAIT	(20)			// つなぎ直すまでの、update() の回数 

#ifdef _WIN32
typedef SOCKET		OSSOCKET;
#define	SEND_FLAGS	(0)
#else
typedef int			OSSOCKET;
#define	SEND_FLAGS	(MSG_NOSIGNAL)
#define	closesocket	::close
#endif

namespace c62manip {

//--------------------------------------------------------------------------------------------------
// IsWaiting
// Desc		: 直前の失敗が、「まだできない」という意味か 
// Param	: なし 
// Return	: 真偽 
//--------------------------------------------------------------------------------------------------
static bool IsWaiting()
{
#ifdef _WIN32
	int error = WSAGetLastError();
	return ((error == WSAEWOULDBLOCK) || (error == WSAEINPROGRESS));
#else
	return ((errno == EAGAIN) || (errno == EWOULDBLOCK) || (errno == EINPROGRESS));
#endif
}
//--------------------------------------------------------------------------------------------------
// Control
// Desc		: コンストラクタ 
// Param	: なし 
// Return	: なし 
//--------------------------------------------------------------------------------------------------
Control::Control()
{
	mState = STATE_STOP;
	mSocket = -1;
	mPort = 0;
	mWait = 0;
	mRequest = 0;
#ifdef _WIN32
	WSADATA data;
	WSAStartup(MAKEWORD(2, 2), &data);
#endif
}
//--------------------------------------------------------------------------------------------------
// ~Control
// Desc		: デストラクタ 
// Param	: なし 
// Return	: なし 
//--------------------------------------------------------------------------------------------------
Control::~Control()
{
	Close();
#ifdef _WIN32
	WSACleanup();
#endif
}
//--------------------------------------------------------------------------------------------------
// start
// Desc		: つなぎ始める 
// Param	: ポート番号。0 以下なら、つながない 
// Return	: なし 
//--------------------------------------------------------------------------------------------------
void Control::start(s32 port)
{
	stop();
	if (port > 0) {
		mPort = port;
		mWait = 0;
		mState = STATE_WAIT;
	}
}
//--------------------------------------------------------------------------------------------------
// stop
// Desc		: 切る 
// Param	: なし 
// Return	: なし 
//--------------------------------------------------------------------------------------------------
void Control::stop()
{
	Close();
	mReply.clear();
	mState = STATE_STOP;
}
//--------------------------------------------------------------------------------------------------
// update
// Desc		: 通信を進める。毎フレーム呼ぶ 
// Param	: なし 
// Return	: なし 
//--------------------------------------------------------------------------------------------------
void Control::update()
{
	if (mState == STATE_STOP) {
		return;
	}
	if (mState == STATE_WAIT) {
		if (--mWait <= 0) {
			Connect();
		}
		return;
	}
	if (mState == STATE_CONNECT) {
		fd_set write;
		fd_set error;
		timeval zero = { 0, 0 };
		FD_ZERO(&write);
		FD_ZERO(&error);
		FD_SET((OSSOCKET)mSocket, &write);
		FD_SET((OSSOCKET)mSocket, &error);
		if (select((int)mSocket + 1, nullptr, &write, &error, &zero) <= 0) {
			return;
		}
		int code = 0;
		socklen_t size = sizeof(code);
		getsockopt((OSSOCKET)mSocket, SOL_SOCKET, SO_ERROR, (char *)&code, &size);
		if ((code != 0) || FD_ISSET((OSSOCKET)mSocket, &error)) {
			Close();
			return;
		}
		mState = STATE_HELLO;
		Send(HELLO);
	}
	Send("");
	if (!Receive()) {
		Close();
	}
}
//--------------------------------------------------------------------------------------------------
// disc
// Desc		: ディスクを入れ替える 
// Param	: .cde のパス。空なら、取り出す 
// Return	: なし 
//--------------------------------------------------------------------------------------------------
void Control::disc(const std::string &path)
{
	if (isReady()) {
		mRequest++;
		Send(path.empty() ? "eject" : "disc " + path);
	}
}
//--------------------------------------------------------------------------------------------------
// reset
// Desc		: マシンをリセットする 
// Param	: なし 
// Return	: なし 
//--------------------------------------------------------------------------------------------------
void Control::reset()
{
	if (isReady()) {
		mRequest++;
		Send("reset");
	}
}
//--------------------------------------------------------------------------------------------------
// reply
// Desc		: 返事を1つ取り出す 
// Param	: できたかの出力先 
// Return	: 取り出したら true 
//--------------------------------------------------------------------------------------------------
bool Control::reply(bool *isOk)
{
	if (mReply.empty()) {
		return (false);
	}
	*isOk = mReply.front();
	mReply.pop_front();
	return (true);
}

//--------------------------------------------------------------------------------------------------
// private
//--------------------------------------------------------------------------------------------------
// Connect
// Desc		: つなぎ始める。結果は、update() で見る 
// Param	: なし 
// Return	: なし 
//--------------------------------------------------------------------------------------------------
void Control::Connect()
{
	OSSOCKET s = ::socket(AF_INET, SOCK_STREAM, 0);
#ifdef _WIN32
	bool isMade = (s != INVALID_SOCKET);
	u_long on = 1;
#else
	bool isMade = (s >= 0);
#endif
	mSocket = isMade ? (long long)s : -1;
	if (!isMade) {
		Close();
		return;
	}
#ifdef _WIN32
	ioctlsocket(s, FIONBIO, &on);
#else
	fcntl(s, F_SETFL, O_NONBLOCK);
#endif
	sockaddr_in address;
	memset(&address, 0, sizeof(address));
	address.sin_family = AF_INET;
	address.sin_port = htons((unsigned short)mPort);
	address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
	mState = STATE_CONNECT;
	if ((::connect(s, (const sockaddr *)&address, sizeof(address)) != 0) && !IsWaiting()) {
		Close();
	}
}
//--------------------------------------------------------------------------------------------------
// Close
// Desc		: 接続を閉じて、少し待ってから、つなぎ直すようにする。返事を待っていた依頼は、失敗にする 
// Param	: なし 
// Return	: なし 
//--------------------------------------------------------------------------------------------------
void Control::Close()
{
	if (mSocket != -1) {
		closesocket((OSSOCKET)mSocket);
		mSocket = -1;
	}
	for (; mRequest > 0; mRequest--) {
		mReply.push_back(false);
	}
	mRecv.clear();
	mSend.clear();
	mWait = RETRY_WAIT;
	mState = STATE_WAIT;
}
//--------------------------------------------------------------------------------------------------
// Send
// Desc		: 1行を送る。送りきれない分は、次の update() で送る 
// Param	: 行。空なら、残りだけを送る 
// Return	: なし 
//--------------------------------------------------------------------------------------------------
void Control::Send(const std::string &line)
{
	if (!line.empty()) {
		mSend += line + "\n";
	}
	while (!mSend.empty()) {
		int size = (int)::send((OSSOCKET)mSocket, mSend.data(), (int)mSend.size(), SEND_FLAGS);
		if (size <= 0) {
			return;		// 相手が切っていれば、受け取るときに分かる 
		}
		mSend.erase(0, size);
	}
}
//--------------------------------------------------------------------------------------------------
// Receive
// Desc		: 届いた返事を処理する 
// Param	: なし 
// Return	: 切れていたら false 
//--------------------------------------------------------------------------------------------------
bool Control::Receive()
{
	char data[256];
	int size;
	while ((size = (int)::recv((OSSOCKET)mSocket, data, sizeof(data), 0)) > 0) {
		mRecv.append(data, size);
	}
	if ((size == 0) || !IsWaiting()) {
		return (false);
	}
	size_t end;
	while ((end = mRecv.find('\n')) != std::string::npos) {
		bool isOk = (mRecv.compare(0, end, "ok") == 0);
		mRecv.erase(0, end + 1);
		if (mState == STATE_HELLO) {
			if (!isOk) {
				return (false);
			}
			mState = STATE_READY;
		}
		else if (mRequest > 0) {
			mRequest--;
			mReply.push_back(isOk);
		}
	}
	return (true);
}

}	// c62manip
