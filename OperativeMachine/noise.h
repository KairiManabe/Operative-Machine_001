//=============================================================================
//
// 音の発生・検知範囲[noise.h]
//
// 銃声や足音など、音を発生させる場所から円形の検知範囲を広げる。
// Author : 眞鍋快陸
//
//=============================================================================
#ifndef _NOISE_H_
#define _NOISE_H_

//インクルードファイル---------------------------------------------------------
#include "main.h"
#include "object.h"

//マクロ定義-------------------------------------------------------------------
#define NOISE_PRIORITY          (6)         //音の範囲を描画する優先順位
#define NOISE_MAX_RADIUS        (400.0f)    //音が届く最大距離
#define NOISE_EXPAND_SPEED      (8.0f)      //1フレームあたりの拡大量

//音の発生・検知範囲クラス-----------------------------------------------------
class CNoise : public CObject
{
public:
    CNoise(int nPriority = NOISE_PRIORITY);
    ~CNoise();

    //指定位置から音の範囲を発生させる
    static CNoise* Create(const D3DXVECTOR3& pos);

    HRESULT Init(D3DXVECTOR3 pos, D3DXVECTOR3 size) override;
    void Uninit(void) override;
    void Update(void) override;
    void Draw(void) override;

    void SetPosition(const D3DXVECTOR3 pos) override { m_pos = pos; }
    D3DXVECTOR3 GetPosition(void) override { return m_pos; }
    D3DXVECTOR3 GetSize(void) override
    {
        return D3DXVECTOR3(m_fCurrentRadius, 0.0f, m_fCurrentRadius);
    }

    //現在の検知半径を取得
    float GetRadius(void) const { return m_fCurrentRadius; }

    //終了処理中の範囲をターゲットが誤検知しないようにする
    bool IsActive(void) const { return !m_bReleased; }

private:
    //描画用ポリゴンの大きさを更新
    HRESULT UpdateVertexBuffer(void);

    static int m_nIdxTexture;

    LPDIRECT3DVERTEXBUFFER9 m_pVtxBuff;
    D3DXVECTOR3 m_pos;
    D3DXVECTOR3 m_size;
    D3DXMATRIX m_mtxWorld;

    float m_fCurrentRadius;
    bool m_bReleased;
};

#endif
