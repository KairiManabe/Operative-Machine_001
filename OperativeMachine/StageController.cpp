//=============================================================================
// ステージ000専用コントローラー [stage000_controller.cpp]
// 
// ステージ000に配置したターゲットの向きを時間経過で変更する。
// 
// 【向きの変更】
// 0～4秒   ：初期方向
// 4～7秒   ：右方向
// 7～11秒  ：後ろ方向
// 11～14秒 ：左方向
// 14秒経過 ：最初に戻る
// 
// 既存のターゲット移動・索敵・衝突処理は変更しない。
//=============================================================================

// インクルードファイル --------------------------------------------------------
#include "StageController.h"

#include "game.h"
#include "target.h"

// 静的メンバ変数宣言 ----------------------------------------------------------
// 現在生成されているコントローラーを保持する
// NULLの場合は、まだコントローラーが生成されていない
CStageController* CStageController::m_pInstance = NULL;

//=============================================================================
// コンストラクタ
CStageController::CStageController() : CObject(5)
{
    // 操作対象のターゲットは、初期状態では未設定
    m_pControlledTarget = NULL;

    // ステージ読み込み時に取得した位置・向きを保存する
    m_homePosition = D3DXVECTOR3(0.0f, 0.0f, 0.0f);
    m_homeRotation = D3DXVECTOR3(0.0f, 0.0f, 0.0f);

    // CObjectの仮想関数用の値を初期化
    m_pos = D3DXVECTOR3(0.0f, 0.0f, 0.0f);
    m_size = D3DXVECTOR3(0.0f, 0.0f, 0.0f);

    // 経過フレームを初期化
    m_nFrame = 0;

    // 終了処理がまだ呼ばれていない状態にする
    m_bReleased = false;
}

//=============================================================================
// デストラクタ
CStageController::~CStageController()
{
}

//=============================================================================
// コントローラーの生成
CStageController* CStageController::Create(void)
{
    // すでに生成済みなら、新しく作らず既存のものを返す
    if (m_pInstance != NULL)
    {
        return m_pInstance;
    }

    // ステージデータから読み込まれたターゲット配列を取得する
    CTarget** pTargets = CGame::GetTarget();
    const int targetCount = CGame::GetNumTarget();

    // 操作対象が存在しない場合は生成しない
    // この確認をnewより前に行うことで、不要なオブジェクト登録を防ぐ
    if (pTargets == NULL || targetCount <= 0 || pTargets[0] == NULL)
    {
        return NULL;
    }

    // コントローラーを生成する
    // CObjectのコンストラクタによって、更新管理リストにも登録される
    CStageController* pController = new CStageController();

    if (pController == NULL)
    {
        return NULL;
    }

    // 初期化を行う
    HRESULT hr = pController->Init(
        D3DXVECTOR3(0.0f, 0.0f, 0.0f),
        D3DXVECTOR3(0.0f, 0.0f, 0.0f));

    // 初期化に失敗した場合は、管理リストから解放対象にする
    if (FAILED(hr))
    {
        pController->Uninit();
        return NULL;
    }

    // 初期化が成功した場合だけ、生成済みインスタンスとして登録する
    m_pInstance = pController;

    return m_pInstance;
}

//=============================================================================
// 初期化
HRESULT CStageController::Init(D3DXVECTOR3 pos, D3DXVECTOR3 size)
{
    // CObjectの仮想関数で使用する位置とサイズを保存する
    m_pos = pos;
    m_size = size;

    // フレーム数を初期化する
    m_nFrame = 0;

    // 操作対象を一度NULLに戻しておく
    m_pControlledTarget = NULL;

    // ゲーム側が管理しているターゲット配列を取得する
    CTarget** pTargets = CGame::GetTarget();
    const int targetCount = CGame::GetNumTarget();

    // ターゲットが存在するか確認する
    if (pTargets == NULL || targetCount <= 0)
    {
        return E_FAIL;
    }

    // ステージ000では、配列の先頭にいるターゲットを操作対象とする
    if (pTargets[0] == NULL)
    {
        return E_FAIL;
    }

    // 操作対象を保存する
    m_pControlledTarget = pTargets[0];

    // 無効化済み、または消滅処理中のターゲットは操作しない
    if (!m_pControlledTarget->IsStageControlAvailable())
    {
        m_pControlledTarget = NULL;
        return E_FAIL;
    }

    // ステージ開始時の位置と向きを保存する
    // 毎回この値を基準にすることで、ターゲットが移動し続けるのを防ぐ
    m_homePosition = m_pControlledTarget->GetPosition();
    m_homeRotation = m_pControlledTarget->GetRotation();

    return S_OK;
}

