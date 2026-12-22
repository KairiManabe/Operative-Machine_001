//=============================================================================
// 
// ゲーム処理[game.cpp]
// Author : 眞鍋快陸
// 
//=============================================================================

//インクルードファイル---------------------------------------------------------
#include "game.h"

#include "manager.h"
#include "renderer.h"
#include "debugproc.h"
#include "input.h"
#include "color.h"
#include "fade.h"
#include "pause.h"
#include "sound.h"
#include "load.h"
#include "StageController.h"

#include "camera.h"
#include "number.h"
#include "timer.h"
#include "score.h"

#include "camera.h"
#include "player.h"
#include "enemy.h"
#include "textureUI.h"
#include "energy.h"
#include "particle.h"
#include "effect.h"
#include "object2D.h"
#include "object3D.h"
#include "objectX.h"
#include "meshfield.h"
#include "billboard.h"
#include "range.h"
#include "particle.h"
#include "objectX.h"
#include "field.h"
#include "wall.h"
#include "target.h"
#include "crosshair.h"
#include "bullet.h"

//ゲーム中に表示するデータチップ取得数
static CScore* g_pDataChipCountScore = NULL;

//マクロ定義-------------------------------------------------------------------
#define SIZE_MINI		(D3DXVECTOR3(100.0f, 0.0f, 100.0f))
#define SIZE_NORMAL	(D3DXVECTOR3(1000.0f, 0.0f, 1000.0f))
#define MODEL_WALL		"data/MODEL/object/wall002.x"
#define MODEL_CEILING	"data/MODEL/object/ceiling000.x"

//最後のコアを破壊したときのクリア遷移を重複させないためのフラグ
static bool s_bCoreClearStarted = false;

//静的メンバ変数宣言-----------------------------------------------------------
CPause* CGame::m_pPause = NULL;
CPlayer* CGame::m_pPlayer = NULL;
CBullet* CGame::m_pBullet = NULL;
CScore* CGame::m_pScore = NULL;
CTimer* CGame::m_pTimer = NULL;
CEffect* CGame::m_pEffect = NULL;
CParticle* CGame::m_pParticle = NULL;
CObject3D* CGame::m_pObject3D[256] = { NULL };
CMeshField* CGame::m_pMeshField = NULL;
CEnergy* CGame::m_pEnergy = NULL;
CObjectX* CGame::m_apObjxWall[MAX_WALL] = { NULL };
CObjectX* CGame::m_apObjxFloor[MAX_FLOOR] = { NULL };
CObjectX* CGame::m_apObjxItem[MAX_ITEM] = { NULL };
CObjectX* CGame::m_apObjxCore[MAX_CORE] = { NULL };
CWall* CGame::m_pWall[10] = { NULL };
CField* CGame::m_pField = NULL;
CTarget* CGame::m_pTarget[MAX_TARGET] = { NULL };
CCrosshair* CGame::m_pCrosshair = NULL;

int CGame::m_nClearTime = 0;
int CGame::m_nCntTraget = 0;
int CGame::m_nCntModelWall = 0;
int CGame::m_nCntModelFloor = 0;
int CGame::m_nCntItem = 0;
int CGame::m_nCntCore = 0;
int CGame::m_nCntWall = 0;
int CGame::m_nItemGetCount = 0;
int CGame::m_nClearItemCount = 0;
int CGame::m_nAlertCount = 0;
int CGame::m_nTimeBonus = 0;
int CGame::m_nAlertPenalty = 0;
int CGame::m_nFinalScore = 0;

//=============================================================================
//コンストラクタ
CGame::CGame() :CScene(CScene::MODE_GAME)
{
    m_nCntWall = 0;
    m_nCntModelWall = 0;
    m_nCntModelFloor = 0;
    m_nCntTraget = 0;
}

//=============================================================================
//デストラクタ
CGame::~CGame()
{
}

