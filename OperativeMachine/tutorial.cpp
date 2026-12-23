//=============================================================================
// 
// チュートリアル処理[tutorial.cpp]
// Author : 眞鍋快陸
// 
//=============================================================================

//インクルードファイル---------------------------------------------------------
#include "tutorial.h"

#include "manager.h"
#include "renderer.h"
#include "debugproc.h"
#include "color.h"
#include "input.h"
#include "fade.h"
#include "pause.h"
#include "sound.h"
#include "load.h"
#include "texture.h"

#include "camera.h"
#include "number.h"
#include "player.h"
#include "textureUI.h"
#include "energy.h"
#include "score.h"
#include "effect.h"
#include "particle.h"
#include "bullet.h"
#include "object2D.h"
#include "object3D.h"
#include "objectX.h"
#include "meshfield.h"
#include "billboard.h"
#include "range.h"
#include "crosshair.h"
#include "wall.h"
#include "target.h"

//マクロ定義-------------------------------------------------------------------
#define SIZE_MINI                   (D3DXVECTOR3(100.0f, 0.0f, 100.0f))
#define SIZE_NORMAL                 (D3DXVECTOR3(1000.0f, 0.0f, 1000.0f))
#define MODEL_WALL                  "data/MODEL/object/wall002.x"
#define MODEL_TUTORIAL_CORE         "data/MODEL/object/core001.x"
#define TUTORIAL_CLIMB_CLEAR_HEIGHT (20.0f)   //壁をこの高さ以上登ったら達成
#define TUTORIAL_COMPLETE_WAIT      (100)     //全タスク達成後、ゲーム開始までの待ち時間

//線分と境界箱の判定結果を保持する。
struct TUTORIAL_SEGMENT_RESULT
{
    float startRate;
    float endRate;
};

//ベクトルから指定した軸の値を取得する。
static float TutorialGetVectorComponent(const D3DXVECTOR3& value, int axis)
{
    switch (axis)
    {
    case 0:
        return value.x;
    case 1:
        return value.y;
    default:
        return value.z;
    }
}

//線分が境界箱の各軸の範囲を通るか調べ、交差する区間をresultに残す。
static bool TutorialSegmentHitAxis(const D3DXVECTOR3& start, const D3DXVECTOR3& move,
    const D3DXVECTOR3& minBounds, const D3DXVECTOR3& maxBounds,
    int axis, TUTORIAL_SEGMENT_RESULT& result)
{
    const float startValue = TutorialGetVectorComponent(start, axis);
    const float moveValue = TutorialGetVectorComponent(move, axis);
    const float minValue = TutorialGetVectorComponent(minBounds, axis);
    const float maxValue = TutorialGetVectorComponent(maxBounds, axis);

    if (fabsf(moveValue) <= 0.0001f)
    {
        return (startValue >= minValue && startValue <= maxValue);
    }

    float startRate = (minValue - startValue) / moveValue;
    float endRate = (maxValue - startValue) / moveValue;
    if (startRate > endRate)
    {
        const float temp = startRate;
        startRate = endRate;
        endRate = temp;
    }

    if (startRate > result.startRate)
    {
        result.startRate = startRate;
    }
    if (endRate < result.endRate)
    {
        result.endRate = endRate;
    }

    return (result.startRate <= result.endRate);
}

//コアの境界箱中心をワールド座標へ変換する。
static D3DXVECTOR3 TutorialGetCoreWorldCenter(CObjectX* pCore)
{
    const D3DXVECTOR3 corePos = pCore->GetPosition();
    const D3DXVECTOR3 coreMin = pCore->GetMinBounds();
    const D3DXVECTOR3 coreMax = pCore->GetMaxBounds();
    const D3DXVECTOR3 coreRot = pCore->GetRotation();
    const D3DXVECTOR3 localCenter = (coreMin + coreMax) * 0.5f;

    D3DXMATRIX rotation;
    D3DXMATRIX translation;
    D3DXMATRIX world;
    D3DXMatrixRotationY(&rotation, coreRot.y);
    D3DXMatrixTranslation(&translation, corePos.x, corePos.y, corePos.z);
    D3DXMatrixMultiply(&world, &rotation, &translation);

    D3DXVECTOR3 result;
    D3DXVec3TransformCoord(&result, &localCenter, &world);
    return result;
}

