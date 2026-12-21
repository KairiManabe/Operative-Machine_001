//=============================================================================
//
// 弾の出力処理[bullet.cpp]
//
// Author : 眞鍋快陸
//
//=============================================================================

//インクルードファイル---------------------------------------------------------
#include "bullet.h"

#include "manager.h"
#include "renderer.h"
#include "debugproc.h"
#include "input.h"
#include "texture.h"
#include "color.h"
#include "sound.h"

#include "game.h"
#include "tutorial.h"
#include "scene.h"
#include "player.h"
#include "noise.h"

#include "score.h"
#include "target.h"
#include "effect.h"
#include "effectmodel.h"
#include "particle.h"
#include "wall.h"

//静的メンバ変数宣言-----------------------------------------------------------
int CBullet::m_nIdxTexture = -1;
float CBullet::m_fCollisionSize = 10.0f;


//=============================================================================
// コア破壊時の爆発・破片生成
static void CreateCoreExplosion(const D3DXVECTOR3& pos)
{
    // コアの破片を周囲へ飛ばす
    for (int nFragment = 0; nFragment < 8; ++nFragment)
    {
        const float angle = D3DX_PI * 2.0f * (float)nFragment / 8.0f;
        const float speed = 2.5f + (float)(nFragment % 3) * 0.8f;

        D3DXVECTOR3 move(
            cosf(angle) * speed,
            3.0f + (float)(nFragment % 3),
            sinf(angle) * speed);

        // 既存の破壊モデルを使って、短時間だけ破片を表示する
        CEffectModel::Create(
            CEffectModel::EFFECT_BREAK,
            "",
            pos,
            move,
            75);
    }

    //赤い粒子を発生させ、コアが爆発したことを分かりやすくする
    CParticle::Create(CEffect::TEX_CIRCLE, CParticle::TYPE_GATE, pos,
        D3DXVECTOR3(32.0f, 14.0f, 0.0f), COLOR_RED, 18, 16);
}

//=============================================================================
//コンストラクタ
CBullet::CBullet(void)
{
    //値をクリア(初期化)
    m_move = D3DXVECTOR3(0.0f, 0.0f, 0.0f);
    m_straightMove = D3DXVECTOR3(0.0f, 0.0f, 0.0f);
    m_fDistanceToStraight = 0.0f;
    m_bHasStraightMove = false;
    m_nLife = 0;
}

//=============================================================================
//デストラクタ
CBullet::~CBullet()
{
}

//=============================================================================
//弾の読み込み
HRESULT CBullet::Load(void)
{
    CTexture* pTexture = CManager::GetTexture();
    if (pTexture == NULL)
    {
        return E_FAIL;
    }

    m_nIdxTexture = pTexture->Register("data/TEXTURE/bullet000.png");
    return (m_nIdxTexture >= 0) ? S_OK : E_FAIL;
}

//=============================================================================
//アンロード
void CBullet::Unload(void)
{
    m_nIdxTexture = -1;
}

//=============================================================================
//弾の生成処理
CBullet* CBullet::Create(D3DXVECTOR3 pos, D3DXVECTOR3 size, D3DXVECTOR3 move, const int nLife, const D3DXVECTOR3& straightMove, float distanceToStraight)
{
    CBullet* pBullet = new CBullet;
    if (pBullet == NULL)
    {
        return NULL;
    }

    pBullet->m_pos = pos;
    pBullet->m_size = size;
    pBullet->m_move = move;
    pBullet->m_straightMove = straightMove;
    pBullet->m_fDistanceToStraight = distanceToStraight;

    if (distanceToStraight > 0.0f && D3DXVec3LengthSq(&straightMove) > 0.0001f)
    {
        pBullet->m_bHasStraightMove = true;
    }

    pBullet->m_nLife = nLife;

    if (FAILED(pBullet->Init(pos, size)))
    {
        pBullet->Uninit();
        return NULL;
    }

    //弾の生成が成立したとき、プレイヤーの足元から銃声ノイズを発生させる。
    //弾の発射位置はプレイヤーから離れているため、プレイヤー座標を取得して使う。
    CScene* pScene = CManager::GetScene();
    CPlayer* pPlayer = NULL;

    if (pScene != NULL)
    {
        if (pScene->GetMode() == CScene::MODE_GAME)
        {
            pPlayer = CGame::GetPlayer();
        }
        else if (pScene->GetMode() == CScene::MODE_TUTORIAL)
        {
            pPlayer = CTutorial::GetPlayer();
        }
    }

    if (pPlayer != NULL)
    {
        CNoise::Create(pPlayer->GetPosition(), COLOR_RED);
    }

    return pBullet;
}

