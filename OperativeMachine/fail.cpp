//=============================================================================
//
// 失敗処理[fail.cpp]
// Author : 眞鍋快陸
//
//=============================================================================

// インクルードファイル---------------------------------------------------------
#include "fail.h"

#include "manager.h"
#include "input.h"
#include "fade.h"
#include "color.h"
#include "textureUI.h"
#include "object.h"

// 静的メンバ変数宣言-----------------------------------------------------------
CPlayer* CFail::m_pPlayer = NULL;
CObjectX* CFail::m_pObjectX = NULL;
CObject3D* CFail::m_pObject3D[256] = {};

//=============================================================================
// コンストラクタ
// タイトル画面への遷移フラグを初期化する。
CFail::CFail() : CScene(CScene::MODE_FAIL)
{
	m_bTransitionStarted = false;
}

//=============================================================================
// デストラクタ
// 画面オブジェクトの破棄はUninit()で行うため、ここでは追加処理を行わない。
CFail::~CFail()
{
}

//=============================================================================
// 失敗画面の初期化
// 3Dモデルやプレイヤーは生成せず、共通2D背景と既存のFAIL文字を表示する。
void CFail::Init(void)
{
	// タイトル画面への遷移状態を初期化する。
	m_bTransitionStarted = false;

	// 旧来の取得APIとの互換性を保つため、3D関連ポインターはNULLにする。
	m_pPlayer = NULL;
	m_pObjectX = NULL;
	for (int nCntObject3D = 0; nCntObject3D < 256; ++nCntObject3D)
	{
		m_pObject3D[nCntObject3D] = NULL;
	}

	// 背景を先に生成し、その手前にFAIL文字を配置する。
	CreateFailBackground();
	CreateFailMessage();
}

//=============================================================================
// 失敗画面の背景生成
// ユーザー指定のHUD画像を画面全体に表示する。
void CFail::CreateFailBackground(void)
{
	CTextureUI::Create("data\\TEXTURE\\UI\\tally_bg000.png",
		D3DXVECTOR3(0.0f, 0.0f, 0.0f),
		D3DXVECTOR3(1280.0f, 720.0f, 0.0f),
		COLOR_NORMAL);
}

//=============================================================================
// 失敗画面の文字生成
// 既存のFAIL文字テクスチャを背景より手前に表示する。
void CFail::CreateFailMessage(void)
{
	CTextureUI::Create("data\\TEXTURE\\UI\\fail001.png",
		D3DXVECTOR3(415.0f, 210.0f, 0.0f),
		D3DXVECTOR3(450.0f, 150.0f, 0.0f),
		COLOR_RED);
}

//=============================================================================
// 失敗画面の終了処理
// 生成した背景・文字を破棄し、旧来の取得API用ポインターをNULLに戻す。
void CFail::Uninit(void)
{
	// 背景と文字を含む、失敗画面で生成したオブジェクトをすべて破棄する。
	CObject::ReleaseAll();

	// 3Dモデルやプレイヤーは生成していないため、互換用ポインターのみ初期化する。
	m_pPlayer = NULL;
	m_pObjectX = NULL;
	for (int nCntObject3D = 0; nCntObject3D < 256; ++nCntObject3D)
	{
		m_pObject3D[nCntObject3D] = NULL;
	}
}

//=============================================================================
// 失敗画面の更新
// EnterキーまたはゲームパッドAボタンでタイトル画面へのフェードを開始する。
void CFail::Update(void)
{
	// 遷移中、またはフェード停止中は入力を受け付けない。
	if (m_bTransitionStarted == true || CManager::GetFadePause() == true)
	{
		return;
	}

	CInputKeyboard* pInputKey = CManager::GetInputKeyboard();
	CInputJoypad* pInputJoy = CManager::GetInputJoypad();
	CFade* pFade = CManager::GetFade();

	// フェード機能が取得できない場合は遷移を開始しない。
	if (pFade == NULL)
	{
		return;
	}

	// どちらかの入力機器で決定操作が行われたか確認する。
	const bool bConfirm =
		(pInputKey != NULL && pInputKey->GetTrigger(DIK_RETURN) == true) ||
		(pInputJoy != NULL && pInputJoy->GetTrigger(JOYKEY_A) == true);

	if (bConfirm == true)
	{
		// 同じ入力で複数回フェードを開始しないよう、先にフラグを立てる。
		m_bTransitionStarted = true;
		pFade->SetFade(CScene::MODE_TITLE);
	}
}

//=============================================================================
// 失敗画面の描画
// 背景とFAIL文字は共通オブジェクト描画に任せるため、個別描画は行わない。
void CFail::Draw(void)
{
}
