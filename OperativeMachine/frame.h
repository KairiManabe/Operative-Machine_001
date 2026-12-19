//=============================================================================
//
// フレーム管理[frame.h]
//
// Author : 眞鍋快陸
//
//=============================================================================
#ifndef _FRAME_H_
#define _FRAME_H_

//インクルードファイル---------------------------------------------------------
#include <stddef.h>

//フレーム管理クラス-----------------------------------------------------------
class CFrame
{
public:
	CFrame();
	~CFrame();

	//フレームカウンタを更新する
	static void Update(void);

	//オブジェクトごとに処理するフレームを分散する
	static bool ShouldUpdate(const void* pObject, unsigned int interval);

private:
	//フレームカウンタ
	static unsigned long m_nFrameCount;
};

#endif