//ワールド座標をコアのローカル座標へ変換する。
static D3DXVECTOR3 TutorialToCoreLocal(CObjectX* pCore, const D3DXVECTOR3& worldPos)
{
    const D3DXVECTOR3 coreRot = pCore->GetRotation();
    const D3DXVECTOR3 coreCenter = TutorialGetCoreWorldCenter(pCore);
    const D3DXVECTOR3 offset = worldPos - coreCenter;

    D3DXMATRIX inverseRotation;
    D3DXMatrixRotationY(&inverseRotation, -coreRot.y);

    D3DXVECTOR3 result;
    D3DXVec3TransformNormal(&result, &offset, &inverseRotation);
    return result;
}

//弾の1フレーム分の移動区間と、コアのローカル境界箱が交差するか調べる。
static bool TutorialSegmentHitsCore(CObjectX* pCore, const D3DXVECTOR3& bulletStart,
    const D3DXVECTOR3& bulletEnd, float radius)
{
    if (pCore == NULL)
    {
        return false;
    }

    const D3DXVECTOR3 coreMin = pCore->GetMinBounds();
    const D3DXVECTOR3 coreMax = pCore->GetMaxBounds();
    const D3DXVECTOR3 localStart = TutorialToCoreLocal(pCore, bulletStart);
    const D3DXVECTOR3 localEnd = TutorialToCoreLocal(pCore, bulletEnd);
    const D3DXVECTOR3 move = localEnd - localStart;
    const D3DXVECTOR3 halfSize = (coreMax - coreMin) * 0.5f;
    const D3DXVECTOR3 padding(radius, radius, radius);
    const D3DXVECTOR3 minBounds = D3DXVECTOR3(
        -halfSize.x - padding.x,
        -halfSize.y - padding.y,
        -halfSize.z - padding.z);
    const D3DXVECTOR3 maxBounds = D3DXVECTOR3(
        halfSize.x + padding.x,
        halfSize.y + padding.y,
        halfSize.z + padding.z);

    TUTORIAL_SEGMENT_RESULT result = { 0.0f, 1.0f };
    for (int axis = 0; axis < 3; ++axis)
    {
        if (!TutorialSegmentHitAxis(localStart, move, minBounds, maxBounds, axis, result))
        {
            return false;
        }
    }

    return true;
}

//弾の直前の移動区間と次の移動区間の両方を調べる。
static bool TutorialBulletHitsCore(CObjectX* pCore, CBullet* pBullet)
{
    if (pCore == NULL || pBullet == NULL)
    {
        return false;
    }

    const D3DXVECTOR3 bulletPos = pBullet->GetPosition();
    const D3DXVECTOR3 bulletMove = pBullet->GetMove();
    const D3DXVECTOR3 previousPos = bulletPos - bulletMove;
    const D3DXVECTOR3 nextPos = bulletPos + bulletMove;
    const float radius = pBullet->GetCollsionSize();

    return TutorialSegmentHitsCore(pCore, previousPos, bulletPos, radius) ||
        TutorialSegmentHitsCore(pCore, bulletPos, nextPos, radius);
}

//静的メンバ変数宣言-----------------------------------------------------------
CPause* CTutorial::m_pPause = NULL;
CPlayer* CTutorial::m_pPlayer = NULL;
CBullet* CTutorial::m_pBullet = NULL;
CScore* CTutorial::m_pScore = NULL;
CEffect* CTutorial::m_pEffect = NULL;
CParticle* CTutorial::m_pParticle = NULL;
CObject3D* CTutorial::m_pObject3D[256] = {};
CMeshField* CTutorial::m_pMeshField = NULL;
CEnergy* CTutorial::m_pEnergy = NULL;
CObjectX* CTutorial::m_apObjxWall[MAX_WALL] = {};
CTextureUI* CTutorial::m_pTextureUI[UI_MAX] = {};
CCrosshair* CTutorial::m_pCrosshair = NULL;
CWall* CTutorial::m_pWall[10] = {};
CTarget* CTutorial::m_pTarget = NULL;
CObjectX* CTutorial::m_pCore = NULL;

