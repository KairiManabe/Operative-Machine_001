//=============================================================================
// 
// コンボ表示処理[combo.h]
// Author : 眞鍋快陸
// 
//=============================================================================
#ifndef _COMBO_H_
#define _COMBO_H_

//インクルードファイル---------------------------------------------------------
#include "main.h"
#include "object.h"

//マクロ定義-------------------------------------------------------------------
#define NUM_COMBO			(2)			//スコアの桁数

//前方宣言---------------------------------------------------------------------
class CNumber;
class CTextureUI;

//タイマークラス---------------------------------------------------------------
class CCombo :public CObject
{
public:
	CCombo(int nPriority = 6);
	~CCombo();

	//リアクションの種類
	enum STATE
	{
		STATE_NONE = 0,	// 通常
		STATE_DANGER,	// 人間巻き込み（赤点滅＋大振動）
		STATE_RESET,	
	};

	void SetReaction(STATE state); //リアクション開始関数

	static CCombo* Create(D3DXVECTOR3 pos, D3DXVECTOR3 size, D3DXCOLOR col,int nInterval, int nNum);

	HRESULT Init(D3DXVECTOR3 pos, D3DXVECTOR3 size);
	void Uninit(void);
	void Update(void);
	void Draw(void);

	void StartShake(int nFrames = 15); //振動スタート関数（フレーム数指定）

	void SetPosition(const D3DXVECTOR3 pos) { m_pos = pos; }
	void SetSize(const D3DXVECTOR3 size, int nInterval) { m_size = size; m_nInterval = nInterval; }
	void SetColor(const D3DXCOLOR col) { m_col = col; }
	D3DXVECTOR3 GetPosition(void) { return m_pos; }
	D3DXVECTOR3 GetSize(void) { return m_size; }
	D3DXCOLOR GetColor(void) { return m_col; }
	void SetCombo(int nCombo);
private:
	CNumber* m_apNumber[NUM_COMBO];
	CTextureUI* m_pTexUI;
	D3DXVECTOR3 m_pos;		//位置
	D3DXVECTOR3 m_size;		//サイズ
	D3DXCOLOR m_col;		//色
	int m_nInterval;		//数字の数
	int m_nNumber;			//数字の数
	int m_nCombo;			//カウンター
	int m_nShakeTimer; // 振動タイマー
	D3DXVECTOR3 m_posBase;     // 元の位置保持用
};

#endif