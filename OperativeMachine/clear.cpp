//=============================================================================
// 
// クリア処理[clear.cpp]
// 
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

#include "textureUI.h"
#include "object.h"
#include "game.h"
#include "score.h"
#include "number.h"

//マクロ定義-------------------------------------------------------------------
#define TALLY_CLEAR_WAIT_FRAMES	(90)			//クリア演出を表示するフレーム数
#define TALLY_ANIMATION_FRAMES	(100)			//集計数値のカウントアップ時間
#define GAME_CLEAR_TIME_LIMIT	(180)			//制限時間(3分)
#define GAME_TIME_BONUS_MULTIPLIER	(100)		//残り時間1秒あたりのボーナス倍率
#define GAME_CHIP_BONUS_MULTIPLIER	(500)		//データチップ1個あたりのボーナス倍率
#define GAME_ALERT_PENALTY_MULTIPLIER	(500)	//警戒1回あたりのペナルティ倍率

//静的メンバ変数宣言-----------------------------------------------------------
CPlayer* CClear::m_pPlayer = NULL;
CObjectX* CClear::m_pObjectX = NULL;
CObject3D* CClear::m_pObject3D[256] = {};

//=============================================================================
// CClearのコンストラクタ
CClear::CClear() :CScene(CScene::MODE_CLEAR)
{
	m_nTallyTransitionFrame = 0;
	m_bTallyTransitionStarted = false;
}

//=============================================================================
// CClearのデストラクタ
CClear::~CClear()
{
}

//=============================================================================
// クリア画面の初期化
// 2D背景と既存のCLEAR文字を生成し、集計画面への遷移状態を初期化する。
void CClear::Init(void)
{
	//集計画面へ移るまでの待機時間と遷移フラグを初期化する。
	m_nTallyTransitionFrame = 0;
	m_bTallyTransitionStarted = false;

	//旧来の取得APIとの互換性を保つため、3D関連ポインターをNULLにする。
	m_pPlayer = NULL;
	m_pObjectX = NULL;
	for (int nCntObject3D = 0; nCntObject3D < 256; ++nCntObject3D)
	{
		m_pObject3D[nCntObject3D] = NULL;
	}

	//背景を先に生成し、その手前にCLEAR文字を配置する。
	CreateClearBackground();
	CreateClearMessage();
}

//=============================================================================
// クリア画面の背景生成
// ユーザー指定のHUD画像を画面全体に表示し、クリア画面の共通背景として使用する。
void CClear::CreateClearBackground(void)
{
	CTextureUI::Create("data\\TEXTURE\\UI\\tally_bg000.png",
		D3DXVECTOR3(0.0f, 0.0f, 0.0f),
		D3DXVECTOR3(1280.0f, 720.0f, 0.0f),
		COLOR_NORMAL);
}

//=============================================================================
// クリア画面の文字生成
// 既存のCLEAR文字テクスチャを背景より手前に表示する。
void CClear::CreateClearMessage(void)
{
	CTextureUI::Create("data\\TEXTURE\\UI\\clear000.png",
		D3DXVECTOR3(240.0f, 210.0f, 0.0f),
		D3DXVECTOR3(880.0f, 100.0f, 0.0f),
		COLOR_NORMAL);
}

//=============================================================================
// クリア画面の終了処理
// 生成した2Dオブジェクトを破棄し、旧来の取得API用ポインターをNULLに戻す。
void CClear::Uninit(void)
{
	//背景と文字を含む、クリア画面で生成したオブジェクトをすべて破棄する。
	CObject::ReleaseAll();

	//3Dモデルやプレイヤーは生成していないため、互換用ポインターのみ初期化する。
	m_pPlayer = NULL;
	m_pObjectX = NULL;
	for (int nCntObject3D = 0; nCntObject3D < 256; ++nCntObject3D)
	{
		m_pObject3D[nCntObject3D] = NULL;
	}
}

//=============================================================================
// クリア画面の更新
// 一定時間の経過、または決定入力を検出したらフェードで集計画面へ移動する。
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
// クリア画面の描画
// 背景とCLEAR文字は共通オブジェクト描画に任せるため、個別描画は行わない。
void CClear::Draw(void)
{
}