//=============================================================================
//初期化
void CGame::Init(void)
{
    m_nClearTime = 0;
    s_bCoreClearStarted = false;
    m_nCntItem = 0;
    m_nCntCore = 0;
    m_nItemGetCount = 0;
    m_nClearItemCount = 0;
    g_pDataChipCountScore = NULL;
    m_nCntTraget = 0;
    m_nCntWall = 0;
    m_nCntModelWall = 0;
    m_nCntModelFloor = 0;

    //新しいゲーム開始時に集計データをリセットする。
    m_nAlertCount = 0;
    m_nTimeBonus = 0;
    m_nAlertPenalty = 0;
    m_nFinalScore = 0;

    //前回のステージ情報が残らないようにターゲット配列を初期化
    for (int nCntTarget = 0; nCntTarget < MAX_TARGET; ++nCntTarget)
    {
        m_pTarget[nCntTarget] = NULL;
    }

    //壁配列も初期化
    for (int nCntWallPoly = 0; nCntWallPoly < 10; ++nCntWallPoly)
    {
        m_pWall[nCntWallPoly] = NULL;
    }

    //モデル壁・床・アイテム配列を初期化
    for (int nCnt = 0; nCnt < MAX_WALL; ++nCnt) m_apObjxWall[nCnt] = NULL;
    for (int nCnt = 0; nCnt < MAX_FLOOR; ++nCnt) m_apObjxFloor[nCnt] = NULL;
    for (int nCnt = 0; nCnt < MAX_ITEM; ++nCnt) m_apObjxItem[nCnt] = NULL;

    //前回のステージ情報が残らないようにコア配列を初期化
    for (int nCntCore = 0; nCntCore < MAX_CORE; ++nCntCore)
    {
        m_apObjxCore[nCntCore] = NULL;
    }

    //カメラ情報の初期化
    CManager::GetCamera()->SetAll(D3DXVECTOR3(0.0f, CAMERA_ANGLE_PY, -700.0f - CAMERA_ANGLE_PZ),
        D3DXVECTOR3(0.0f, 30.0f, -950.0f),
        D3DXVECTOR3(0.0f, 1.0f, 0.0f),
        D3DXVECTOR3(0.0f, 0.0f, 0.0f));

    //各テクスチャの生成
    CEffect::Load();
    CBullet::Load();
    CNumber::Load();
    CRange::Load();

    if (m_pPause == NULL)
    {
        m_pPause = new CPause;
        if (m_pPause != NULL)
        {
            m_pPause->Init();
        }
    }

    //BGM再生
    CSound::PlaySound(CSound::SOUND_LABEL_GAMEBGM);

    //UI・タイマー（3分 = 180秒）
    m_pEnergy = CEnergy::Create("data\\TEXTURE\\UI\\energy001.png", D3DXVECTOR3(20.0f, 3.0f, 0.0f), D3DXVECTOR3(MAX_ENERGY, 40.0f, 0.0f), COLOR_NORMAL);
    CTextureUI::Create("data\\TEXTURE\\UI\\timer001.png", D3DXVECTOR3(1020.0f, 0.0f, 0.0f), D3DXVECTOR3(120.0f, 60.0f, 0.0f), COLOR_RED);
    m_pTimer = CTimer::Create(D3DXVECTOR3(1240.0f, 0.0f, 0.0f), D3DXVECTOR3(30.0f, 60.0f, 0.0f), COLOR_NORMAL, 30, 4, 180);

    //データチップ取得数の表示（ゲーム中は取得数だけを表示する）
    CTextureUI::Create("data\\TEXTURE\\UI\\data_chip_label.png", D3DXVECTOR3(1040.0f, 72.0f, 0.0f), D3DXVECTOR3(145.0f, 30.0f, 0.0f), COLOR_NORMAL);
    g_pDataChipCountScore = CScore::Create(D3DXVECTOR3(1205.0f, 70.0f, 0.0f), D3DXVECTOR3(22.0f, 36.0f, 0.0f), COLOR_CYAN, -22, 3);
    if (g_pDataChipCountScore != NULL)
    {
        //CScoreは8桁の上位3桁を使うため、取得数を先頭3桁に配置する。
        g_pDataChipCountScore->SetScore(0);
    }

    //クロスヘアUIの生成
    m_pCrosshair = CCrosshair::Create(CENTER_2DPOS, D3DXVECTOR3(20.0f, 20.0f, 0.0f), COLOR_NONE);

    LoadObject("data/SCRIPT/stage000.txt");

    //Stage専用コントローラー
    CStageController::Create();
}