bool CTutorial::m_bTaskClear[TASK_MAX] = {};
bool CTutorial::m_bClimbTracking = false;
float CTutorial::m_fClimbStartY = 0.0f;
int CTutorial::m_nCompleteWaitFrame = -1;
bool CTutorial::m_bGameStartRequested = false;
bool CTutorial::m_tutorialUI = false;

//=============================================================================
//コンストラクタ
CTutorial::CTutorial() :CScene(CScene::MODE_TUTORIAL)
{
}

//=============================================================================
//デストラクタ
CTutorial::~CTutorial()
{
}

//=============================================================================
//タスク達成状態の取得
bool CTutorial::IsTaskClear(TASK task)
{
    if (task < TASK_TRANSFORM || task >= TASK_MAX)
    {
        return false;
    }

    return m_bTaskClear[task];
}

//=============================================================================
//タスク達成。達成した項目に横線テクスチャを表示する。
void CTutorial::SetTaskClear(TASK task)
{
    if (task < TASK_TRANSFORM || task >= TASK_MAX || m_bTaskClear[task])
    {
        return;
    }

    m_bTaskClear[task] = true;

    //対応する行の横線だけを表示する。
    const int lineIndex = UI_TASK_LINE_0 + static_cast<int>(task);
    if (lineIndex >= UI_TASK_LINE_0 && lineIndex <= UI_TASK_LINE_3 &&
        m_pTextureUI[lineIndex] != NULL)
    {
        m_pTextureUI[lineIndex]->SetColor(COLOR_NORMAL);
    }
}