//=============================================================================
// 終了処理
void CStageController::Uninit(void)
{
    // 二重に終了処理が呼ばれた場合は何もしない
    // 初期化失敗時にUninitを呼んだ後、全体終了処理でも呼ばれる場合がある
    if (m_bReleased)
    {
        return;
    }

    m_bReleased = true;

    // 自分自身が現在のインスタンスとして登録されている場合は解除する
    if (m_pInstance == this)
    {
        m_pInstance = NULL;
    }

    // 操作対象への参照を切る
    // ターゲット本体はゲーム側が管理しているため、ここでは破棄しない
    m_pControlledTarget = NULL;

    // CObjectの管理リストから解放対象にする
    Release();
}

//=============================================================================
// 更新処理
void CStageController::Update(void)
{
    // 終了処理済みの場合は更新しない
    if (m_bReleased)
    {
        return;
    }

    // 操作対象が設定されていない場合は何もしない
    if (m_pControlledTarget == NULL)
    {
        return;
    }

    // ターゲットがゲーム側の管理配列に残っているか調べる
    // ターゲットの死亡時にはCGame::SubTarget()によって配列から外される
    // 配列に残っていない場合、ポインタの中身にはアクセスしない
    bool targetStillRegistered = false;

    CTarget** pTargets = CGame::GetTarget();
    const int targetCount = CGame::GetNumTarget();

    for (int index = 0;
        pTargets != NULL && index < targetCount;
        ++index)
    {
        if (pTargets[index] == m_pControlledTarget)
        {
            targetStillRegistered = true;
            break;
        }
    }

    // 管理配列から削除されている場合は、操作対象を解除する
    if (!targetStillRegistered)
    {
        m_pControlledTarget = NULL;
        return;
    }

    // 管理配列に残っていても、無効化・消滅処理中なら操作しない
    if (!m_pControlledTarget->IsStageControlAvailable())
    {
        return;
    }

    // 1フレーム進める
    // このゲームはフレーム単位で処理されるため、60FPSを基準にする
    ++m_nFrame;

    // 14秒分のフレームを超えたら、最初から繰り返す
    if (m_nFrame >= 840)
    {
        m_nFrame = 0;
    }

    // 初期方向から何ラジアン回転させるかを決める
    float yawOffset = 0.0f;

    if (m_nFrame < 240)
    {
        // 0～4秒：初期方向
        yawOffset = 0.0f;
    }
    else if (m_nFrame < 420)
    {
        // 4～7秒：右方向を向く
        yawOffset = D3DX_PI * 0.5f;
    }
    else if (m_nFrame < 660)
    {
        // 7～11秒：後ろ方向を向く
        yawOffset = D3DX_PI;
    }
    else
    {
        // 11～14秒：左方向を向く
        yawOffset = D3DX_PI * 1.5f;
    }

    // 初期向きを基準に、現在の向きを計算する
    D3DXVECTOR3 controlledRotation = m_homeRotation;
    controlledRotation.y = m_homeRotation.y + yawOffset;

    // ターゲットの位置と向きを反映する
    // 毎フレーム初期位置に戻すことで、通常の巡回移動を打ち消す
    // 索敵範囲の位置・向きもターゲット側の関数で同期する
    m_pControlledTarget->SetStageControlPose(
        m_homePosition,
        controlledRotation);
}

//=============================================================================
// 描画処理
void CStageController::Draw(void)
{
    // このクラス自体は描画するモデルを持たない
}

//=============================================================================
// 位置の設定
void CStageController::SetPosition(const D3DXVECTOR3 pos)
{
    m_pos = pos;
}

//=============================================================================
// 位置の取得
D3DXVECTOR3 CStageController::GetPosition(void)
{
    return m_pos;
}

//=============================================================================
// サイズの取得
D3DXVECTOR3 CStageController::GetSize(void)
{
    return m_size;
}