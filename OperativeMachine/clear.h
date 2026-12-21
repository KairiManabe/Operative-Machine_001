//=============================================================================
//
// クリア・集計処理[clear.h]
// Author : 眞鍋快陸
//
//=============================================================================
#ifndef _CLEAR_H_
#define _CLEAR_H_

//インクルードファイル---------------------------------------------------------
#include "scene.h"

//前方宣言---------------------------------------------------------------------
class CPlayer;
class CObjectX;
class CObject3D;
class CScore;

//クリア画面クラス-------------------------------------------------------------
class CClear : public CScene
{
public:
	CClear();
	~CClear();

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

	int m_nTallyTransitionFrame;	//集計画面へ移行するまでのフレーム数
	bool m_bTallyTransitionStarted;	//集計画面への移行開始フラグ

	//クリア画面の共通2D背景を生成する。
	void CreateClearBackground(void);

	//既存のCLEAR文字テクスチャを背景の手前に生成する。
	void CreateClearMessage(void);
};

//集計画面クラス---------------------------------------------------------------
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
	//計算式の種類。配列の添字として使用する。
	enum FORMULA_TYPE
	{
		FORMULA_TIME = 0,	//残り時間ボーナスの計算式
		FORMULA_CHIP,		//データチップボーナスの計算式
		FORMULA_ALERT,		//警戒ペナルティの計算式
		FORMULA_MAX
	};

	//各計算式に表示する「×の前の数値」と「倍率」を一組で管理する
	struct FORMULA_DISPLAY
	{
		CScore* pCount;			//秒数、または1を表示する数字オブジェクト
		CScore* pMultiplier;	//マクロで指定した倍率を表示する数字オブジェクト
	};

	//集計結果・演出の計算に使用する値。
	int m_nClearTime;			//クリアまでにかかった秒数
	int m_nAlertCount;			//警戒された回数
	int m_nItemCount;			//取得したデータチップ数
	int m_nChipBonus;			//データチップボーナス
	int m_nTimeBonus;			//残り時間ボーナス
	int m_nAlertPenalty;		//警戒ペナルティ
	int m_nFinalScore;			//最終スコア

	//カウントアップ演出中に画面へ表示する値。
	int m_nShownTimeBonus;		//表示中の残り時間ボーナス
	int m_nShownChipBonus;		//表示中のデータチップボーナス
	int m_nShownAlertPenalty;	//表示中の警戒ペナルティ
	int m_nShownFinalScore;		//表示中の最終スコア
	int m_nAnimationFrame;		//数値カウントアップの経過フレーム
	bool m_bTransitionStarted;	//リザルトへの遷移開始フラグ

	//集計結果として画面に表示する数値オブジェクト。
	CScore* m_pScoreClearTime;
	CScore* m_pScoreTimeBonus;
	CScore* m_pScoreAlertCount;
	CScore* m_pScoreItemCount;
	CScore* m_pScoreChipBonus;
	CScore* m_pScoreAlertPenalty;
	CScore* m_pScoreFinalScore;

	//時間・チップ・警戒の計算式表示。各種類の数値と倍率を一組で持つ。
	FORMULA_DISPLAY m_Formula[FORMULA_MAX];

	//ゲーム中の記録を取得し、各ボーナス・ペナルティ・最終スコアを計算
	void InitializeTallyData(void);

	//制限時間からクリア時間を引き、0秒以上の残り秒数を返す
	int GetRemainingSeconds(void) const;

	//タイトル・項目名・固定文字などのテクスチャを生成
	void CreateTallyLabels(void);

	//×、POINT、「個」「回」など計算式の固定表示素材を生成
	void CreateFormulaDecorations(void);

	//計算式3種類の数値・倍率オブジェクトを配列で生成
	void CreateFormulaScores(void);

	//クリアタイムやボーナスなど、集計結果の数値オブジェクトを生成
	void CreateResultScores(void);

	//各数値オブジェクトに初期表示値を設定
	void InitializeScores(void);

	//残り秒数と倍率マクロを使って、計算式の数値と倍率を一括更新
	void SetFormulaScores(int nRemainingSeconds);

	//カウントアップ演出の経過フレームと補間表示値を更新
	void UpdateAnimation(void);

	//現在のカウントアップ値と計算式の値を各CScoreへ反映
	void UpdateScores(void);
};

#endif
