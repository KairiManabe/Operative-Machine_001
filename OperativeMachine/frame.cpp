//=============================================================================
//
// フレーム管理[frame.cpp]
//
// Author : 眞鍋快陸
//
//=============================================================================

//インクルードファイル---------------------------------------------------------
#include "frame.h"

//静的メンバ変数宣言-----------------------------------------------------------
unsigned long CFrame::m_nFrameCount = 0;

//=============================================================================
//コンストラクタ
CFrame::CFrame()
{
	m_nFrameCount = 0;
}

//=============================================================================
//デストラクタ
CFrame::~CFrame()
{
}

//=============================================================================
//フレームカウンタを更新する
void CFrame::Update(void)
{
	//現在のフレーム数を加算
	++m_nFrameCount;
}

//=============================================================================
//オブジェクトごとに処理するフレームを分散する
bool CFrame::ShouldUpdate(const void* pObject, unsigned int interval)
{
	//オブジェクトが存在しない場合
	if (pObject == NULL)
	{
		return false;
	}

	//分散する必要がない場合
	if (interval <= 1)
	{
		return true;
	}

	//オブジェクトのアドレスを取得
	const size_t objectAddress = reinterpret_cast<size_t>(pObject);

	//アドレスから処理するフレームを決めるための値を作る
	const size_t objectKey =
		(objectAddress >> 4) ^
		(objectAddress >> 9) ^
		(objectAddress >> 17);

	//オブジェクトごとの処理タイミングを決める
	const unsigned int phase =
		static_cast<unsigned int>(objectKey % interval);

	//現在のフレームが担当フレームなら処理する
	return (m_nFrameCount % interval) == phase;
}
