//=============================================================================
//
// 失敗処理[fail.h]
// Author : 眞鍋快陸
//
//=============================================================================
#ifndef _FAIL_H_
#define _FAIL_H_

// インクルードファイル---------------------------------------------------------
#include "scene.h"

// 前方宣言---------------------------------------------------------------------
class CPlayer;
class CObjectX;
class CObject3D;

// 失敗画面クラス---------------------------------------------------------------
class CFail : public CScene
{
public:
	CFail();
	~CFail();

	void Init(void);
	void Uninit(void);
	void Update(void);
	void Draw(void);

	//互換性維持用の旧API。2D画面ではプレイヤーを生成しないためNULLを返す
	static CPlayer* GetPlayer(void) { return m_pPlayer; }

	//互換性維持用の旧API。2D画面ではXオブジェクトを生成しないためNULLを返す
	static CObjectX* GetObjectX(void) { return m_pObjectX; }

	//互換性維持用の旧API。2D画面では3Dオブジェクトを生成しないためNULL配列を返す
	static CObject3D** GetObject3D(void) { return &m_pObject3D[0]; }

private:
	static CPlayer* m_pPlayer;
	static CObjectX* m_pObjectX;
	static CObject3D* m_pObject3D[256];

	bool m_bTransitionStarted;			//タイトル画面への遷移開始フラグ

	//共通の2D背景画像を画面全体に生成する
	void CreateFailBackground(void);

	//既存のFAIL文字テクスチャを背景の手前に生成する
	void CreateFailMessage(void);
};

#endif
