//=============================================================================
// 
// クリア処理[clear.cpp]
// Author : 眞鍋快陸
// 
//=============================================================================

//インクルードファイル---------------------------------------------------------
#include "clear.h"

#include "renderer.h"
#include "manager.h"
#include "color.h"
#include "debugproc.h"
#include "input.h"
#include "fade.h"

#include "camera.h"
#include "textureUI.h"
#include "player.h"
#include "object2D.h"
#include "object3D.h"
#include "objectX.h"
#include "game.h"
#include "score.h"
#include "number.h"

//マクロ定義-------------------------------------------------------------------
#define SIZE_MINI		(D3DXVECTOR3(100.0f, 0.0f, 100.0f))
#define SIZE_NORMAL		(D3DXVECTOR3(300.0f, 0.0f, 300.0f))
#define TALLY_CLEAR_WAIT_FRAMES	(90)	//クリア演出を表示するフレーム数
#define TALLY_ANIMATION_FRAMES	(100)	//集計数値のカウントアップ時間
#define GAME_CLEAR_TIME_LIMIT	(180)	//制限時間(3分)
#define GAME_TIME_BONUS_PER_SECOND	(100)	//残り時間1秒あたりのボーナス
#define GAME_ALERT_PENALTY_SCORE	(500)	//警戒1回あたりのペナルティ
#define GAME_CHIP_BONUS_SCORE_PER_ITEM	(500)	//データチップ1個あたりのボーナス

//静的メンバ変数宣言-----------------------------------------------------------
CPlayer* CClear::m_pPlayer = NULL;
CObjectX* CClear::m_pObjectX = NULL;
CObject3D* CClear::m_pObject3D[256] = {};

//=============================================================================
//コンストラクタ
CClear::CClear() :CScene(CScene::MODE_CLEAR)
{
	m_nTallyTransitionFrame = 0;
	m_bTallyTransitionStarted = false;
}

//=============================================================================
//デストラクタ
CClear::~CClear()
{
}

//=============================================================================
//初期化
void CClear::Init(void)
{
	m_nTallyTransitionFrame = 0;
	m_bTallyTransitionStarted = false;

	//カメラ情報の初期化
	CManager::GetCamera()->SetAll(D3DXVECTOR3(0.0f, CAMERA_ANGLE_PY, -700.0f - CAMERA_ANGLE_PZ),
		D3DXVECTOR3(0.0f, 30.0f, -950.0f),
		D3DXVECTOR3(0.0f, 1.0f, 0.0f),
		D3DXVECTOR3(0.0f, 0.0f, 0.0f));

	//各テクスチャの生成=========================
	CObject3D::Load();

	for (int nCntField = 0; nCntField < 2; nCntField++)
	{//床
		m_pObject3D[nCntField] = CObject3D::Create(D3DXVECTOR3(SIZE_MINI.x * nCntField, 0.0f, 0.0f), D3DXVECTOR3(0.0f, D3DX_PI / 2.0f, 0.0f), SIZE_NORMAL);
	}

	//クリアUI表示
	CTextureUI::Create("data\\TEXTURE\\UI\\clear000.png", D3DXVECTOR3(240.0f, 210.0f, 0.0f), D3DXVECTOR3(880.0f, 100.0f, 0.0f), COLOR_NORMAL);

	//プレイヤーの生成
	m_pPlayer = CPlayer::Create(D3DXVECTOR3(0.0f, 0.0f, 0.0f), D3DXVECTOR3(0.0f, 0.0f, 0.0f));
}

//=============================================================================
//終了
void CClear::Uninit(void)
{
	//すべて破棄
	CObject::ReleaseAll();

	//各テクスチャの破棄=========================
	CObject3D::Unload();
	m_pPlayer = NULL;
	m_pObjectX = NULL;
	for (int nCntObject3D = 0; nCntObject3D < 256; nCntObject3D++)
	{
		m_pObject3D[nCntObject3D] = NULL;
	}
}