//=============================================================================
// コンストラクタ
CTally::CTally() :CScene(CScene::MODE_TALLY)
{
	//各種初期化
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
	m_pScoreTimeBonus = NULL;
	m_pScoreAlertCount = NULL;
	m_pScoreItemCount = NULL;
	m_pScoreChipBonus = NULL;
	m_pScoreAlertPenalty = NULL;
	m_pScoreFinalScore = NULL;

	//数値表示をNULL
	for (int nCntFormula = 0; nCntFormula < FORMULA_MAX; ++nCntFormula)
	{
		m_Formula[nCntFormula].pCount = NULL;
		m_Formula[nCntFormula].pMultiplier = NULL;
	}
}

//=============================================================================
// デストラクタ
CTally::~CTally()
{
}

//=============================================================================
// 集計画面の初期化
void CTally::Init(void)
{
	//先に集計値を確定し、画面に必要な数字テクスチャを読み込む
	InitializeTallyData();
	CNumber::Load();

	//最背面に配置する集計HUDの背景テクスチャを生成する
	CTextureUI::Create("data\\TEXTURE\\UI\\tally_bg001.png",
		D3DXVECTOR3(0.0f, 0.0f, 0.0f), D3DXVECTOR3(1280.0f, 720.0f, 0.0f), COLOR_NORMAL);

	//固定文字
	CreateTallyLabels();
	CreateFormulaDecorations();

	//計算式・数値
	CreateFormulaScores();
	CreateResultScores();
	InitializeScores();
}

//=============================================================================
// 集計データの取得と計算
void CTally::InitializeTallyData(void)
{
	m_nClearTime = CGame::GetClearTime();
	m_nAlertCount = CGame::GetAlertCount();
	m_nItemCount = CGame::GetClearItemCount();

	m_nTimeBonus = GetRemainingSeconds() * GAME_TIME_BONUS_MULTIPLIER;
	m_nAlertPenalty = m_nAlertCount * GAME_ALERT_PENALTY_MULTIPLIER;
	m_nChipBonus = m_nItemCount * GAME_CHIP_BONUS_MULTIPLIER;

	//ボーナスを加算して警戒ペナルティを差し引き、最終スコアが負数にならないようにする。
	m_nFinalScore = m_nTimeBonus + m_nChipBonus - m_nAlertPenalty;
	if (m_nFinalScore < 0)
	{
		m_nFinalScore = 0;
	}

	//カウントアップ演出を最初から再生できるように表示値とフレームを初期化する。
	m_nShownTimeBonus = 0;
	m_nShownChipBonus = 0;
	m_nShownAlertPenalty = 0;
	m_nShownFinalScore = 0;
	m_nAnimationFrame = 0;
	m_bTransitionStarted = false;
}

//=============================================================================
// 残り時間の取得
int CTally::GetRemainingSeconds(void) const
{//制限時間からクリア時間を引いて、0秒未満にならない値を返す
	int nRemainingSeconds = GAME_CLEAR_TIME_LIMIT - m_nClearTime;
	if (nRemainingSeconds < 0)
	{
		nRemainingSeconds = 0;
	}
	return nRemainingSeconds;
}

