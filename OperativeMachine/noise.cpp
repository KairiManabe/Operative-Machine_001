//=============================================================================
//
// 音の発生・検知範囲[noise.cpp]
//
// 音源の足元からrange001の円形テクスチャを広げる。
// Author : 眞鍋快陸
//
//=============================================================================
#if 0
//インクルードファイル---------------------------------------------------------
#include "noise.h"

#include "manager.h"
#include "renderer.h"
#include "texture.h"

//静的メンバ変数宣言-----------------------------------------------------------
int CNoise::m_nIdxTexture = -1;

//=============================================================================
//コンストラクタ
CNoise::CNoise(int nPriority) : CObject(nPriority)
{
    m_pVtxBuff = NULL;
    m_pos = D3DXVECTOR3(0.0f, 0.0f, 0.0f);
    m_size = D3DXVECTOR3(0.0f, 0.0f, 0.0f);
    D3DXMatrixIdentity(&m_mtxWorld);

    m_fCurrentRadius = 0.0f;
    m_bReleased = false;

    SetType(TYPE_EFFECT);
}

//=============================================================================
//デストラクタ
CNoise::~CNoise()
{
    //通常はUninitで解放するが、念のため残っている場合も解放する
    if (m_pVtxBuff != NULL)
    {
        m_pVtxBuff->Release();
        m_pVtxBuff = NULL;
    }
}

//=============================================================================
//生成
CNoise* CNoise::Create(const D3DXVECTOR3& pos)
{
    //テクスチャを登録する。同じファイル名なら既存の登録番号が返る。
    CTexture* pTexture = CManager::GetTexture();
    if (pTexture == NULL)
    {
        return NULL;
    }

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
    //ノイズの中心は、発生した瞬間のプレイヤーの足元に固定する
    m_pos = pos;
    m_pos.y += 2.0f;
    m_size = size;

    CRenderer* pRenderer = CManager::GetRenderer();
    if (pRenderer == NULL || pRenderer->GetDevice() == NULL)
    {
        return E_FAIL;
    }

    LPDIRECT3DDEVICE9 pDevice = pRenderer->GetDevice();

    //円形テクスチャを貼る四角形を作る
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

    //音が届く範囲を少しずつ広げる
    m_fCurrentRadius += NOISE_EXPAND_SPEED;

    if (m_fCurrentRadius >= NOISE_MAX_RADIUS)
    {
        m_fCurrentRadius = NOISE_MAX_RADIUS;
        UpdateVertexBuffer();
        Uninit();
        return;
    }

    UpdateVertexBuffer();
}

//=============================================================================
//描画
void CNoise::Draw(void)
{
    if (m_bReleased || m_pVtxBuff == NULL || m_nIdxTexture < 0)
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

    //透明描画で変更する描画ステートを保存する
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

    //床の深度は確認しつつ、透明ポリゴンで深度を書き換えない
    pDevice->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    pDevice->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    pDevice->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
    pDevice->SetRenderState(D3DRS_ZENABLE, TRUE);
    pDevice->SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
    pDevice->SetRenderState(D3DRS_ZFUNC, D3DCMP_LESSEQUAL);

    //ワールドマトリックスを設定する
    D3DXMatrixIdentity(&m_mtxWorld);
    D3DXMatrixTranslation(&m_mtxWorld, m_pos.x, m_pos.y, m_pos.z);
    pDevice->SetTransform(D3DTS_WORLD, &m_mtxWorld);

    pDevice->SetStreamSource(0, m_pVtxBuff, 0, sizeof(VERTEX_3D));
    pDevice->SetFVF(FVF_VERTEX_3D);
    pDevice->SetTexture(0, pTexture->GetAddres(m_nIdxTexture));

    //円形の音検知範囲を描画する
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
//描画ポリゴンの大きさを更新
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
    const D3DCOLOR color = D3DCOLOR_RGBA(255, 255, 255, 190);

    //床面と同じ向きになるように、X-Z平面へ頂点を配置する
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
#endif