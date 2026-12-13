//=============================================================================
// 
// コンボ表示[combo.cpp]
// Author : 眞鍋快陸
// 
//=============================================================================

//インクルードファイル---------------------------------------------------------
#include "combo.h"
#include "number.h"
#include "color.h"
#include "manager.h"
#include "textureUI.h"

//=============================================================================
//コンストラクタオーバーロード
CCombo::CCombo(int nPriority) :CObject(nPriority)
{
	//値をクリア(初期化)
	memset(&m_apNumber[0], 0, sizeof(m_apNumber));
	m_pTexUI = NULL;
	m_pos = D3DXVECTOR3(0.0f, 0.0f, 0.0f);
	m_col = COLOR_THIN_ORANGE;
	m_nCombo = 0;
	m_nNumber = 0;

	m_posBase = m_pos;     //元の位置を保持
	m_nShakeTimer = 0;
}

//=============================================================================
//デストラクタ
CCombo::~CCombo()
{
}

//=============================================================================
//コンボ表示の生成処理
CCombo* CCombo::Create(D3DXVECTOR3 pos, D3DXVECTOR3 size, D3DXCOLOR col, int nInterval, int nNum)
{
	//プレイヤー
	CCombo* pScore = NULL;

	if (pScore == NULL)
	{
		//弾生成
		pScore = new CCombo;

		if (pScore != NULL)
		{
			//pos
			pScore->m_pos = pos;

			//サイズを代入
			pScore->m_size = size;

			//色を代入
			pScore->m_col = col;

			//間隔を代入
			pScore->m_nInterval = nInterval;

			//桁数をもらう
			pScore->m_nNumber = nNum;

			//スコアの初期化処理
			pScore->Init(pScore->m_pos, D3DXVECTOR3(0, 0, 0));
		}
	}
	return pScore;
}

//=============================================================================
//コンボ表示初期化
HRESULT CCombo::Init(D3DXVECTOR3 pos, D3DXVECTOR3 size)
{
	m_posBase = m_pos;

	m_posBase = m_pos;

	for (int nCntNum = 0; nCntNum < m_nNumber; nCntNum++)
	{//桁数分回す
		if (m_apNumber[nCntNum] == NULL)
		{//ナンバーを生成
			m_apNumber[nCntNum] = CNumber::Create(m_pos, m_size, m_nInterval, nCntNum);
		}
	}

	m_pTexUI = CTextureUI::Create("data/TEXTURE/UI/combo000.png",
		D3DXVECTOR3(m_pos.x - 30.0f, m_pos.y - 42.0f, m_pos.z),
		D3DXVECTOR3(200.0f, 140.0f, 0.0f), COLOR_NONE);

	return S_OK;
}

//=============================================================================
//コンボ表示終了
void CCombo::Uninit(void)
{
	for (int nCntNum = 0; nCntNum < m_nNumber; nCntNum++)
	{//桁数分回す
		if (m_apNumber[nCntNum] != NULL)
		{
			m_apNumber[nCntNum]->Uninit();
			m_apNumber[nCntNum] = NULL;
		}
	}

	if (m_pTexUI != NULL)
	{//テクスチャUIの終了
		m_pTexUI->Uninit();
		m_pTexUI = NULL;
	}
	
	//破棄
	CObject::Release();
}

//=============================================================================
//コンボ表示更新
void CCombo::Update(void)
{
	D3DXVECTOR3 drawPos = m_posBase;

	//振動処理
	if (m_nShakeTimer > 0)
	{
		m_nShakeTimer--;

		//ランダムに ±6px 揺らす
		float offsetX = (float)((rand() % 13) - 6);
		float offsetY = (float)((rand() % 13) - 6);

		drawPos.x += offsetX;
		drawPos.y += offsetY;
	}

	//桁の更新（drawPos を使用）
	int aTexU[NUM_COMBO];
	aTexU[0] = m_nCombo % 10 / 1;
	aTexU[1] = m_nCombo % 100 / 10;

	for (int nCntNum = 0; nCntNum < m_nNumber; nCntNum++)
	{
		if (m_apNumber[nCntNum] != NULL)
		{
			m_apNumber[nCntNum]->SetPosition(drawPos); //ズレた座標を設定
			m_apNumber[nCntNum]->SetSize(m_size, m_nInterval);
			m_apNumber[nCntNum]->SetNumber(aTexU[nCntNum]);
			m_apNumber[nCntNum]->SetColor(m_col);
			m_apNumber[nCntNum]->Update();
		}
	}

	// 背景UIも同じように揺らす
	if (m_pTexUI != NULL)
	{
		m_pTexUI->SetPosition(D3DXVECTOR3(drawPos.x - 30.0f, drawPos.y - 42.0f, drawPos.z)); //ズレた座標を設定
		m_pTexUI->SetColor(D3DXCOLOR(1.0f, 1.0f, 1.0f, m_col.a));
	}
}

//=============================================================================
//コンボ表示描画
void CCombo::Draw(void)
{
	for (int nCntNum = 0; nCntNum < m_nNumber; nCntNum++)
	{//桁数分回す
		if (m_apNumber[nCntNum] != NULL)
		{
			m_apNumber[nCntNum]->Draw();
		}
	}
}

//=============================================================================
//コンボ表示設定処理
void CCombo::SetCombo(int nCombo)
{//代入するだけ
	m_nCombo = nCombo;
}

//=============================================================================
//リアクションのトリガー
void CCombo::StartShake(int nFrames)
{
	m_nShakeTimer = nFrames; //指定フレーム分だけ振動させる
}