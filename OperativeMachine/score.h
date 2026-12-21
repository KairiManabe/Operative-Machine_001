//=============================================================================
// 
// スコア[score.h]
// Author : 眞鍋快陸
// 
//=============================================================================
#ifndef _SCORE_H_
#define _SCORE_H_

//インクルードファイル---------------------------------------------------------
#include "main.h"
#include "object.h"

//マクロ定義-------------------------------------------------------------------
#define NUM_SCORE			(8)			//スコアの桁数

//前方宣言---------------------------------------------------------------------
class CNumber;

//タイマークラス---------------------------------------------------------------
class CScore :public CObject
{
public:
	CScore(int nPriority = 5);
	~CScore();

	static CScore* Create(D3DXVECTOR3 pos, D3DXVECTOR3 size, D3DXCOLOR col, int nInterval, int nNum);

	HRESULT Init(D3DXVECTOR3 pos, D3DXVECTOR3 size);
	void Uninit(void);
	void Update(void);
	void Draw(void);

	void SetPosition(const D3DXVECTOR3 pos) { m_pos = pos; }
	void SetSize(const D3DXVECTOR3 size, int nInterval) { m_size = size; m_nInterval = nInterval; }
	void SetColor(const D3DXCOLOR col) { m_col = col; }

	static void ResetScore(void) { m_nScoreKGI = 0; m_nScore = 0; }
	static int GetScore(void) { return m_nScoreKGI; }
	static int GetCounterAdd(void) { return m_nCounter; }

	D3DXVECTOR3 GetPosition(void) { return m_pos; }
	D3DXVECTOR3 GetSize(void) { return D3DXVECTOR3(0, 0, 0); }
	void AddScore(const int nScore);
	void SetScore(int nScore);
	static void RastAdd(void) { m_nScoreKGI += m_nSubMemo; m_nSubMemo = 0; }
private:
	CNumber* m_apNumber[NUM_SCORE];
	D3DXVECTOR3 m_pos;		//位置
	D3DXVECTOR3 m_size;		//サイズ
	D3DXCOLOR m_col;		//色
	int m_nInterval;		//数字の数
	int m_nNumber;			//数字の数
	int m_nLocalScore;      //このインスタンス固有のスコア
	bool m_bUseLocal;       //固有のスコアを使うかどうか

//カウンター目標値(スコアが加算されるとここに保存その目標値に向かって数値を徐々に加算する演出)
	static int m_nScoreKGI;
	static int m_nScoreKGIOld;
	static int m_nScore;	//カウンター目標値に向けて加算していく値
	static int m_nCounter;	//スコアを加算した回数

	static int m_nSubMemo;	//マイナスをメモしておく
};

#endif