//=============================================================================
//初期化
void CTutorial::Init(void)
{
    //チュートリアルを開始するたびに達成状態を初期化する。
    for (int nTask = 0; nTask < TASK_MAX; ++nTask)
    {
        m_bTaskClear[nTask] = false;
    }
    m_bClimbTracking = false;
    m_fClimbStartY = 0.0f;
    m_nCompleteWaitFrame = -1;
    m_bGameStartRequested = false;
    m_tutorialUI = false;
    m_pTarget = NULL;
    m_pCore = NULL;

    //UI参照を初期化する。
    for (int nCntUI = 0; nCntUI < UI_MAX; ++nCntUI)
    {
        m_pTextureUI[nCntUI] = NULL;
    }

    //カメラ情報の初期化
    CManager::GetCamera()->SetAll(D3DXVECTOR3(0.0f, CAMERA_ANGLE_PY, -700.0f - CAMERA_ANGLE_PZ),
        D3DXVECTOR3(0.0f, 30.0f, -950.0f),
        D3DXVECTOR3(0.0f, 1.0f, 0.0f),
        D3DXVECTOR3(0.0f, 0.0f, 0.0f));

    //各テクスチャの生成
    CObject3D::Load();
    CEffect::Load();
    CBullet::Load();
    CNumber::Load();
    CRange::Load();

    if (m_pPause == NULL)
    {//ポーズ処理
        m_pPause = new CPause;
        if (m_pPause != NULL)
        {
            m_pPause->Init();
        }
    }

    //BGMを再生
    CSound::PlaySound(CSound::SOUND_LABEL_GAMEBGM);

    //=========================================================================
    //フィールド床面の生成
    int nCntField = 0;
    float fTileSizeX = (SIZE_NORMAL.x > 0.0f) ? SIZE_NORMAL.x : 200.0f;
    float fTileSizeZ = (SIZE_NORMAL.z > 0.0f) ? SIZE_NORMAL.z : 200.0f;

    for (float fPosZ = -800.0f; fPosZ <= 2000.0f; fPosZ += fTileSizeZ)
    {
        for (float fPosX = -800.0f; fPosX <= 800.0f; fPosX += fTileSizeX)
        {
            if (nCntField < NUM_OBJ3D1)
            {
                m_pObject3D[nCntField++] = CObject3D::Create(
                    D3DXVECTOR3(fPosX + (fTileSizeX * 0.5f), 0.0f, fPosZ + (fTileSizeZ * 0.5f)),
                    D3DXVECTOR3(0.0f, 0.0f, 0.0f),
                    SIZE_NORMAL);
            }
        }
    }

    for (int nIndexField = nCntField; nIndexField < NUM_OBJ3D1; nIndexField++)
    {
        m_pObject3D[nIndexField] = NULL;
    }

    //エネルギーUI
    CTextureUI::Create("data\\TEXTURE\\UI\\energy000.png", D3DXVECTOR3(19.0f, 3.0f, 0.0f), D3DXVECTOR3(322.0f, 40.0f, 0.0f), COLOR_CYAN);
    m_pEnergy = CEnergy::Create("data\\TEXTURE\\UI\\energy001.png", D3DXVECTOR3(20.0f, 3.0f, 0.0f), D3DXVECTOR3(MAX_ENERGY, 40.0f, 0.0f), COLOR_NORMAL);

    //クロスヘアUIの生成
    m_pCrosshair = CCrosshair::Create(CENTER_2DPOS, D3DXVECTOR3(20.0f, 20.0f, 0.0f), COLOR_NONE);

    //プレイヤー生成（スタート位置）
    m_pPlayer = CPlayer::Create(D3DXVECTOR3(0.0f, 0.0f, -400.0f), D3DXVECTOR3(0.0f, 0.0f, 0.0f));
    if (m_pPlayer != NULL && CPlayer::GetMode() != CPlayer::MODE_HUMAN)
    {
        m_pPlayer->SetMode(CPlayer::MODE_HUMAN);
    }

    //=========================================================================
    //壁の配置
    int wallIdx = 0;
    const int maxWallCount = sizeof(m_apObjxWall) / sizeof(m_apObjxWall[0]);

    for (float fPosX = -600.0f; fPosX <= 600.0f; fPosX += 400.0f)
    {
        if (wallIdx < maxWallCount)
            m_apObjxWall[wallIdx++] = CObjectX::Create(CObjectX::TYPE_WALL, MODEL_WALL, D3DXVECTOR3(fPosX, 0.0f, -600.0f), D3DXVECTOR3(0.0f, 0.0f, 0.0f), D3DXVECTOR3(0.0f, 0.0f, 0.0f));
    }

    for (float fPosX = -600.0f; fPosX <= 600.0f; fPosX += 400.0f)
    {
        if (wallIdx < maxWallCount)
            m_apObjxWall[wallIdx++] = CObjectX::Create(CObjectX::TYPE_WALL, MODEL_WALL, D3DXVECTOR3(fPosX, 0.0f, 1800.0f), D3DXVECTOR3(0.0f, 0.0f, 0.0f), D3DXVECTOR3(0.0f, 0.0f, 0.0f));
    }

    for (float fPosZ = -200.0f; fPosZ <= 1400.0f; fPosZ += 400.0f)
    {
        if (wallIdx < maxWallCount)
            m_apObjxWall[wallIdx++] = CObjectX::Create(CObjectX::TYPE_WALL, MODEL_WALL, D3DXVECTOR3(-600.0f, 0.0f, fPosZ), D3DXVECTOR3(0.0f, 1.57f, 0.0f), D3DXVECTOR3(0.0f, 0.0f, 0.0f));
    }

    for (float fPosZ = -200.0f; fPosZ <= 1400.0f; fPosZ += 400.0f)
    {
        if (wallIdx < maxWallCount)
            m_apObjxWall[wallIdx++] = CObjectX::Create(CObjectX::TYPE_WALL, MODEL_WALL, D3DXVECTOR3(600.0f, 0.0f, fPosZ), D3DXVECTOR3(0.0f, 1.57f, 0.0f), D3DXVECTOR3(0.0f, 0.0f, 0.0f));
    }

    //通路を塞ぐ壁。クモ型で壁を登る操作を覚える。
    for (float fPosX = -400.0f; fPosX <= 400.0f; fPosX += 400.0f)
    {
        if (wallIdx < maxWallCount)
        {
            //Y座標を少し下げ、通り抜けられない段差壁にする。
            m_apObjxWall[wallIdx++] = CObjectX::Create(CObjectX::TYPE_WALL, MODEL_WALL, D3DXVECTOR3(fPosX, -70.0f, 600.0f), D3DXVECTOR3(0.0f, 0.0f, 0.0f), D3DXVECTOR3(0.0f, 0.0f, 0.0f));
        }
    }

    //配列の残りをNULLクリア
    for (int nCntWall = wallIdx; nCntWall < maxWallCount; nCntWall++)
    {
        m_apObjxWall[nCntWall] = NULL;
    }

    //=========================================================================
    //破壊対象のターゲットとコアを配置する。
    m_pTarget = CTarget::Create(CTarget::TYPE_FAN,
        D3DXVECTOR3(0.0f, 0.0f, 1000.0f),
        D3DXVECTOR3(0.0f, D3DX_PI, 0.0f));

    m_pCore = CObjectX::Create(CObjectX::TYPE_CORE, MODEL_TUTORIAL_CORE,
        D3DXVECTOR3(0.0f, 0.0f, 1450.0f),
        D3DXVECTOR3(0.0f, 0.0f, 0.0f));

    //=========================================================================
    //左上にタスク一覧を表示する。文字はテクスチャに含めている。
    m_pTextureUI[UI_TASK_PANEL] = CTextureUI::Create(
        "data\\TEXTURE\\UI\\tutorial_task_panel.png",
        D3DXVECTOR3(24.0f, 18.0f, 0.0f),
        D3DXVECTOR3(480.0f, 315.0f, 0.0f), COLOR_NORMAL);

    //達成時に文字の上へ重ねる横線。開始時は透明にしておく。
    const float lineY[TASK_MAX] = { 114.0f, 162.0f, 210.0f, 258.0f };
    for (int nTask = 0; nTask < TASK_MAX; ++nTask)
    {
        m_pTextureUI[UI_TASK_LINE_0 + nTask] = CTextureUI::Create(
            "data\\TEXTURE\\UI\\tutorial_task_line.png",
            D3DXVECTOR3(105.0f, lineY[nTask], 0.0f),
            D3DXVECTOR3(300.0f, 7.0f, 0.0f), COLOR_TOUMEI);
    }

    // 操作説明はワールド内ではなく、画面下部に固定表示する。
    // 元画像の縦横比を維持し、既存のCTextureUIで描画する。
    m_pTextureUI[UI_KEY_SPIDER] = CTextureUI::Create(
        "data\\TEXTURE\\UI\\keybind_spider.png",
        D3DXVECTOR3(67.0f, 610.0f, 0.0f),
        D3DXVECTOR3(614.0f, 90.0f, 0.0f), COLOR_NORMAL);

    m_pTextureUI[UI_KEY_AIM] = CTextureUI::Create(
        "data\\TEXTURE\\UI\\keybind_aim.png",
        D3DXVECTOR3(701.0f, 610.0f, 0.0f),
        D3DXVECTOR3(512.0f, 90.0f, 0.0f), COLOR_NORMAL);
}

