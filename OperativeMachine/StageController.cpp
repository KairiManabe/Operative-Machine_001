//=============================================================================
// ステージ専用コントローラー [StageController.cpp]
//
// 1階・2階の6か所に配置した固定警備ターゲットを制御する。
// ターゲット本体の索敵判定は既存処理を使い、位置と向きだけを固定する。
//=============================================================================

#include "StageController.h"
#include "game.h"
#include "target.h"

namespace
{
    // stage000.txt の最初の6体のターゲットを固定警備として扱う。
    // 位置・向きは stage000.txt 側にも同じ値を設定している。
    const int FIXED_GUARD_COUNT = 6;

    CTarget* g_apFixedGuard[FIXED_GUARD_COUNT] = { NULL };

    const D3DXVECTOR3 g_aGuardPosition[FIXED_GUARD_COUNT] =
    {
        D3DXVECTOR3(-2280.0f,  84.0f, -3000.0f), // 1F west / Vent01
        D3DXVECTOR3( 4680.0f,  84.0f, -1800.0f), // 1F east / Vent02
        D3DXVECTOR3(-3600.0f,  84.0f,  2280.0f), // 1F south / Vent03
        D3DXVECTOR3(-2280.0f, 564.0f, -3000.0f), // 2F west / Vent04
        D3DXVECTOR3( 4680.0f, 564.0f, -3000.0f), // 2F east / Vent05
        D3DXVECTOR3( 1800.0f, 564.0f,  4680.0f)  // 2F south / Vent06
    };

    const D3DXVECTOR3 g_aGuardRotation[FIXED_GUARD_COUNT] =
    {
        D3DXVECTOR3(0.0f,  1.5708f, 0.0f),
        D3DXVECTOR3(0.0f, -1.5708f, 0.0f),
        D3DXVECTOR3(0.0f,  3.1416f, 0.0f),
        D3DXVECTOR3(0.0f,  1.5708f, 0.0f),
        D3DXVECTOR3(0.0f, -1.5708f, 0.0f),
        D3DXVECTOR3(0.0f,  3.1416f, 0.0f)
    };
}

CStageController* CStageController::m_pInstance = NULL;

CStageController::CStageController() : CObject(5)
{
    m_pControlledTarget = NULL;
    m_homePosition = D3DXVECTOR3(0.0f, 0.0f, 0.0f);
    m_homeRotation = D3DXVECTOR3(0.0f, 0.0f, 0.0f);
    m_pos = D3DXVECTOR3(0.0f, 0.0f, 0.0f);
    m_size = D3DXVECTOR3(0.0f, 0.0f, 0.0f);
    m_nFrame = 0;
    m_bReleased = false;
}

CStageController::~CStageController()
{
}

CStageController* CStageController::Create(void)
{
    if (m_pInstance != NULL)
    {
        return m_pInstance;
    }

    CTarget** pTargets = CGame::GetTarget();
    const int targetCount = CGame::GetNumTarget();
    if (pTargets == NULL || targetCount < FIXED_GUARD_COUNT)
    {
        return NULL;
    }

    for (int i = 0; i < FIXED_GUARD_COUNT; ++i)
    {
        if (pTargets[i] == NULL)
        {
            return NULL;
        }
    }

    CStageController* pController = new CStageController();
    if (pController == NULL)
    {
        return NULL;
    }

    if (FAILED(pController->Init(
        D3DXVECTOR3(0.0f, 0.0f, 0.0f),
        D3DXVECTOR3(0.0f, 0.0f, 0.0f))))
    {
        pController->Uninit();
        return NULL;
    }

    m_pInstance = pController;
    return m_pInstance;
}

HRESULT CStageController::Init(D3DXVECTOR3 pos, D3DXVECTOR3 size)
{
    m_pos = pos;
    m_size = size;
    m_nFrame = 0;
    m_pControlledTarget = NULL;

    CTarget** pTargets = CGame::GetTarget();
    const int targetCount = CGame::GetNumTarget();
    if (pTargets == NULL || targetCount < FIXED_GUARD_COUNT)
    {
        return E_FAIL;
    }

    for (int i = 0; i < FIXED_GUARD_COUNT; ++i)
    {
        if (pTargets[i] == NULL)
        {
            return E_FAIL;
        }
        g_apFixedGuard[i] = pTargets[i];
        g_apFixedGuard[i]->SetStageControlPose(g_aGuardPosition[i], g_aGuardRotation[i]);
    }

    m_pControlledTarget = g_apFixedGuard[0];
    m_homePosition = g_aGuardPosition[0];
    m_homeRotation = g_aGuardRotation[0];
    m_bReleased = false;
    return S_OK;
}

void CStageController::Uninit(void)
{
    if (m_bReleased)
    {
        return;
    }
    m_bReleased = true;

    if (m_pInstance == this)
    {
        m_pInstance = NULL;
    }

    m_pControlledTarget = NULL;
    for (int i = 0; i < FIXED_GUARD_COUNT; ++i)
    {
        g_apFixedGuard[i] = NULL;
    }
    Release();
}

void CStageController::Update(void)
{
    if (m_bReleased)
    {
        return;
    }

    CTarget** pTargets = CGame::GetTarget();
    const int targetCount = CGame::GetNumTarget();

    for (int guardIndex = 0; guardIndex < FIXED_GUARD_COUNT; ++guardIndex)
    {
        CTarget* pGuard = g_apFixedGuard[guardIndex];
        if (pGuard == NULL)
        {
            continue;
        }

        // 死亡して配列から取り除かれたターゲットには触れない。
        bool stillRegistered = false;
        for (int targetIndex = 0;
            pTargets != NULL && targetIndex < targetCount;
            ++targetIndex)
        {
            if (pTargets[targetIndex] == pGuard)
            {
                stillRegistered = true;
                break;
            }
        }

        if (!stillRegistered)
        {
            g_apFixedGuard[guardIndex] = NULL;
            continue;
        }

        if (pGuard->IsStageControlAvailable())
        {
            pGuard->SetStageControlPose(
                g_aGuardPosition[guardIndex],
                g_aGuardRotation[guardIndex]);
        }
        else
        {
            g_apFixedGuard[guardIndex] = NULL;
        }
    }
}

void CStageController::Draw(void)
{
    // コントローラー自体は描画しない。
}

void CStageController::SetPosition(const D3DXVECTOR3 pos)
{
    m_pos = pos;
}

D3DXVECTOR3 CStageController::GetPosition(void)
{
    return m_pos;
}

D3DXVECTOR3 CStageController::GetSize(void)
{
    return m_size;
}
