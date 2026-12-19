//=============================================================================
//
// 音の発生・検知範囲[noise.cpp]
//
// range001.pngを使った円形のノイズ範囲を広げる。
// 範囲に入ったターゲットは音源の方向を向き、一定時間その場で警戒する。
//
//=============================================================================

//インクルードファイル---------------------------------------------------------
#include "noise.h"

#include "manager.h"
#include "renderer.h"
#include "texture.h"
#include "target.h"
#include "scene.h"
#include "game.h"
#include "tutorial.h"
#include "player.h"

//静的メンバ変数宣言-----------------------------------------------------------
int CNoise::m_nIdxTexture = -1;

//=============================================================================
//コンストラクタ
CNoise::CNoise(int nPriority) : CObject(nPriority)
{
    m_pVtxBuff = NULL;
    m_pos = D3DXVECTOR3(0.0f, 0.0f, 0.0f);
    m_size = D3DXVECTOR3(0.0f, 0.0f, 0.0f);
    m_color = D3DXCOLOR(1.0f, 1.0f, 1.0f, 190.0f / 255.0f);
    D3DXMatrixIdentity(&m_mtxWorld);

    m_fCurrentRadius = 0.0f;
    m_bRangeFinished = false;
    m_bReleased = false;

    for (int index = 0; index < NOISE_MAX_ALERT_TARGETS; ++index)
    {
        m_apAlertTarget[index] = NULL;
        m_anAlertTimer[index] = 0;
    }

    SetType(TYPE_EFFECT);
}

//=============================================================================
//デストラクタ
CNoise::~CNoise()
{
    if (m_pVtxBuff != NULL)
    {
        m_pVtxBuff->Release();
        m_pVtxBuff = NULL;
    }
}

//=============================================================================
//生成
CNoise* CNoise::Create(const D3DXVECTOR3& pos, const D3DXCOLOR& color)
{
    CTexture* pTexture = CManager::GetTexture();
    if (pTexture == NULL)
    {
        return NULL;
    }

    //同じテクスチャが登録済みなら、既存の番号が返る
    m_nIdxTexture = pTexture->Register("data/TEXTURE/range001.png");
    if (m_nIdxTexture < 0)
    {
        return NULL;
    }

    CNoise* pNoise = new CNoise();
    if (pNoise == NULL)
    {
        return NULL;
    }

    pNoise->m_color = color;

    if (FAILED(pNoise->Init(pos, D3DXVECTOR3(0.0f, 0.0f, 0.0f))))
    {
        pNoise->Uninit();
        return NULL;
    }

    return pNoise;
}

//=============================================================================
//初期化
HRESULT CNoise::Init(D3DXVECTOR3 pos, D3DXVECTOR3 size)
{
    //発生した瞬間のプレイヤーの足元を中心位置として固定する
    m_pos = pos;
    m_pos.y += 2.0f;
    m_size = size;

    CRenderer* pRenderer = CManager::GetRenderer();
    if (pRenderer == NULL || pRenderer->GetDevice() == NULL)
    {
        return E_FAIL;
    }

    LPDIRECT3DDEVICE9 pDevice = pRenderer->GetDevice();

    //円形テクスチャを貼るための四角形ポリゴンを作成する
    if (FAILED(pDevice->CreateVertexBuffer(
        sizeof(VERTEX_3D) * 4,
        D3DUSAGE_WRITEONLY,
        FVF_VERTEX_3D,
        D3DPOOL_MANAGED,
        &m_pVtxBuff,
        NULL)))
    {
        m_pVtxBuff = NULL;
        return E_FAIL;
    }

    return UpdateVertexBuffer();
}

//=============================================================================
//終了
void CNoise::Uninit(void)
{
    if (m_bReleased)
    {
        return;
    }

    m_bReleased = true;

    if (m_pVtxBuff != NULL)
    {
        m_pVtxBuff->Release();
        m_pVtxBuff = NULL;
    }

    //CObjectの管理リストから削除対象にする
    Release();
}

//=============================================================================
//更新
void CNoise::Update(void)
{
    if (m_bReleased)
    {
        return;
    }

    //ノイズの円を最大半径まで広げる
    if (!m_bRangeFinished)
    {
        m_fCurrentRadius += NOISE_EXPAND_SPEED;

        if (m_fCurrentRadius >= NOISE_MAX_RADIUS)
        {
            m_fCurrentRadius = NOISE_MAX_RADIUS;
            m_bRangeFinished = true;
        }

        UpdateVertexBuffer();

        //範囲が広がっている間、新しく入ったターゲットを検知する
        DetectTargets();
    }

    //一度検知したターゲットは円が消えた後も警戒状態を維持する
    UpdateAlertTargets();

    //円の拡大が終わり、警戒させているターゲットもいなくなれば終了
    if (m_bRangeFinished && !HasAlertTargets())
    {
        Uninit();
    }
}