//=============================================================================
// 集計画面の固定文字生成
void CTally::CreateTallyLabels(void)
{//見出し、項目名、単位など、数値が変化しないテクスチャをまとめて生成する
	//集計画面のタイトルとクリアタイム欄
	CTextureUI::Create("data\\TEXTURE\\UI\\tally_title.png",
		D3DXVECTOR3(170.0f, 25.0f, 0.0f), D3DXVECTOR3(310.0f, 78.0f, 0.0f), COLOR_NORMAL);
	CTextureUI::Create("data\\TEXTURE\\UI\\cleartime.png",
		D3DXVECTOR3(175.0f, 112.0f, 0.0f), D3DXVECTOR3(232.0f, 56.0f, 0.0f), COLOR_NORMAL);
	CTextureUI::Create("data\\TEXTURE\\UI\\time_prefix.png",
		D3DXVECTOR3(205.0f, 168.0f, 0.0f), D3DXVECTOR3(91.0f, 26.0f, 0.0f), COLOR_NORMAL);

	//時間ボーナスとデータチップボーナスの見出し
	CTextureUI::Create("data\\TEXTURE\\UI\\timebonus.png",
		D3DXVECTOR3(175.0f, 206.0f, 0.0f), D3DXVECTOR3(295.0f, 46.0f, 0.0f), COLOR_NORMAL);
	CTextureUI::Create("data\\TEXTURE\\UI\\data_chip_label.png",
		D3DXVECTOR3(175.0f, 270.0f, 0.0f), D3DXVECTOR3(231.0f, 45.0f, 0.0f), COLOR_NORMAL);
	CTextureUI::Create("data\\TEXTURE\\UI\\chip_formula_label.png",
		D3DXVECTOR3(205.0f, 318.0f, 0.0f), D3DXVECTOR3(100.0f, 27.0f, 0.0f), COLOR_NORMAL);
	CTextureUI::Create("data\\TEXTURE\\UI\\chipbonus.png",
		D3DXVECTOR3(175.0f, 356.0f, 0.0f), D3DXVECTOR3(343.0f, 44.0f, 0.0f), COLOR_NORMAL);

	//警戒回数、ペナルティ見出し、最終スコア
	CTextureUI::Create("data\\TEXTURE\\UI\\vigilance.png",
		D3DXVECTOR3(175.0f, 422.0f, 0.0f), D3DXVECTOR3(162.0f, 43.0f, 0.0f), COLOR_NORMAL);
	CTextureUI::Create("data\\TEXTURE\\UI\\penalty.png",
		D3DXVECTOR3(205.0f, 468.0f, 0.0f), D3DXVECTOR3(161.0f, 26.0f, 0.0f), COLOR_NORMAL);
	CTextureUI::Create("data\\TEXTURE\\UI\\penalty.png",
		D3DXVECTOR3(175.0f, 505.0f, 0.0f), D3DXVECTOR3(189.0f, 47.0f, 0.0f), COLOR_NORMAL);
	CTextureUI::Create("data\\TEXTURE\\UI\\finalscore.png",
		D3DXVECTOR3(175.0f, 578.0f, 0.0f), D3DXVECTOR3(361.0f, 59.0f, 0.0f), COLOR_NORMAL);

	//クリアタイムの分・秒を区切るコロン
	CTextureUI::Create("data\\TEXTURE\\UI\\colon.png",
		D3DXVECTOR3(1026.0f, 124.0f, 0.0f), D3DXVECTOR3(8.0f, 44.0f, 0.0f), COLOR_NORMAL);
}