//=============================================================================
//終了
void CGame::Uninit(void)
{
    if (m_pPause != NULL)
    {//終了、NULLにする
        m_pPause->Uninit();
        delete m_pPause;
        m_pPause = NULL;
    }

    //配列数を取得
    int nWallNum = sizeof(m_apObjxWall) / sizeof(m_apObjxWall[0]);

    for (int nCntWall = 0; nCntWall < nWallNum; nCntWall++)
    {//NULLにする
        m_apObjxWall[nCntWall] = NULL;
    }

    //配列数を取得
    int nFloorNum = sizeof(m_apObjxFloor) / sizeof(m_apObjxFloor[0]);

    for (int nCntFloor = 0; nCntFloor < nFloorNum; nCntFloor++)
    {//NULLにする
        m_apObjxFloor[nCntFloor] = NULL;
    }

    //配列数を取得
    int nItemNum = sizeof(m_apObjxItem) / sizeof(m_apObjxItem[0]);

    for (int nCntItem = 0; nCntItem < nItemNum; nCntItem++)
    {//NULLにする
        m_apObjxItem[nCntItem] = NULL;
    }
    m_nCntItem = 0;
    m_nItemGetCount = 0;

    // コア配列も消去して、次回ステージ開始時に残らないようにする
    int nCoreNum = sizeof(m_apObjxCore) / sizeof(m_apObjxCore[0]);
    for (int nCntCore = 0; nCntCore < nCoreNum; ++nCntCore)
    {
        m_apObjxCore[nCntCore] = NULL;
    }
    m_nCntCore = 0;

    //BGMを停止
    CSound::StopSound(CSound::SOUND_LABEL_GAMEBGM);

    //解放されるターゲットへの参照と配列数を残さない。
    for (int nCntTarget = 0; nCntTarget < MAX_TARGET; ++nCntTarget)
    {
        m_pTarget[nCntTarget] = NULL;
    }
    m_nCntTraget = 0;

    for (int nCntWallPoly = 0; nCntWallPoly < 10; ++nCntWallPoly)
    {
        m_pWall[nCntWallPoly] = NULL;
    }
    m_nCntWall = 0;
    m_nCntModelWall = 0;
    m_nCntModelFloor = 0;

    //すべて破棄
    CObject::ReleaseAll();

    //ゲーム中のデータチップ表示用スコアへの参照をクリアする。
    g_pDataChipCountScore = NULL;

    //各テクスチャの破棄
    CNumber::Unload();
    CBullet::Unload();
    CEffect::Unload();
}

//=============================================================================
//更新
void CGame::Update(void)
{
    //キー入力
    CInputKeyboard* pInputKey = CManager::GetInputKeyboard();

    //フェードを取得
    CFade* pFade = CManager::GetFade();

    if (m_pPause != NULL)
    {//ポーズのアップデート
        m_pPause->Update();
    }

    //データチップを取得した数だけ表示を更新する。
    if (g_pDataChipCountScore != NULL)
    {
        g_pDataChipCountScore->SetScore(m_nItemGetCount * 100000);
    }

    CManager::GetDebugproc()->PrintDebugProc("\nターゲットの数:%d\n", m_nCntTraget);
}

int CGame::GetClearTime(void)
{
    return m_nClearTime;
}

void CGame::RecordClearTime(void)
{
    if (m_pTimer == NULL)
    {
        return;
    }
    m_nClearTime = 180 - m_pTimer->GetTimer();

    //CGame::Uninit()で取得数がリセットされる前にクリア時の取得数を保存する。
    m_nClearItemCount = m_nItemGetCount;
    if (m_nClearTime < 1)
    {
        m_nClearTime = 1;
    }
}

//=============================================================================
//敵が新しく警戒状態へ入った回数を加算する。
void CGame::AddAlertCount(void)
{
    ++m_nAlertCount;
}

//=============================================================================
//集計シーンで確定した各スコアを保持する。
void CGame::SetTallyResult(int timeBonus, int alertPenalty, int finalScore)
{
    m_nTimeBonus = max(0, timeBonus);
    m_nAlertPenalty = max(0, alertPenalty);
    m_nFinalScore = max(0, finalScore);
}

//=============================================================================
//描画
void CGame::Draw(void)
{
}