//=============================================================================
//更新
void CClear::Update(void)
{
	CInputKeyboard* pInputKey = CManager::GetInputKeyboard();
	CInputJoypad* pInputJoy = CManager::GetInputJoypad();
	CFade* pFade = CManager::GetFade();

	if (m_bTallyTransitionStarted == true || CManager::GetFadePause() == true)
	{
		return;
	}

	if (pFade == NULL)
	{
		return;
	}

	++m_nTallyTransitionFrame;

	const bool bSkip =
		(pInputKey != NULL && pInputKey->GetTrigger(DIK_RETURN) == true) ||
		(pInputJoy != NULL && pInputJoy->GetTrigger(JOYKEY_A) == true);

	if (bSkip == true || m_nTallyTransitionFrame >= TALLY_CLEAR_WAIT_FRAMES)
	{
		m_bTallyTransitionStarted = true;
		pFade->SetFade(CScene::MODE_TALLY);
	}
}

//=============================================================================
//描画
void CClear::Draw(void)
{
}

//=============================================================================
//コンストラクタ
CTally::CTally() :CScene(CScene::MODE_TALLY)
{
	m_nClearTime = 0;
	m_nAlertCount = 0;
	m_nItemCount = 0;
	m_nChipBonus = 0;

	m_nTimeBonus = 0;
	m_nAlertPenalty = 0;
	m_nFinalScore = 0;
	m_nShownTimeBonus = 0;
	m_nShownChipBonus = 0;

	m_nShownAlertPenalty = 0;
	m_nShownFinalScore = 0;
	m_nAnimationFrame = 0;
	m_bTransitionStarted = false;
	m_pScoreClearTime = NULL;
	m_pScoreRemainingSeconds = NULL;
	m_pScoreTimeBonus = NULL;
	m_pScoreAlertCount = NULL;
	m_pScoreAlertCountFormula = NULL;
	m_pScoreItemCount = NULL;
	m_pScoreChipBonus = NULL;

	m_pScoreAlertPenalty = NULL;
	m_pScoreFinalScore = NULL;
}

//=============================================================================
//デストラクタ
CTally::~CTally()
{
}