//=============================================================================
// 計算式の記号・単位テクスチャ生成
void CTally::CreateFormulaDecorations(void)
{//×、POINT、「個」「回」などの固定文字を生成し、数値部分はCScore側に任せる
	//時間式：残り秒数 × 時間倍率 POINT。
	CTextureUI::Create("data\\TEXTURE\\UI\\multiply.png",
		D3DXVECTOR3(375.0f, 168.0f, 0.0f), D3DXVECTOR3(18.0f, 24.0f, 0.0f), COLOR_NORMAL);
	CTextureUI::Create("data\\TEXTURE\\UI\\point.png",
		D3DXVECTOR3(468.0f, 168.0f, 0.0f), D3DXVECTOR3(64.0f, 25.0f, 0.0f), COLOR_NORMAL);

	//データチップ式：1個 × チップ倍率 POINT。
	//取得数欄の「個」と計算式内の「個」は、同じ既存テクスチャを使う
	CTextureUI::Create("data\\TEXTURE\\UI\\pieces.png",
		D3DXVECTOR3(1082.0f, 276.0f, 0.0f), D3DXVECTOR3(26.0f, 36.0f, 0.0f), COLOR_NORMAL);
	CTextureUI::Create("data\\TEXTURE\\UI\\pieces.png",
		D3DXVECTOR3(361.0f, 318.0f, 0.0f), D3DXVECTOR3(18.0f, 25.0f, 0.0f), COLOR_NORMAL);
	CTextureUI::Create("data\\TEXTURE\\UI\\multiply.png",
		D3DXVECTOR3(386.0f, 318.0f, 0.0f), D3DXVECTOR3(18.0f, 24.0f, 0.0f), COLOR_NORMAL);
	CTextureUI::Create("data\\TEXTURE\\UI\\point.png",
		D3DXVECTOR3(480.0f, 318.0f, 0.0f), D3DXVECTOR3(64.0f, 25.0f, 0.0f), COLOR_NORMAL);

	//警戒式：1回 × 警戒倍率 POINT
	CTextureUI::Create("data\\TEXTURE\\UI\\times.png",
		D3DXVECTOR3(1078.0f, 424.0f, 0.0f), D3DXVECTOR3(24.0f, 36.0f, 0.0f), COLOR_NORMAL);
	CTextureUI::Create("data\\TEXTURE\\UI\\times.png",
		D3DXVECTOR3(425.0f, 468.0f, 0.0f), D3DXVECTOR3(22.0f, 25.0f, 0.0f), COLOR_NORMAL);
	CTextureUI::Create("data\\TEXTURE\\UI\\multiply.png",
		D3DXVECTOR3(452.0f, 468.0f, 0.0f), D3DXVECTOR3(18.0f, 24.0f, 0.0f), COLOR_NORMAL);
	CTextureUI::Create("data\\TEXTURE\\UI\\point.png",
		D3DXVECTOR3(535.0f, 468.0f, 0.0f), D3DXVECTOR3(64.0f, 25.0f, 0.0f), COLOR_NORMAL);
}

//=============================================================================
// 計算式用の数値オブジェクト生成
void CTally::CreateFormulaScores(void)
{//時間・データチップ・警戒の各式について、数値と倍率を構造体配列にまとめて生成する
	//各式の数値位置・サイズ・桁間隔を配列にして、生成処理を共通化する
	const D3DXVECTOR3 aCountPosition[FORMULA_MAX] =
	{
		D3DXVECTOR3(310.0f, 168.0f, 0.0f),
		D3DXVECTOR3(310.0f, 318.0f, 0.0f),
		D3DXVECTOR3(375.0f, 469.0f, 0.0f)
	};
	const D3DXVECTOR3 aCountSize[FORMULA_MAX] =
	{
		D3DXVECTOR3(18.0f, 27.0f, 0.0f),
		D3DXVECTOR3(14.0f, 25.0f, 0.0f),
		D3DXVECTOR3(14.0f, 25.0f, 0.0f)
	};
	const D3DXVECTOR3 aMultiplierPosition[FORMULA_MAX] =
	{
		D3DXVECTOR3(400.0f, 168.0f, 0.0f),
		D3DXVECTOR3(412.0f, 318.0f, 0.0f),
		D3DXVECTOR3(478.0f, 468.0f, 0.0f)
	};
	const D3DXVECTOR3 aMultiplierSize[FORMULA_MAX] =
	{
		D3DXVECTOR3(18.0f, 27.0f, 0.0f),
		D3DXVECTOR3(14.0f, 25.0f, 0.0f),
		D3DXVECTOR3(14.0f, 25.0f, 0.0f)
	};
	const int aInterval[FORMULA_MAX] = { -20, -17, -17 };

	for (int nCntFormula = 0; nCntFormula < FORMULA_MAX; ++nCntFormula)
	{
		m_Formula[nCntFormula].pCount = CScore::Create(
			aCountPosition[nCntFormula], aCountSize[nCntFormula], COLOR_NORMAL,
			aInterval[nCntFormula], 3);
		m_Formula[nCntFormula].pMultiplier = CScore::Create(
			aMultiplierPosition[nCntFormula], aMultiplierSize[nCntFormula], COLOR_NORMAL,
			aInterval[nCntFormula], 3);
	}
}