//=============================================================================
//CGame 内の人間減算・配列整理処理
void CGame::SubTarget(CTarget* pTarget)
{
    if (pTarget == NULL) return;

    for (int nCntIdx = 0; nCntIdx < m_nCntTraget; nCntIdx++)
    {
        if (m_pTarget[nCntIdx] == pTarget)
        {
            //削除対象の場所に配列の「最後尾の要素」を上書きして詰める
            m_pTarget[nCntIdx] = m_pTarget[m_nCntTraget - 1];
            m_pTarget[m_nCntTraget - 1] = NULL;
            m_nCntTraget--;
            break;
        }
    }
}

//=============================================================================
//回収済みアイテムを配列から削除する
void CGame::SubItem(CObjectX* pItem)
{
    if (pItem == NULL) return;

    for (int nCntItem = 0; nCntItem < m_nCntItem; nCntItem++)
    {
        if (m_apObjxItem[nCntItem] == pItem)
        {
            //末尾のアイテムを削除位置に移動
            m_apObjxItem[nCntItem] = m_apObjxItem[m_nCntItem - 1];
            m_apObjxItem[m_nCntItem - 1] = NULL;
            m_nCntItem--;
            break;
        }
    }
}

//=============================================================================
//破壊済みコアを配列から削除する
void CGame::SubCore(CObjectX* pCore)
{
    if (pCore == NULL) return;

    bool bRemoved = false;

    for (int nCntCore = 0; nCntCore < m_nCntCore; nCntCore++)
    {
        if (m_apObjxCore[nCntCore] == pCore)
        {
            //末尾のコアを削除位置に移動
            m_apObjxCore[nCntCore] = m_apObjxCore[m_nCntCore - 1];
            m_apObjxCore[m_nCntCore - 1] = NULL;
            m_nCntCore--;
            bRemoved = true;
            break;
        }
    }

    //実際にコアを削除できていて、残りが0個になった場合だけクリアする。
    //コアが配置されていない状態で、誤ってクリアになることを防ぐ。
    if (bRemoved == true && m_nCntCore == 0 && s_bCoreClearStarted == false)
    {
        s_bCoreClearStarted = true;

        //クリア時間を記録してから、既存のクリアシーンへ遷移する。
        RecordClearTime();

        CScene* pScene = CManager::GetScene();
        CFade* pFade = CManager::GetFade();

        if (pScene != NULL &&
            pScene->GetMode() == CScene::MODE_GAME &&
            pFade != NULL)
        {
            pFade->SetFade(CScene::MODE_CLEAR);
        }
    }
}