//=============================================================================
//弾の初期化
HRESULT CBullet::Init(D3DXVECTOR3 pos, D3DXVECTOR3 size)
{
    SetType(TYPE_BULLET);

    //ビルボードの初期化
    HRESULT hr = CBillboard::Init(pos, D3DXVECTOR3(size.x / 2.5f, size.y / 2.5f, size.z));
    if (FAILED(hr))
    {
        return hr;
    }

    CTexture* pTexture = CManager::GetTexture();
    if (pTexture == NULL || m_nIdxTexture < 0)
    {
        return E_FAIL;
    }
    BindTexture(pTexture->GetAddres(m_nIdxTexture));
    return S_OK;
}

//=============================================================================
//弾の終了
void CBullet::Uninit(void)
{
    CBillboard::Uninit();
}

//=============================================================================
//弾の描画
void CBullet::Draw(void)
{
    CBillboard::Draw();
}

//=============================================================================
//弾の更新
void CBullet::Update(void)
{
    if (m_nLife <= 0)
    {
        Uninit();
        return;
    }

    //-----------------------------------------------------------------------------------
    //発射位置から照準レイ上の点まで飛ばし、到達後は照準レイに沿って直進させる
    //-----------------------------------------------------------------------------------
    CEffect::Create(CEffect::TEX_NONE, m_pos, D3DXVECTOR3(0.0f, 0.0f, 0.0f), D3DXVECTOR3(5.0f, 5.0f, 0.0f), COLOR_NORMAL, 10);

    //クロスヘアからまっすぐ飛ばす処理
    const D3DXVECTOR3 previousPos = m_pos;
    D3DXVECTOR3 frameMove = m_move;
    const float speed = D3DXVec3Length(&m_move);

    if (m_bHasStraightMove && speed > 0.0001f)
    {
        if (m_fDistanceToStraight <= speed)
        {//合流点に到達したら、残りの移動量を照準レイ方向へ進める
            D3DXVECTOR3 approachDirection = m_move / speed;
            D3DXVECTOR3 straightDirection = m_straightMove;

            D3DXVec3Normalize(&straightDirection, &straightDirection);

            const float approachDistance = m_fDistanceToStraight;
            frameMove = approachDirection * approachDistance + straightDirection * (speed - approachDistance);
            m_move = m_straightMove;
            m_bHasStraightMove = false;
        }
        else
        {
            m_fDistanceToStraight -= speed;
        }
    }

    m_pos += frameMove;
    SetPosition(m_pos);
    m_nLife--;

    CWall** pWall = (CManager::GetScene()->GetMode() == CScene::MODE_GAME) ? CGame::GetWall() : CTutorial::GetWall();

    CObjectX** walls = NULL;
    int wallCount = 0;

    CObjectX** floors = NULL;
    int floorCount = 0;

    CScene* pScene = CManager::GetScene();

    if (pScene->GetMode() == CScene::MODE_GAME)
    {
        walls = CGame::GetModelWall();
        wallCount = CGame::GetNumModelWall();
        floors = CGame::GetModelFloor();
        floorCount = CGame::GetNumModelFloor();
    }

    //1フレーム分の移動を細かく確認
    const D3DXVECTOR3 finalPos = m_pos;                                 //このフレームで本来到達する位置を保存
    const D3DXVECTOR3 frameDelta = finalPos - previousPos;              //前フレーム位置からの移動ベクトル
    const float frameDistance = D3DXVec3Length(&frameDelta);            //1フレーム中に進む距離
    const float collisionStep = max(1.0f, m_fCollisionSize * 0.5f);     //判定間隔を弾半径の半分以下にする
    const int collisionSamples = max(1, (int)ceilf(frameDistance / collisionStep)); //移動距離に応じた判定回数

    for (int nSample = 1; nSample <= collisionSamples; nSample++)
    {
        //前フレーム位置から到達位置まで、等間隔に弾を移動させて衝突を確認
        const float sampleRate = (float)nSample / (float)collisionSamples; //移動区間上の割合
        m_pos = previousPos + frameDelta * sampleRate;  //この判定回の弾の位置。
        CBillboard::SetPosition(m_pos);                 //描画用の基底クラス側にも同じ位置を反映

        //モデル管理された壁を先に調べ、交差した時点で弾の更新を終了
        for (int nCntWall = 0; nCntWall < wallCount; nCntWall++)
        {
            if (walls[nCntWall] != NULL && walls[nCntWall]->CollisionBullet(this) == true)
            {
                Uninit();
                return; //壁に当たった後の処理を続けない
            }
        }

        for (int nCntFloor = 0; nCntFloor < floorCount; nCntFloor++)
        {
            if (floors[nCntFloor] != NULL && floors[nCntFloor]->CollisionBullet(this) == true)
            {
                Uninit();
                return;
            }
        }

        //ポリゴン壁も同じ移動サンプル位置で調べ、すり抜けを防ぐ
        for (int nCntWall = 0; nCntWall < CWall::GetNumAll(); nCntWall++)
        {
            if (pWall[nCntWall] != NULL && pWall[nCntWall]->CollisionBullet(this) == true)
            {//壁に当たっていたら終了するy
                CParticle::Create(CEffect::TEX_CIRCLE, CParticle::TYPE_GATE, m_pos, D3DXVECTOR3(1.0f, 1.0f, 0.0f), COLOR_RED, 30, 2);
                Uninit();
                return; //壁に当たった後の処理を続けない
            }
        }


        //ゲーム中は、壁や床に遮られていない位置でコアとの衝突を調べる
        if (pScene != NULL && pScene->GetMode() == CScene::MODE_GAME)
        {
            CObjectX** pCores = CGame::GetCore();
            const int coreCount = CGame::GetNumCore();

            for (int nCntCore = 0; pCores != NULL && nCntCore < coreCount; ++nCntCore)
            {
                CObjectX* pCore = pCores[nCntCore];
                if (pCore == NULL || pCore->GetType() != CObjectX::TYPE_CORE)
                {
                    continue;
                }

                //現在のサンプル位置でコアに当たった場合
                if (pCore->CollisionBullet(this) == true)
                {
                    //モデルの境界ボックス中心を爆発位置にする
                    const D3DXVECTOR3 corePos = pCore->GetPosition();
                    const D3DXVECTOR3 coreMin = pCore->GetMinBounds();
                    const D3DXVECTOR3 coreMax = pCore->GetMaxBounds();
                    const D3DXVECTOR3 coreRot = pCore->GetRotation();

                    const float localCenterX = (coreMin.x + coreMax.x) * 0.5f;
                    const float localCenterY = (coreMin.y + coreMax.y) * 0.5f;
                    const float localCenterZ = (coreMin.z + coreMax.z) * 0.5f;
                    const float cosine = cosf(coreRot.y);
                    const float sine = sinf(coreRot.y);

                    D3DXVECTOR3 explosionPos;
                    explosionPos.x = corePos.x + localCenterX * cosine + localCenterZ * sine;
                    explosionPos.y = corePos.y + localCenterY;
                    explosionPos.z = corePos.z - localCenterX * sine + localCenterZ * cosine;

                    //管理配列から先に外し、二重に破壊されないようにする
                    CGame::SubCore(pCore);
                    pCore->Uninit();

                    //爆発と破片を生成
                    CreateCoreExplosion(explosionPos);

                    //コアを破壊したときに爆発SEを再生する
                    CSound::PlaySound(CSound::SOUND_LABEL_BOOMSE);

                    //コアに当たった弾も消す
                    Uninit();
                    return;
                }
            }
        }
    }

    //全サンプルで衝突しなかった場合だけ、本来の到達位置に戻す。
    m_pos = finalPos;
    CBillboard::SetPosition(m_pos);

    //サイズが大きい方をradiusに代入
    const float radius = (m_size.x > m_size.y) ? m_size.x : m_size.y;

    CollisionTarget(previousPos, m_pos, radius);

    CManager::GetDebugproc()->PrintDebugProc("\n弾のpos[X:%.2f | Y:%.2f | Z:%.2f]\n", m_pos.x, m_pos.y, m_pos.z);
}

//=============================================================================
//ターゲットとの当たり判定
bool CBullet::CollisionTarget(const D3DXVECTOR3& start, const D3DXVECTOR3& end, float radius)
{
    //ターゲットを順番に調べ、最初に当たったものを破壊する
    for (CObject* pObject = CObject::GetTop(TARGET_PRIORITY); pObject != NULL; )
    {
        CObject* pNext = pObject->GetNext();
        CTarget* pTarget = dynamic_cast<CTarget*>(pObject);

        if (pTarget != NULL && pTarget->CollisionBullet(start, end, radius))
        {
            pTarget->DethTarget();
            return true;
        }

        pObject = pNext;
    }

    return false;
}
