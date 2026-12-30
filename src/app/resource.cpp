//--------------------------------------------------------------------------------------------------
// File		: resource.cpp
// Desc		: 実行ファイルに埋め込んだ、フォントと絵 
//			: 中身は assets/。置き場所（MANIP_ASSETS）は、CMakeLists.txt で決める 
//--------------------------------------------------------------------------------------------------
#include "resource.h"

#ifdef _WIN32
#define	RESOURCE_SECTION	".section .rdata,\"dr\"\n"
#else
#define	RESOURCE_SECTION	".section .rodata\n"
#endif

// ファイルを、そのまま埋め込む 
#define	EMBED(name, file) \
	asm(RESOURCE_SECTION \
		".globl " #name "\n" \
		".globl " #name "End\n" \
		".balign 16\n" \
		#name ":\n" \
		".incbin \"" MANIP_ASSETS "/" file "\"\n" \
		#name "End:\n" \
		".byte 0\n" \
		".text\n")

EMBED(gManipFont, "font/DotGothic16-Regular.ttf");
EMBED(gManipBg, "image/bg.bmp");
EMBED(gManipSplash, "image/splash.bmp");