//=============================================================================
//オブジェクトファイルの読み込み
HRESULT CGame::LoadObject(const std::string& fileName)
{
    FILE* pFile = fopen(fileName.c_str(), "r");

    if (pFile == NULL)
    {//読み込み失敗
        return E_FAIL;
    }

    static char aStr[MAX_STRING] = {};
    static char aStrCpy[MAX_STRING] = {};
    static char* pStart = NULL;
    static char aObjPath[FILE_MAX] = {};
    static char aTexPath[FILE_MAX] = {};
    static char aModelType[FILE_MAX] = {};
    int nIdx = 0;
    int nParent = 0;

    enum
    {//ローカルタイプ
        OBJECT_TYPE_PLAYER = 0,
        OBJECT_TYPE_FIELD,
        OBJECT_TYPE_WALL,
        OBJECT_TYPE_TARGET,
        OBJECT_TYPE_MODELWALL,
        OBJECT_TYPE_MODEL,
        OBJECT_TYPE_MODELFLOOR,
        OBJECT_TYPE_ITEM,
        OBJECT_TYPE_CORE,
        OBJECT_TYPE_MODELVENT = 9
    };

    int type = -1;
    D3DXVECTOR3 pos = { 0.0f,0.0f,0.0f };
    D3DXVECTOR3 size = { 0.0f,0.0f,0.0f };
    D3DXVECTOR3 rot = { 0.0f,0.0f,0.0f };
    int ObjXCount = 1;
    float ObjXSpacing = 0.0f;
    D3DXVECTOR3 ObjXDirection = { 0.0f,0.0f,0.0f };
    int nCntFileName = 0;
    int nCntModel = 0;
    int nLoadedObjects = 0;

    while (true)
    {
        memset(aStr, 0, sizeof(aStr));
        (void)fgets(aStr, sizeof(aStr), pFile);
        if (strstr(aStr, LOAD_START) != NULL)
        {
            break;
        }
        if (feof(pFile) != NULL)
        {
            fclose(pFile);
            return E_FAIL;
        }
    }

    while (true)
    {
        memset(aStr, 0, sizeof(aStr));
        memset(aStrCpy, 0, sizeof(aStrCpy));
        (void)fgets(aStr, sizeof(aStr), pFile);
        LoadEnableString(&aStrCpy[0], &aStr[0]);
        if (strstr(aStr, LOAD_NUMMODEL))
        {
            if ((pStart = strchr(aStr, '=')) == NULL)
            {
                continue;
            }
            (void)sscanf(pStart + 1, "%d", &nCntModel);
            break;
        }
    }

    while (true)
    {
        memset(aStr, 0, sizeof(aStr));
        memset(aStrCpy, 0, sizeof(aStrCpy));
        (void)fgets(aStr, sizeof(aStr), pFile);
        LoadEnableString(&aStrCpy[0], &aStr[0]);

        if (strstr(aStr, LOAD_OBJECT))
        {
            while (true)
            {
                if (nLoadedObjects >= nCntModel)
                {
                    break;
                }

                memset(aStr, 0, sizeof(aStr));
                memset(aStrCpy, 0, sizeof(aStrCpy));
                (void)fgets(aStr, sizeof(aStr), pFile);
                LoadEnableString(&aStrCpy[0], &aStr[0]);
                if (strstr(aStr, "WALL_COUNT") != NULL)
                {
                    if ((pStart = strchr(aStr, '=')) != NULL)
                    {
                        (void)sscanf(pStart + 1, "%d", &ObjXCount);
                    }
                    continue;
                }
                if (strstr(aStr, "WALL_DIRECTION") != NULL)
                {
                    if ((pStart = strchr(aStr, '=')) != NULL)
                    {
                        (void)sscanf(pStart + 1, "%f %f %f", &ObjXDirection.x, &ObjXDirection.y, &ObjXDirection.z);
                    }
                    continue;
                }
                if (strstr(aStr, "WALL_SPACING") != NULL)
                {
                    if ((pStart = strchr(aStr, '=')) != NULL)
                    {
                        (void)sscanf(pStart + 1, "%f", &ObjXSpacing);
                    }
                    continue;
                }
                if (strstr(aStr, LOAD_TYPE))
                {
                    if ((pStart = strchr(aStr, '=')) == NULL)
                    {
                        continue;
                    }
                    (void)sscanf(pStart + 1, "%d", &type);
                    continue;
                }
                if (strstr(aStr, LOAD_MODELKIND))
                {
                    if ((pStart = strchr(aStr, '=')) == NULL)
                    {
                        continue;
                    }
                    (void)sscanf(pStart + 1, "%s", &aModelType);
                }
                if (strstr(aStr, LOAD_OBJECTFILE))
                {
                    if ((pStart = strchr(aStr, '=')) == NULL)
                    {
                        continue;
                    }
                    (void)sscanf(pStart + 1, "%s", &aObjPath);
                }
                if (strstr(aStr, LOAD_TEXTUREFILE))
                {
                    if ((pStart = strchr(aStr, '=')) == NULL)
                    {
                        continue;
                    }
                    (void)sscanf(pStart + 1, "%s", &aTexPath);
                }
                if (strstr(aStr, LOAD_POS))
                {
                    if ((pStart = strchr(aStr, '=')) == NULL)
                    {
                        continue;
                    }
                    (void)sscanf(pStart + 1, "%f %f %f", &pos.x, &pos.y, &pos.z);
                    continue;
                }
                if (strstr(aStr, LOAD_SIZE))
                {
                    if ((pStart = strchr(aStr, '=')) == NULL)
                    {
                        continue;
                    }
                    (void)sscanf(pStart + 1, "%f %f %f", &size.x, &size.y, &size.z);
                    continue;
                }
                if (strstr(aStr, LOAD_ROT))
                {
                    if ((pStart = strchr(aStr, '=')) == NULL)
                    {
                        continue;
                    }
                    (void)sscanf(pStart + 1, "%f %f %f", &rot.x, &rot.y, &rot.z);
                    continue;
                }

                if (strcmp(aStrCpy, LOAD_OBJECTEND) == 0)
                {
                    switch (type)
                    {
                    case OBJECT_TYPE_PLAYER:
                        LoadPlayer(pos, rot, size);
                        break;
                    case OBJECT_TYPE_FIELD:
                        LoadField(aTexPath, pos, size, rot);
                        break;
                    case OBJECT_TYPE_WALL:
                        LoadWall(aTexPath, pos, size, rot);
                        break;
                    case OBJECT_TYPE_TARGET:
                        LoadTarget(pos, rot);
                        break;
                    case OBJECT_TYPE_MODELWALL:
                    case OBJECT_TYPE_MODELFLOOR:
                    case OBJECT_TYPE_MODELVENT:
                    {
                        CObjectX::TYPE objType = CObjectX::TYPE_WALL;

                        if (type == OBJECT_TYPE_MODELFLOOR)
                        {
                            objType = CObjectX::TYPE_FLOOR;
                        }
                        else if (type == OBJECT_TYPE_MODELVENT)
                        {
                            objType = CObjectX::TYPE_VENT;
                        }

                        //壁と床・ベントで、それぞれの配列容量を確認する
                        int& nCurrentCount =
                            (objType == CObjectX::TYPE_WALL) ?
                            m_nCntModelWall : m_nCntModelFloor;

                        const int nMaxCount =
                            (objType == CObjectX::TYPE_WALL) ?
                            MAX_WALL : MAX_FLOOR;

                        for (int ObjXIndex = 0;
                            ObjXIndex < ObjXCount && nCurrentCount < nMaxCount;
                            ++ObjXIndex)
                        {
                            D3DXVECTOR3 ObjXPos = pos;

                            ObjXPos.x += ObjXDirection.x * ObjXSpacing * ObjXIndex;
                            ObjXPos.y += ObjXDirection.y * ObjXSpacing * ObjXIndex;
                            ObjXPos.z += ObjXDirection.z * ObjXSpacing * ObjXIndex;

                            LoadObjectX(objType, aObjPath, ObjXPos, rot, size);
                        }
                    }
                    break;
                    case OBJECT_TYPE_ITEM:
                    {
                        for (int ObjXIndex = 0; ObjXIndex < ObjXCount && m_nCntItem < MAX_ITEM; ++ObjXIndex)
                        {
                            D3DXVECTOR3 ObjXPos = pos;
                            ObjXPos.x += ObjXDirection.x * ObjXSpacing * ObjXIndex;
                            ObjXPos.y += ObjXDirection.y * ObjXSpacing * ObjXIndex;
                            ObjXPos.z += ObjXDirection.z * ObjXSpacing * ObjXIndex;
                            LoadObjectX(CObjectX::TYPE_ITEM, aObjPath, ObjXPos, rot, size);
                        }
                    }
                    break;
                    case OBJECT_TYPE_CORE:
                    {
                        for (int ObjXIndex = 0; ObjXIndex < ObjXCount && m_nCntCore < MAX_CORE; ++ObjXIndex)
                        {
                            D3DXVECTOR3 ObjXPos = pos;
                            ObjXPos.x += ObjXDirection.x * ObjXSpacing * ObjXIndex;
                            ObjXPos.y += ObjXDirection.y * ObjXSpacing * ObjXIndex;
                            ObjXPos.z += ObjXDirection.z * ObjXSpacing * ObjXIndex;
                            LoadObjectX(CObjectX::TYPE_CORE, aObjPath, ObjXPos, rot, size);
                        }
                    }
                    break;
                    }

                    nLoadedObjects++;
                    memset(&pos, NULL, sizeof(D3DXVECTOR3));
                    memset(&size, NULL, sizeof(D3DXVECTOR3));
                    memset(&rot, NULL, sizeof(D3DXVECTOR3));
                    ObjXCount = 1;
                    ObjXSpacing = 0.0f;
                    ObjXDirection = D3DXVECTOR3(0.0f, 0.0f, 0.0f);
                    nIdx = 0;
                    nParent = 0;
                    type = -1;
                    break;
                }
            }
        }

        if (strcmp(aStrCpy, LOAD_END) == 0)
        {
            fclose(pFile);
            break;
        }
    }

    return S_OK;
}