//=============================================================================
//描画
void CNoise::Draw(void)
{
    //最大半径まで広がった後は、警戒時間だけ内部処理を続けて描画しない
    if (m_bReleased || m_bRangeFinished || m_pVtxBuff == NULL || m_nIdxTexture < 0)
    {
        return;
    }

    CRenderer* pRenderer = CManager::GetRenderer();
    CTexture* pTexture = CManager::GetTexture();
    if (pRenderer == NULL || pTexture == NULL)
    {
        return;
    }

    LPDIRECT3DDEVICE9 pDevice = pRenderer->GetDevice();
    if (pDevice == NULL)
    {
        return;
    }

    //透明描画で変更する描画ステートを保存
    DWORD oldAlphaBlend = FALSE;
    DWORD oldSrcBlend = D3DBLEND_ONE;
    DWORD oldDestBlend = D3DBLEND_ZERO;
    DWORD oldZEnable = TRUE;
    DWORD oldZWriteEnable = TRUE;
    DWORD oldZFunc = D3DCMP_LESSEQUAL;

    pDevice->GetRenderState(D3DRS_ALPHABLENDENABLE, &oldAlphaBlend);
    pDevice->GetRenderState(D3DRS_SRCBLEND, &oldSrcBlend);
    pDevice->GetRenderState(D3DRS_DESTBLEND, &oldDestBlend);
    pDevice->GetRenderState(D3DRS_ZENABLE, &oldZEnable);
    pDevice->GetRenderState(D3DRS_ZWRITEENABLE, &oldZWriteEnable);
    pDevice->GetRenderState(D3DRS_ZFUNC, &oldZFunc);

    //床の深度は確認するが、透明ポリゴンで深度を書き換えない
    pDevice->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    pDevice->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    pDevice->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
    pDevice->SetRenderState(D3DRS_ZENABLE, TRUE);
    pDevice->SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
    pDevice->SetRenderState(D3DRS_ZFUNC, D3DCMP_LESSEQUAL);

    D3DXMatrixIdentity(&m_mtxWorld);
    D3DXMatrixTranslation(&m_mtxWorld, m_pos.x, m_pos.y, m_pos.z);
    pDevice->SetTransform(D3DTS_WORLD, &m_mtxWorld);

    pDevice->SetStreamSource(0, m_pVtxBuff, 0, sizeof(VERTEX_3D));
    pDevice->SetFVF(FVF_VERTEX_3D);
    pDevice->SetTexture(0, pTexture->GetAddres(m_nIdxTexture));

    pDevice->DrawPrimitive(D3DPT_TRIANGLESTRIP, 0, 2);

    //描画ステートを元に戻す
    pDevice->SetRenderState(D3DRS_ALPHABLENDENABLE, oldAlphaBlend);
    pDevice->SetRenderState(D3DRS_SRCBLEND, oldSrcBlend);
    pDevice->SetRenderState(D3DRS_DESTBLEND, oldDestBlend);
    pDevice->SetRenderState(D3DRS_ZENABLE, oldZEnable);
    pDevice->SetRenderState(D3DRS_ZWRITEENABLE, oldZWriteEnable);
    pDevice->SetRenderState(D3DRS_ZFUNC, oldZFunc);
}

//=============================================================================
//円形ポリゴンの頂点を現在の半径に合わせて更新
HRESULT CNoise::UpdateVertexBuffer(void)
{
    if (m_pVtxBuff == NULL)
    {
        return E_FAIL;
    }

    VERTEX_3D* pVtx = NULL;
    if (FAILED(m_pVtxBuff->Lock(0, 0, (void**)&pVtx, 0)))
    {
        return E_FAIL;
    }

    const float radius = m_fCurrentRadius;
    const D3DCOLOR color = m_color;

    //床面と同じ向きになるよう、X-Z平面へ頂点を置く
    pVtx[0].pos = D3DXVECTOR3(-radius, 0.0f, radius);
    pVtx[1].pos = D3DXVECTOR3(radius, 0.0f, radius);
    pVtx[2].pos = D3DXVECTOR3(-radius, 0.0f, -radius);
    pVtx[3].pos = D3DXVECTOR3(radius, 0.0f, -radius);

    for (int index = 0; index < 4; ++index)
    {
        pVtx[index].nor = D3DXVECTOR3(0.0f, 1.0f, 0.0f);
        pVtx[index].col = color;
    }

    pVtx[0].tex = D3DXVECTOR2(0.0f, 0.0f);
    pVtx[1].tex = D3DXVECTOR2(1.0f, 0.0f);
    pVtx[2].tex = D3DXVECTOR2(0.0f, 1.0f);
    pVtx[3].tex = D3DXVECTOR2(1.0f, 1.0f);

    m_pVtxBuff->Unlock();
    return S_OK;
}

