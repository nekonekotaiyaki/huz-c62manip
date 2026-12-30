//--------------------------------------------------------------------------------------------------
// File		: resource.h
// Desc		: 実行ファイルに埋め込んだ、フォントと絵 
//--------------------------------------------------------------------------------------------------
#ifndef	__C62MANIP_RESOURCE_H__
#define	__C62MANIP_RESOURCE_H__

// 〜End は、終わりの次の位置 
extern "C" {
extern const unsigned char gManipFont[];		// DotGothic16（.ttf） 
extern const unsigned char gManipFontEnd[];
extern const unsigned char gManipBg[];			// 背景（.bmp） 
extern const unsigned char gManipBgEnd[];
extern const unsigned char gManipSplash[];		// 表紙（.bmp） 
extern const unsigned char gManipSplashEnd[];
}

#endif	// __C62MANIP_RESOURCE_H__
