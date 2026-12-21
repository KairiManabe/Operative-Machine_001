//=============================================================================
// 
// スコア[score.cpp]
// Author : 眞鍋快陸
// 
//=============================================================================

//インクルードファイル---------------------------------------------------------
#include "score.h"
#include "number.h"
#include "color.h"
#include "manager.h"

//静的メンバ変数宣言-----------------------------------------------------------
int CScore::m_nScoreKGI = 0;
int CScore::m_nScoreKGIOld = 0;
int CScore::m_nScore = 0;		//静的メンバ変数にして適宜初期化
int CScore::m_nCounter = 0;
int CScore::m_nSubMemo = 0;

//=============================================================================
//コンストラクタオーバーロード
CScore::CScore(int nPriority) :CObject(nPriority)
{
	//値をクリア(初期化)
	memset(&m_apNumber[0], 0, sizeof(m_apNumber));
	m_pos = D3DXVECTOR3(0.0f, 0.0f, 0.0f);
	m_col = COLOR_THIN_ORANGE;
	m_nNumber = 0;
	m_nScore = 0;

	m_nLocalScore = 0;
	m_bUseLocal = false;
}

//=============================================================================
//デストラクタ
CScore::~CScore()
{
}

//=============================================================================
//タイマーの生成処理
CScore* CScore::Create(D3DXVECTOR3 pos, D3DXVECTOR3 size, D3DXCOLOR col, int nInterval, int nNum)
{
	//プレイヤー
	CScore* pScore = NULL;

	if (pScore == NULL)
	{
		//弾生成
		pScore = new CScore;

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
//オブジェクトの初期化
HRESULT CScore::Init(D3DXVECTOR3 pos, D3DXVECTOR3 size)
{
	for (int nCntNum = 0; nCntNum < m_nNumber; nCntNum++)
	{//桁数分回す
		if (m_apNumber[nCntNum] == NULL)
		{//ナンバーを生成
			m_apNumber[nCntNum] = CNumber::Create(m_pos, m_size, m_nInterval, nCntNum);
		}
	}

	return S_OK;
}

//=============================================================================
//オブジェクトの終了
void CScore::Uninit(void)
{
	for (int nCntNum = 0; nCntNum < m_nNumber; nCntNum++)
	{//桁数分回す
		if (m_apNumber[nCntNum] != NULL)
		{//ナンバーの終了処理
			m_apNumber[nCntNum]->Uninit();
		}
	}

	//破棄
	CObject::Release();
}

//=============================================================================
//オブジェクトの更新
void CScore::Update(void)
{
	int aTexU[NUM_SCORE];	//各桁の数字を格納
	int nDisplayScore = 0;	//実際に画面表示の計算に使う値

	if (m_bUseLocal)
	{
		//SetScoreされた場合は固有のスコアを使用する
		nDisplayScore = m_nLocalScore;
	}
	else
	{
		//スコアを目標値(確定しているスコア)に向けて加算して一桁ずつ増えているようにする計算
		float fDiff = (float)(m_nScoreKGI - m_nScore);
		float fAdd = fDiff / 10.0f;

		if (m_nScoreKGI != m_nScore)
		{
			if (m_nScoreKGI >= m_nScore && fAdd >= 1.0f)
			{//一応目標値を超えたら、かつfAdd(加算値)が1以下なら
				m_nScore += (int)fAdd;
			}
			else
			{//もしfAddが小さすぎて加算できなくなったら目標値を代入
				m_nScore = m_nScoreKGI;
			}
		}
		nDisplayScore = m_nScore;
	}

	aTexU[0] = nDisplayScore % 100000000 / 10000000;
	aTexU[1] = nDisplayScore % 10000000 / 1000000;
	aTexU[2] = nDisplayScore % 1000000 / 100000;
	aTexU[3] = nDisplayScore % 100000 / 10000;
	aTexU[4] = nDisplayScore % 10000 / 1000;
	aTexU[5] = nDisplayScore % 1000 / 100;
	aTexU[6] = nDisplayScore % 100 / 10;
	aTexU[7] = nDisplayScore % 10 / 1;

	for (int nCntNum = 0; nCntNum < m_nNumber; nCntNum++)
	{
		if (m_apNumber[nCntNum] != NULL)
		{
			m_apNumber[nCntNum]->SetPosition(m_pos);
			m_apNumber[nCntNum]->SetSize(m_size, m_nInterval);
			m_apNumber[nCntNum]->SetNumber(aTexU[nCntNum]);
			m_apNumber[nCntNum]->SetColor(m_col);
			m_apNumber[nCntNum]->Update();
		}
	}

	m_nScoreKGIOld = m_nScoreKGI;
}

//=============================================================================
//オブジェクトの描画
void CScore::Draw(void)
{
	for (int nCntNum = 0; nCntNum < m_nNumber; nCntNum++)
	{//桁数分回す
		m_apNumber[nCntNum]->Draw();
	}
}

//=============================================================================
//スコアの設定処理
void CScore::AddScore(int nScore)
{
	if (m_nScoreKGI == 0 && nScore < 0)
	{
		m_nSubMemo = nScore;
	}
	else
	{
		m_nScoreKGI += nScore;
	}

	if (m_nScoreKGI <= 0)
	{
		m_nScoreKGI = 0;
	}
	m_nCounter++;
}

//=============================================================================
//スコアの設定(result用)
void CScore::SetScore(int nScore)
{
	m_nLocalScore = nScore;
	m_bUseLocal = true; // 個別表示フラグをONにする
}