//=============================================================================
// 結果表示用の数値オブジェクト生成
void CTally::CreateResultScores(void)
{
	//クリアタイムは4桁で表示
	m_pScoreClearTime = CScore::Create(
		D3DXVECTOR3(946.0f, 114.0f, 0.0f), D3DXVECTOR3(33.0f, 52.0f, 0.0f), COLOR_NORMAL, -44, 4);

	//時間ボーナスとデータチップの取得数・ボーナス。
	m_pScoreTimeBonus = CScore::Create(
		D3DXVECTOR3(827.0f, 205.0f, 0.0f), D3DXVECTOR3(32.0f, 50.0f, 0.0f), COLOR_NORMAL, -36, 8);
	m_pScoreItemCount = CScore::Create(
		D3DXVECTOR3(975.0f, 271.0f, 0.0f), D3DXVECTOR3(31.0f, 44.0f, 0.0f), COLOR_NORMAL, -36, 3);
	m_pScoreChipBonus = CScore::Create(
		D3DXVECTOR3(827.0f, 355.0f, 0.0f), D3DXVECTOR3(32.0f, 50.0f, 0.0f), COLOR_NORMAL, -36, 8);

	//警戒回数、警戒ペナルティ、最終スコア
	m_pScoreAlertCount = CScore::Create(
		D3DXVECTOR3(922.0f, 421.0f, 0.0f), D3DXVECTOR3(25.0f, 38.0f, 0.0f), COLOR_NORMAL, -30, 5);
	m_pScoreAlertPenalty = CScore::Create(
		D3DXVECTOR3(860.0f, 502.0f, 0.0f), D3DXVECTOR3(28.0f, 43.0f, 0.0f), COLOR_NORMAL, -32, 8);
	m_pScoreFinalScore = CScore::Create(
		D3DXVECTOR3(738.0f, 575.0f, 0.0f), D3DXVECTOR3(44.0f, 63.0f, 0.0f), COLOR_NORMAL, -49, 8);
}

//=============================================================================
// 集計画面の数値初期化
void CTally::InitializeScores(void)
{
	const int nRemainingSeconds = GetRemainingSeconds();

	//クリアタイム欄は、残り時間を分・秒の4桁に変換して表示
	if (m_pScoreClearTime != NULL)
	{
		const int nMinutes = nRemainingSeconds / 60;
		const int nSeconds = nRemainingSeconds % 60;
		const int nTimeDigits = (nMinutes * 100 + nSeconds) * 10000;
		m_pScoreClearTime->SetScore(nTimeDigits);
	}

	//計算式の数値と倍率は共通関数で設定
	SetFormulaScores(nRemainingSeconds);

	//カウントアップ演出の開始時点では、ボーナス・ペナルティ・最終スコアを0から表示
	if (m_pScoreTimeBonus != NULL)
	{
		m_pScoreTimeBonus->SetScore(0);
	}
	if (m_pScoreItemCount != NULL)
	{
		m_pScoreItemCount->SetScore(m_nItemCount * 100000);
	}
	if (m_pScoreChipBonus != NULL)
	{
		m_pScoreChipBonus->SetScore(0);
	}
	if (m_pScoreAlertCount != NULL)
	{
		m_pScoreAlertCount->SetScore(m_nAlertCount * 1000);
	}
	if (m_pScoreAlertPenalty != NULL)
	{
		m_pScoreAlertPenalty->SetScore(0);
	}

	//CResultがCScore::GetScore()でランキング送信するため、最終スコアを共通スコアへ登録
	CScore::ResetScore();
	if (m_pScoreFinalScore != NULL)
	{
		m_pScoreFinalScore->AddScore(m_nFinalScore);
		m_pScoreFinalScore->SetScore(0);
	}
}