//=============================================================================
//終了
void CTutorial::Uninit(void)
{
    if (m_pPause != NULL)
    {//終了、NULLにする
        m_pPause->Uninit();
        delete m_pPause;
        m_pPause = NULL;
    }

    //配列数を取得
    const int nWallNum = sizeof(m_apObjxWall) / sizeof(m_apObjxWall[0]);
    for (int nCntWall = 0; nCntWall < nWallNum; nCntWall++)
    {
        m_apObjxWall[nCntWall] = NULL;
    }

    //UIはCObject::ReleaseAll()で破棄するため、参照だけをクリアする。
    for (int nCntUI = 0; nCntUI < UI_MAX; nCntUI++)
    {
        m_pTextureUI[nCntUI] = NULL;
    }


    m_pTarget = NULL;
    m_pCore = NULL;
    m_pPlayer = NULL;
    m_pCrosshair = NULL;
    m_pEnergy = NULL;
    m_pMeshField = NULL;
    m_pScore = NULL;
    m_pEffect = NULL;
    m_pParticle = NULL;
    m_pBullet = NULL;
    m_bClimbTracking = false;
    m_nCompleteWaitFrame = -1;
    m_bGameStartRequested = false;

    //BGMを停止
    CSound::StopSound(CSound::SOUND_LABEL_GAMEBGM);

    //すべて破棄
    CObject::ReleaseAll();

    //各テクスチャの破棄
    CNumber::Unload();
    CBullet::Unload();
    CEffect::Unload();
    CObject3D::Unload();
}