//=============================================================================
//集計画面の初期化
void CTally::Init(void)
{
	//ゲーム中に記録したクリア時間と警戒回数を取得する。
	m_nClearTime = CGame::GetClearTime();
	m_nAlertCount = CGame::GetAlertCount();
	m_nItemCount = CGame::GetClearItemCount();

	int nRemainingSeconds = GAME_CLEAR_TIME_LIMIT - m_nClearTime;
	if (nRemainingSeconds < 0)
	{
		nRemainingSeconds = 0;
	}

	//残り時間を得点化し、警戒された回数分のペナルティを差し引く。
	m_nTimeBonus = nRemainingSeconds * GAME_TIME_BONUS_PER_SECOND;
	m_nAlertPenalty = m_nAlertCount * GAME_ALERT_PENALTY_SCORE;
	m_nChipBonus = m_nItemCount * GAME_CHIP_BONUS_SCORE_PER_ITEM;

	//残り時間ボーナスとデータチップボーナスを加算し、警戒ペナルティを差し引く。
	m_nFinalScore = m_nTimeBonus + m_nChipBonus - m_nAlertPenalty;
	if (m_nFinalScore < 0)
	{
		m_nFinalScore = 0;
	}

	m_nShownTimeBonus = 0;
	m_nShownChipBonus = 0;
	m_nShownAlertPenalty = 0;
	m_nShownFinalScore = 0;
	m_nAnimationFrame = 0;
	m_bTransitionStarted = false;

	//ゲーム終了時にCNumber::Unload()されているため、ここで数字テクスチャを再登録する。
	CNumber::Load();

	//背景と項目名はCTextureUI、数値は既存のCScore/CNumberで表示する。
	//背景を先に生成し、項目名を生成してから数値を生成する。
	CTextureUI::Create("data\\TEXTURE\\UI\\tally_bg001.png",
		D3DXVECTOR3(0.0f, 0.0f, 0.0f), D3DXVECTOR3(1280.0f, 720.0f, 0.0f), COLOR_NORMAL);

	//集計結果の項目名テクスチャ

	CTextureUI::Create("data\\TEXTURE\\UI\\tally_title.png",
		D3DXVECTOR3(170.0f, 25.0f, 0.0f), D3DXVECTOR3(310.0f, 78.0f, 0.0f), COLOR_NORMAL);
	CTextureUI::Create("data\\TEXTURE\\UI\\tally_cleartime.png",
		D3DXVECTOR3(175.0f, 112.0f, 0.0f), D3DXVECTOR3(232.0f, 56.0f, 0.0f), COLOR_NORMAL);
	CTextureUI::Create("data\\TEXTURE\\UI\\tally_time_prefix.png",
		D3DXVECTOR3(205.0f, 168.0f, 0.0f), D3DXVECTOR3(91.0f, 26.0f, 0.0f), COLOR_NORMAL);
	CTextureUI::Create("data\\TEXTURE\\UI\\tally_time_suffix.png",
		D3DXVECTOR3(368.0f, 168.0f, 0.0f), D3DXVECTOR3(179.0f, 24.0f, 0.0f), COLOR_NORMAL);

	CTextureUI::Create("data\\TEXTURE\\UI\\tally_timebonus.png",
		D3DXVECTOR3(175.0f, 206.0f, 0.0f), D3DXVECTOR3(295.0f, 46.0f, 0.0f), COLOR_NORMAL);

	CTextureUI::Create("data\\TEXTURE\\UI\\data_chip_label.png",
		D3DXVECTOR3(175.0f, 270.0f, 0.0f), D3DXVECTOR3(231.0f, 45.0f, 0.0f), COLOR_NORMAL);
	CTextureUI::Create("data\\TEXTURE\\UI\\tally_unit_chip.png",
		D3DXVECTOR3(1082.0f, 276.0f, 0.0f), D3DXVECTOR3(26.0f, 36.0f, 0.0f), COLOR_NORMAL);
	CTextureUI::Create("data\\TEXTURE\\UI\\tally_chip_formula_label.png",
		D3DXVECTOR3(205.0f, 318.0f, 0.0f), D3DXVECTOR3(100.0f, 27.0f, 0.0f), COLOR_NORMAL);
	CTextureUI::Create("data\\TEXTURE\\UI\\tally_chip_formula.png",
		D3DXVECTOR3(330.0f, 318.0f, 0.0f), D3DXVECTOR3(230.0f, 24.0f, 0.0f), COLOR_NORMAL);

	CTextureUI::Create("data\\TEXTURE\\UI\\tally_chipbonus.png",
		D3DXVECTOR3(175.0f, 356.0f, 0.0f), D3DXVECTOR3(343.0f, 44.0f, 0.0f), COLOR_NORMAL);

	CTextureUI::Create("data\\TEXTURE\\UI\\tally_vigilance.png",
		D3DXVECTOR3(175.0f, 422.0f, 0.0f), D3DXVECTOR3(162.0f, 43.0f, 0.0f), COLOR_NORMAL);
	CTextureUI::Create("data\\TEXTURE\\UI\\tally_unit_alert.png",
		D3DXVECTOR3(1078.0f, 424.0f, 0.0f), D3DXVECTOR3(24.0f, 36.0f, 0.0f), COLOR_NORMAL);
	CTextureUI::Create("data\\TEXTURE\\UI\\tally_alert_formula_label.png",
		D3DXVECTOR3(205.0f, 468.0f, 0.0f), D3DXVECTOR3(161.0f, 26.0f, 0.0f), COLOR_NORMAL);
	CTextureUI::Create("data\\TEXTURE\\UI\\tally_alert_formula_suffix.png",
		D3DXVECTOR3(425.0f, 468.0f, 0.0f), D3DXVECTOR3(161.0f, 23.0f, 0.0f), COLOR_NORMAL);

	CTextureUI::Create("data\\TEXTURE\\UI\\tally_penalty.png",
		D3DXVECTOR3(175.0f, 505.0f, 0.0f), D3DXVECTOR3(189.0f, 47.0f, 0.0f), COLOR_NORMAL);
	CTextureUI::Create("data\\TEXTURE\\UI\\tally_finalscore.png",
		D3DXVECTOR3(175.0f, 578.0f, 0.0f), D3DXVECTOR3(361.0f, 59.0f, 0.0f), COLOR_NORMAL);
	CTextureUI::Create("data\\TEXTURE\\UI\\tally_colon.png",
		D3DXVECTOR3(1026.0f, 124.0f, 0.0f), D3DXVECTOR3(8.0f, 44.0f, 0.0f), COLOR_NORMAL);

	//クリアタイムは4桁の「分秒」表示にし、コロンを画像で重ねる。
	//CScore/CNumber側は変更せず、4桁分だけ生成する。
	m_pScoreClearTime = CScore::Create(
		D3DXVECTOR3(946.0f, 114.0f, 0.0f), D3DXVECTOR3(33.0f, 52.0f, 0.0f), COLOR_NORMAL, -44, 4);

	//残り時間ボーナスの計算式に表示する秒数
	m_pScoreRemainingSeconds = CScore::Create(
		D3DXVECTOR3(310.0f, 168.0f, 0.0f), D3DXVECTOR3(18.0f, 27.0f, 0.0f), COLOR_NORMAL, -20, 3);

	//残り時間ボーナスの数値
	m_pScoreTimeBonus = CScore::Create(
		D3DXVECTOR3(827.0f, 205.0f, 0.0f), D3DXVECTOR3(32.0f, 50.0f, 0.0f), COLOR_NORMAL, -36, 8);

	//データチップ取得数と、取得数×500点のボーナス
	m_pScoreItemCount = CScore::Create(
		D3DXVECTOR3(975.0f, 271.0f, 0.0f), D3DXVECTOR3(31.0f, 44.0f, 0.0f), COLOR_NORMAL, -36, 3);
	m_pScoreChipBonus = CScore::Create(
		D3DXVECTOR3(827.0f, 355.0f, 0.0f), D3DXVECTOR3(32.0f, 50.0f, 0.0f), COLOR_NORMAL, -36, 8);

	//警戒された回数とペナルティ
	m_pScoreAlertCount = CScore::Create(
		D3DXVECTOR3(922.0f, 421.0f, 0.0f), D3DXVECTOR3(25.0f, 38.0f, 0.0f), COLOR_NORMAL, -30, 5);
	m_pScoreAlertCountFormula = CScore::Create(
		D3DXVECTOR3(375.0f, 469.0f, 0.0f), D3DXVECTOR3(14.0f, 25.0f, 0.0f), COLOR_NORMAL, -17, 3);
	m_pScoreAlertPenalty = CScore::Create(
		D3DXVECTOR3(860.0f, 502.0f, 0.0f), D3DXVECTOR3(28.0f, 43.0f, 0.0f), COLOR_NORMAL, -32, 8);

	//最終スコア
	m_pScoreFinalScore = CScore::Create(
		D3DXVECTOR3(738.0f, 575.0f, 0.0f), D3DXVECTOR3(44.0f, 63.0f, 0.0f), COLOR_NORMAL, -49, 8);

	//表示用の個別スコアを初期化する。

	if (m_pScoreClearTime != NULL)
	{
		const int nMinutes = nRemainingSeconds / 60;
		const int nSeconds = nRemainingSeconds % 60;
		const int nTimeDigits = (nMinutes * 100 + nSeconds) * 10000;
		m_pScoreClearTime->SetScore(nTimeDigits);
	}
	if (m_pScoreRemainingSeconds != NULL) m_pScoreRemainingSeconds->SetScore(nRemainingSeconds * 100000);
	if (m_pScoreTimeBonus != NULL) m_pScoreTimeBonus->SetScore(0);
	if (m_pScoreItemCount != NULL) m_pScoreItemCount->SetScore(m_nItemCount * 100000);
	if (m_pScoreChipBonus != NULL) m_pScoreChipBonus->SetScore(0);
	if (m_pScoreAlertCount != NULL) m_pScoreAlertCount->SetScore(m_nAlertCount * 1000);
	if (m_pScoreAlertCountFormula != NULL) m_pScoreAlertCountFormula->SetScore(m_nAlertCount * 100000);
	if (m_pScoreAlertPenalty != NULL) m_pScoreAlertPenalty->SetScore(0);
	if (m_pScoreFinalScore != NULL)
	{
		//CResultがCScore::GetScore()でランキング送信するため、最終スコアを共通スコアへ設定する。
		CScore::ResetScore();
		m_pScoreFinalScore->AddScore(m_nFinalScore);
		m_pScoreFinalScore->SetScore(0);
	}
	else
	{
		CScore::ResetScore();
	}
}

