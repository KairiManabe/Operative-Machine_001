//=============================================================================
// 
// タイトル処理[clear.h]
// Author : 眞鍋快陸
// 
//=============================================================================
#ifndef _CLEAR_H_					//このマクロが定義されてなかったら
#define _CLEAR_H_					//2重インクルード防止のマクロを定義

//インクルードファイル---------------------------------------------------------
#include "scene.h"

//前方宣言---------------------------------------------------------------------
class CPlayer;			//プレイヤー
class CObjectX;			//Xオブジェクト
class CObject3D;		//3Dオブジェクト
class CScore;			//スコア

//タイトルクラス---------------------------------------------------------------
class CClear : public CScene
{
public:
	CClear();
	~CClear();

	void Init(void);
	void Uninit(void);
	void Update(void);
	void Draw(void);

	static CPlayer* GetPlayer(void) { return m_pPlayer; }
	static CObjectX* GetObjectX(void) { return m_pObjectX; }
	static CObject3D** GetObject3D(void) { return &m_pObject3D[0]; }
private:
	static CPlayer* m_pPlayer;
	static CObjectX* m_pObjectX;
	static CObject3D* m_pObject3D[256];

	int m_nTallyTransitionFrame;	//集計画面へ移行するまでのフレーム数
	bool m_bTallyTransitionStarted;	//集計画面への移行開始フラグ
};

//クリア時間と警戒回数から最終スコアを計算・表示する---------------------------
class CTally : public CScene
{
public:
	CTally();
	~CTally();

	void Init(void);
	void Uninit(void);
	void Update(void);
	void Draw(void);

private:
	int m_nClearTime;		//クリアまでにかかった秒数
	int m_nAlertCount;		//警戒された回数
	int m_nItemCount;		//取得したデータチップ数
	int m_nChipBonus;		//データチップボーナス
	int m_nTimeBonus;		//残り時間ボーナス
	int m_nAlertPenalty;	//警戒ペナルティ
	int m_nFinalScore;		//最終スコア

	int m_nShownTimeBonus;	//画面に表示する残り時間ボーナス
	int m_nShownChipBonus;	//画面に表示するデータチップボーナス
	int m_nShownAlertPenalty;	//画面に表示する警戒ペナルティ
	int m_nShownFinalScore;	//画面に表示する最終スコア
	int m_nAnimationFrame;	//数値のカウントアップ演出
	bool m_bTransitionStarted;	//リザルトへの移行開始フラグ

	//数値は既存のCScore/CNumberを使って表示する。
	CScore* m_pScoreClearTime;
	CScore* m_pScoreRemainingSeconds;	//残り時間ボーナスの計算式に表示する秒数
	CScore* m_pScoreTimeBonus;
	CScore* m_pScoreAlertCount;
	CScore* m_pScoreAlertCountFormula;	//警戒ペナルティの計算式に表示する回数
	CScore* m_pScoreItemCount;
	CScore* m_pScoreChipBonus;
	CScore* m_pScoreAlertPenalty;
	CScore* m_pScoreFinalScore;
};

#endif