//=============================================================================
//現在の範囲に入ったターゲットを記録
void CNoise::DetectTargets(void)
{
    CObject* pObject = CObject::GetTop(TARGET_PRIORITY);
    const float radiusSq = m_fCurrentRadius * m_fCurrentRadius;

    while (pObject != NULL)
    {
        CTarget* pTarget = dynamic_cast<CTarget*>(pObject);
        if (pTarget != NULL && pTarget->IsStageControlAvailable())
        {
            const D3DXVECTOR3 targetPos = pTarget->GetPosition();

            //階をまたいだ誤検知を防ぎ、同じ床の高さだけを対象にする
            if (fabsf(targetPos.y - m_pos.y) <= 100.0f)
            {
                const float dx = targetPos.x - m_pos.x;
                const float dz = targetPos.z - m_pos.z;

                if ((dx * dx + dz * dz) <= radiusSq)
                {
                    //同じターゲットを重複登録しない
                    bool alreadyAdded = false;
                    for (int index = 0; index < NOISE_MAX_ALERT_TARGETS; ++index)
                    {
                        if (m_apAlertTarget[index] == pTarget)
                        {
                            alreadyAdded = true;
                            break;
                        }
                    }

                    if (!alreadyAdded)
                    {
                        for (int index = 0; index < NOISE_MAX_ALERT_TARGETS; ++index)
                        {
                            if (m_apAlertTarget[index] == NULL)
                            {
                                m_apAlertTarget[index] = pTarget;
                                m_anAlertTimer[index] = NOISE_ALERT_FRAMES;
                                break;
                            }
                        }
                    }
                }
            }
        }

        pObject = pObject->GetNext();
    }
}

//=============================================================================
//ターゲットがまだオブジェクトリストに存在するか確認
bool CNoise::IsTargetRegistered(const CTarget* pTarget) const
{
    if (pTarget == NULL)
    {
        return false;
    }

    //削除済みポインタを参照しないよう、アドレスだけを比較する
    CObject* pObject = CObject::GetTop(TARGET_PRIORITY);
    while (pObject != NULL)
    {
        if (pObject == pTarget)
        {
            return true;
        }
        pObject = pObject->GetNext();
    }

    return false;
}

//=============================================================================
//記録したターゲットを警戒状態に保つ
void CNoise::UpdateAlertTargets(void)
{
    // ノイズ発生時の位置ではなく、現在のプレイヤー位置を追跡先にする。
    D3DXVECTOR3 alertPlayerPos = m_pos;
    CScene* pScene = CManager::GetScene();
    CPlayer* pPlayer = NULL;
    if (pScene != NULL && pScene->GetMode() == CScene::MODE_GAME)
    {
        pPlayer = CGame::GetPlayer();
    }
    else if (pScene != NULL && pScene->GetMode() == CScene::MODE_TUTORIAL)
    {
        pPlayer = CTutorial::GetPlayer();
    }
    if (pPlayer != NULL)
    {
        alertPlayerPos = pPlayer->GetPosition();
    }

    for (int index = 0; index < NOISE_MAX_ALERT_TARGETS; ++index)
    {
        CTarget* pTarget = m_apAlertTarget[index];
        if (pTarget == NULL)
        {
            continue;
        }

        //ターゲットが既に破棄されている場合はポインタを破棄する
        if (!IsTargetRegistered(pTarget))
        {
            m_apAlertTarget[index] = NULL;
            m_anAlertTimer[index] = 0;
            continue;
        }

        if (!pTarget->IsStageControlAvailable())
        {
            m_apAlertTarget[index] = NULL;
            m_anAlertTimer[index] = 0;
            continue;
        }

        if (m_anAlertTimer[index] > 0)
        {
            //ターゲットは音源の方向を向き、既存の旋回状態を使ってその場に留まる
            pTarget->SetNoiseAlert(alertPlayerPos);
            --m_anAlertTimer[index];
        }

        if (m_anAlertTimer[index] <= 0)
        {
            m_apAlertTarget[index] = NULL;
            m_anAlertTimer[index] = 0;
        }
    }
}

//=============================================================================
//記録中のターゲットが残っているか確認
bool CNoise::HasAlertTargets(void) const
{
    for (int index = 0; index < NOISE_MAX_ALERT_TARGETS; ++index)
    {
        if (m_apAlertTarget[index] != NULL)
        {
            return true;
        }
    }
    return false;
}