//=============================================================================
// 計算式の数値・倍率設定
void CTally::SetFormulaScores(int nRemainingSeconds)
{
	//×の前は、時間式のみ残り秒数、データチップ式と警戒式は1を表示する。
	const int aFormulaCount[FORMULA_MAX] =
	{
		nRemainingSeconds * 100000,
		100000,
		100000
	};

	//倍率の表示値は、実際の得点計算に使用するマクロから作る。
	const int aFormulaMultiplier[FORMULA_MAX] =
	{
		GAME_TIME_BONUS_MULTIPLIER * 100000,
		GAME_CHIP_BONUS_MULTIPLIER * 100000,
		GAME_ALERT_PENALTY_MULTIPLIER * 100000
	};

	for (int nCntFormula = 0; nCntFormula < FORMULA_MAX; ++nCntFormula)
	{
		if (m_Formula[nCntFormula].pCount != NULL)
		{
			m_Formula[nCntFormula].pCount->SetScore(aFormulaCount[nCntFormula]);
		}
		if (m_Formula[nCntFormula].pMultiplier != NULL)
		{
			m_Formula[nCntFormula].pMultiplier->SetScore(aFormulaMultiplier[nCntFormula]);
		}
	}
}

//=============================================================================
// 集計画面の終了処理
void CTally::Uninit(void)
{
	CObject::ReleaseAll();

	m_pScoreClearTime = NULL;
	m_pScoreTimeBonus = NULL;
	m_pScoreAlertCount = NULL;
	m_pScoreItemCount = NULL;
	m_pScoreChipBonus = NULL;
	m_pScoreAlertPenalty = NULL;
	m_pScoreFinalScore = NULL;

	//計算式の数値ポインタも配列を使ってまとめて初期化
	for (int nCntFormula = 0; nCntFormula < FORMULA_MAX; ++nCntFormula)
	{
		m_Formula[nCntFormula].pCount = NULL;
		m_Formula[nCntFormula].pMultiplier = NULL;
	}

	//CResultでもCNumberを使用するため、ここではCNumber::Unload()を呼び出さない。
}

//=============================================================================
// 集計画面の更新
void CTally::Update(void)
{
	//フェード中または遷移開始後は、二重遷移や演出の進行を防ぐ。
	if (m_bTransitionStarted == true || CManager::GetFadePause() == true)
	{
		return;
	}

	UpdateAnimation();
	UpdateScores();

	if (m_nAnimationFrame < TALLY_ANIMATION_FRAMES)
	{
		return;
	}

	CInputKeyboard* pInputKey = CManager::GetInputKeyboard();
	CInputJoypad* pInputJoy = CManager::GetInputJoypad();
	const bool bConfirm =
		(pInputKey != NULL && pInputKey->GetTrigger(DIK_RETURN) == true) ||
		(pInputJoy != NULL && pInputJoy->GetTrigger(JOYKEY_A) == true);

	//EnterキーまたはAボタンが押されたら、フェードでリザルトへ移動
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

//=============================================================================
// 数値カウントアップ演出の更新
void CTally::UpdateAnimation(void)
{//経過した分のフレームから補間率を求め、ボーナス・ペナルティ・最終スコアの表示値を更新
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
}

//=============================================================================
// 集計画面の数値表示更新
void CTally::UpdateScores(void)
{//計算式の秒数・倍率と、各集計結果の現在値をCScoreへ反映する。
	SetFormulaScores(GetRemainingSeconds());

	if (m_pScoreTimeBonus != NULL)
	{
		m_pScoreTimeBonus->SetScore(m_nShownTimeBonus);
	}
	if (m_pScoreItemCount != NULL)
	{
		m_pScoreItemCount->SetScore(m_nItemCount * 100000);
	}
	if (m_pScoreChipBonus != NULL)
	{
		m_pScoreChipBonus->SetScore(m_nShownChipBonus);
	}
	if (m_pScoreAlertCount != NULL)
	{
		m_pScoreAlertCount->SetScore(m_nAlertCount * 1000);
	}
	if (m_pScoreAlertPenalty != NULL)
	{
		m_pScoreAlertPenalty->SetScore(m_nShownAlertPenalty);
	}
	if (m_pScoreFinalScore != NULL)
	{
		m_pScoreFinalScore->SetScore(m_nShownFinalScore);
	}
}

//=============================================================================
// 集計画面の描画
void CTally::Draw(void)
{
}