//=============================================================================
//プレイヤー情報読み込み
void CGame::LoadPlayer(D3DXVECTOR3 pos, D3DXVECTOR3 rot, D3DXVECTOR3 size)
{
    m_pPlayer = CPlayer::Create(pos, size);
    CCamera* pCamera = CManager::GetCamera();
    if (m_pPlayer != NULL)
    {
        D3DXVECTOR3 cameraRot = pCamera->GetRotation();
        cameraRot.y = rot.y - D3DX_PI;
        pCamera->SetRotation(cameraRot);
        m_pPlayer->SetRotation(rot);
    }
}

//=============================================================================
//床情報読み込み
void CGame::LoadField(const char* texPath, D3DXVECTOR3 pos, D3DXVECTOR3 size, D3DXVECTOR3 rot)
{
    m_pField = CField::Create(texPath, pos, size, rot, CField::TYPE_FLOOR);
}

//=============================================================================
//壁情報読み込み
void CGame::LoadWall(const char* texPath, D3DXVECTOR3 pos, D3DXVECTOR3 size, D3DXVECTOR3 rot)
{
    m_pWall[m_nCntWall++] = CWall::Create(texPath, pos, size, rot);
}

//=============================================================================
//ターゲット情報読み込み
void CGame::LoadTarget(const D3DXVECTOR3 pos, const D3DXVECTOR3 rot)
{
    if (m_nCntTraget < 0 || m_nCntTraget >= MAX_TARGET)
    {
        return;
    }

    m_pTarget[m_nCntTraget++] = CTarget::Create(CTarget::TYPE_FAN, pos, rot);
}

