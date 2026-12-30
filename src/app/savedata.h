//--------------------------------------------------------------------------------------------------
// File		: savedata.h
// Desc		: セーブデータ（バックアップメモリ）のファイルの管理。カードを作る、控えを取る、控えに戻す 
//			:   user/cards/<名前>.RAM           : 作ったカード 
//			:   user/PCFXCARD.RAM               : はじめのカード（huz が作る） 
//			:   user/backup/<日時>/PCFXBACK.RAM : 内蔵の控え 
//			:   user/backup/<日時>/cards/       : カードの控え。全部のカードが入る 
//			: ファイルの形は、huz-c62emu の backup_file.h。中のセーブデータは、BIOS のファイルメンテナンスで扱う 
//			: CAUTION: huz が動いている間は、使わないこと（huz は、始めに読んだ中身を持ち続ける） 
//--------------------------------------------------------------------------------------------------
#ifndef	__C62MANIP_SAVEDATA_H__
#define	__C62MANIP_SAVEDATA_H__

#include "types.h"
#include <string>
#include <vector>

#define	SAVEDATA_FIRST_CARD	"user/PCFXCARD.RAM"

namespace c62manip {

class SaveData {
public:
	// 1つのバックアップメモリ 
	struct MEMORY {
		std::string path;		// 設定ファイルに書くパス 
		std::string name;		// 画面に出す名前 
		s32 sizeKb;				// 大きさ。まだファイルがなければ 0 
		s32 count;				// 入っているデータの数。初期化されていなければ -1 
	};
	// 控え 
	struct ARCHIVE {
		std::string folder;		// フォルダーの名前（日時） 
		std::string name;
	};

	// 今の状態を調べる。sram と card は、使っているもののパス。空なら、なし 
	void load(const std::string &home, const std::string &sram, const std::string &card);

	const MEMORY &sram() const { return (mSram); }
	const std::vector<MEMORY> &cards() const { return (mCards); }
	const std::vector<ARCHIVE> &archives() const { return (mArchives); }
	const std::string &error() const { return (mError); }

	// 初期化済みの 128KB のカードを作る 
	bool createCard(const std::string &name, std::string *path);

	// 内蔵と全部のカードの控えを取る 
	bool backup();

	// 控えに戻す。その前に、今のものの控えを取る。控えにないカードは、そのまま残る 
	bool restore(s32 index);

private:
	std::string Full(const std::string &path) const;
	MEMORY MakeMemory(const std::string &path, const std::string &name) const;
	void AddCard(const std::string &path);
	void FindArchives();
	bool Backup(const char *suffix);
	bool Fail(const std::string &text);

	std::string mHome;
	std::string mError;
	MEMORY mSram;
	std::vector<MEMORY> mCards;
	std::vector<ARCHIVE> mArchives;		// 新しい順 
};

}	// c62manip

#endif	// __C62MANIP_SAVEDATA_H__