//=============================================================================
//更新
void CTutorial::Update(void)
{
    if (m_pPause != NULL)
    {//ポーズのアップデート
        m_pPause->Update();
    }

    //ポーズ中とフェード中はタスク判定・完了までのカウントを進めない。
    if (CManager::GetPause() == true || CManager::GetFadePause() == true)
    {
        return;
    }

    //クモ型へ変形したら達成。
    if (CPlayer::GetMode() == CPlayer::MODE_SPIDER)
    {
        SetTaskClear(TASK_TRANSFORM);
    }

    //クモ型で壁を登り、一定量以上Y座標が上がったら達成。
    if (m_pPlayer != NULL && m_pPlayer->IsClimbingWall())
    {
        if (!m_bClimbTracking)
        {
            m_fClimbStartY = m_pPlayer->GetPosition().y;
            m_bClimbTracking = true;
        }
        else if (m_pPlayer->GetPosition().y >= m_fClimbStartY + TUTORIAL_CLIMB_CLEAR_HEIGHT)
        {
            SetTaskClear(TASK_WALL_CLIMB);
            m_bClimbTracking = false;
        }
    }
    else
    {
        m_bClimbTracking = false;
    }

    //ターゲットが死亡演出に入った時点で達成にする。
    if (m_pTarget != NULL && !m_pTarget->IsStageControlAvailable())
    {
        SetTaskClear(TASK_TARGET_DESTROY);
        m_pTarget = NULL;
    }

    //チュートリアル用コアと弾の当たり判定。
    //弾はBILLBOARD_PRIORITY(3)、コアも通常オブジェクト優先度(3)で管理される。
    if (m_pCore != NULL)
    {
        CObject* pObject = CObject::GetTop(BILLBOARD_PRIORITY);
        while (pObject != NULL)
        {
            CObject* pNext = pObject->GetNext();
            CBullet* pBullet = dynamic_cast<CBullet*>(pObject);

            if (pBullet != NULL && TutorialBulletHitsCore(m_pCore, pBullet))
            {
                //モデルの境界ボックス中心を爆発位置にする。
                const D3DXVECTOR3 explosionPos = TutorialGetCoreWorldCenter(m_pCore);

                //当たったコアと弾を消し、破壊エフェクトを出す。
                m_pCore->Uninit();
                m_pCore = NULL;
                pBullet->Uninit();
                CEffect::Create(CEffect::TEX_CIRCLE, explosionPos,
                    D3DXVECTOR3(0.0f, 0.0f, 0.0f),
                    D3DXVECTOR3(100.0f, 100.0f, 0.0f), COLOR_YELLOW, 24);
                CSound::PlaySound(CSound::SOUND_LABEL_BOOMSE);
                SetTaskClear(TASK_CORE_DESTROY);
                break;
            }

            pObject = pNext;
        }
    }

    //4項目すべてに横線が入ったら、完了表示後に本編へ移行する。
    bool bAllTaskClear = true;
    for (int nTask = 0; nTask < TASK_MAX; ++nTask)
    {
        if (!m_bTaskClear[nTask])
        {
            bAllTaskClear = false;
            break;
        }
    }

    if (bAllTaskClear && !m_bGameStartRequested)
    {
        if (m_nCompleteWaitFrame < 0)
        {
            m_nCompleteWaitFrame = TUTORIAL_COMPLETE_WAIT;
            m_pTextureUI[UI_TASK_COMPLETE] = CTextureUI::Create("data\\TEXTURE\\UI\\tutorial_task_complete.png",
                D3DXVECTOR3(430.0f, 310.0f, 0.0f),
                D3DXVECTOR3(420.0f, 82.0f, 0.0f), COLOR_NORMAL);
        }
        else if (m_nCompleteWaitFrame > 0)
        {
            --m_nCompleteWaitFrame;
            if (m_nCompleteWaitFrame <= 0)
            {
                m_bGameStartRequested = true;
                CFade::SetFade(CScene::MODE_GAME);
            }
        }
    }
}

//=============================================================================
//描画
void CTutorial::Draw(void)
{
}