//=============================================================================
//objectX情報読み込み
void CGame::LoadObjectX(const CObjectX::TYPE type, const char* objPath, D3DXVECTOR3 pos, D3DXVECTOR3 rot, D3DXVECTOR3 scale)
{
    if (objPath == NULL)
    {
        return;
    }

    if (type == CObjectX::TYPE_WALL)
    {
        if (m_nCntModelWall < 0 || m_nCntModelWall >= MAX_WALL) return;
        if (m_apObjxWall[m_nCntModelWall] != NULL) return;
        m_apObjxWall[m_nCntModelWall] = CObjectX::Create(type, objPath, pos, rot, scale);
        m_nCntModelWall++;
    }
    else if (type == CObjectX::TYPE_FLOOR || type == CObjectX::TYPE_VENT)
    {
        if (m_nCntModelFloor < 0 || m_nCntModelFloor >= MAX_FLOOR) return;
        if (m_apObjxFloor[m_nCntModelFloor] != NULL) return;
        m_apObjxFloor[m_nCntModelFloor] = CObjectX::Create(type, objPath, pos, rot, scale);
        m_nCntModelFloor++;
    }
    else if (type == CObjectX::TYPE_ITEM)
    {
        if (m_nCntItem < 0 || m_nCntItem >= MAX_ITEM) return;
        if (m_apObjxItem[m_nCntItem] != NULL) return;
        m_apObjxItem[m_nCntItem] = CObjectX::Create(type, objPath, pos, rot, scale);
        m_nCntItem++;
    }
    else if (type == CObjectX::TYPE_CORE)
    {
        // コア配列の容量を超えないようMAX_COREで制限する
        if (m_nCntCore < 0 || m_nCntCore >= MAX_CORE) return;
        if (m_apObjxCore[m_nCntCore] != NULL) return;
        CObjectX* pCore = CObjectX::Create(type, objPath, pos, rot, scale);
        if (pCore != NULL)
        {
            m_apObjxCore[m_nCntCore] = pCore;
            m_nCntCore++;
        }
    }
}

//=============================================================================
//有効文字抜き出し処理
void CGame::LoadEnableString(char* aStrCpy, char* pStart)
{
    while (true)
    {
        if (*pStart == '\n')
        {
            pStart++;
            continue;
        }
        else if (*pStart == '	')
        {
            pStart++;
            continue;
        }
        else if (*pStart == 0x32)
        {
            pStart++;
            continue;
        }
        else if (*pStart == '#' || *pStart == '\0')
        {
            break;
        }
        else
        {
            strncat(aStrCpy, pStart, 1);
            pStart++;
        }
    }
}