//=============================================================================
//集計画面の終了
void CTally::Uninit(void)
{
	//集計画面で生成した背景・項目名・数値オブジェクトをすべて破棄する。
	CObject::ReleaseAll();

	m_pScoreClearTime = NULL;
	m_pScoreRemainingSeconds = NULL;
	m_pScoreTimeBonus = NULL;
	m_pScoreAlertCount = NULL;
	m_pScoreAlertCountFormula = NULL;
	m_pScoreItemCount = NULL;
	m_pScoreChipBonus = NULL;

	m_pScoreAlertPenalty = NULL;
	m_pScoreFinalScore = NULL;

	//CResultでもCNumberを使うため、ここではCNumber::Unload()しない。
}

//=============================================================================
//集計数値のカウントアップとリザルトへの遷移
void CTally::Update(void)
{
	if (m_bTransitionStarted == true || CManager::GetFadePause() == true)
	{
		return;
	}

	if (m_nAnimationFrame < TALLY_ANIMATION_FRAMES)
	{
		++m_nAnimationFrame;
		const float fRate = (float)m_nAnimationFrame / (float)TALLY_ANIMATION_FRAMES;
		m_nShownTimeBonus = (int)((float)m_nTimeBonus * fRate);
		m_nShownChipBonus = (int)((float)m_nChipBonus * fRate);
		m_nShownAlertPenalty = (int)((float)m_nAlertPenalty * fRate);
		m_nShownFinalScore = (int)((float)m_nFinalScore * fRate);
	}
	else
	{
		m_nShownTimeBonus = m_nTimeBonus;
		m_nShownChipBonus = m_nChipBonus;
		m_nShownAlertPenalty = m_nAlertPenalty;
		m_nShownFinalScore = m_nFinalScore;
	}

	//CScoreへ現在の表示値を渡す。数字の更新・描画は既存のCNumberが行う。
	int nRemainingSeconds = GAME_CLEAR_TIME_LIMIT - m_nClearTime;
	if (nRemainingSeconds < 0) nRemainingSeconds = 0;
	if (m_pScoreRemainingSeconds != NULL) m_pScoreRemainingSeconds->SetScore(nRemainingSeconds * 100000);
	if (m_pScoreTimeBonus != NULL) m_pScoreTimeBonus->SetScore(m_nShownTimeBonus);
	if (m_pScoreItemCount != NULL) m_pScoreItemCount->SetScore(m_nItemCount * 100000);
	if (m_pScoreChipBonus != NULL) m_pScoreChipBonus->SetScore(m_nShownChipBonus);
	if (m_pScoreAlertCount != NULL) m_pScoreAlertCount->SetScore(m_nAlertCount * 1000);
	if (m_pScoreAlertCountFormula != NULL) m_pScoreAlertCountFormula->SetScore(m_nAlertCount * 100000);
	if (m_pScoreAlertPenalty != NULL) m_pScoreAlertPenalty->SetScore(m_nShownAlertPenalty);
	if (m_pScoreFinalScore != NULL) m_pScoreFinalScore->SetScore(m_nShownFinalScore);

	if (m_nAnimationFrame >= TALLY_ANIMATION_FRAMES)
	{
		CInputKeyboard* pInputKey = CManager::GetInputKeyboard();
		CInputJoypad* pInputJoy = CManager::GetInputJoypad();
		const bool bConfirm =
			(pInputKey != NULL && pInputKey->GetTrigger(DIK_RETURN) == true) ||
			(pInputJoy != NULL && pInputJoy->GetTrigger(JOYKEY_A) == true);

		if (bConfirm == true)
		{
			CFade* pFade = CManager::GetFade();
			if (pFade != NULL)
			{
				m_bTransitionStarted = true;
				pFade->SetFade(CScene::MODE_RESULT);
			}
		}
	}
}

//=============================================================================
//集計画面の描画
void CTally::Draw(void)
{
	//背景・項目名・数値はCObject::DrawAll()で描画する。
}
