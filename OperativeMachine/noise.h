//=============================================================================
//
// 音の発生・検知範囲[noise.h]
//
// 銃声などの音を発生位置から広げ、範囲に入ったターゲットを警戒させる。
//
//=============================================================================
#ifndef _NOISE_H_
#define _NOISE_H_

//インクルードファイル---------------------------------------------------------
#include "main.h"
#include "object.h"

//マクロ定義-------------------------------------------------------------------
#define NOISE_PRIORITY              (6)         //描画・更新の優先順位
#define NOISE_MAX_RADIUS            (600.0f)    //音が届く最大距離    //音が届く最大距離
#define NOISE_EXPAND_SPEED          (8.0f)      //1フレームあたりの拡大量
#define NOISE_ALERT_FRAMES          (480)       //警戒を維持するフレーム数(約8秒)
#define NOISE_MAX_ALERT_TARGETS     (100)       //同時に記録できるターゲット数

//前方宣言---------------------------------------------------------------------
class CTarget;

//音の発生・検知範囲クラス-----------------------------------------------------
class CNoise : public CObject
{
public:
    CNoise(int nPriority = NOISE_PRIORITY);
    ~CNoise();

    //指定位置からノイズを発生させる
    static CNoise* Create(
        const D3DXVECTOR3& pos,
        const D3DXCOLOR& color = D3DXCOLOR(1.0f, 1.0f, 1.0f, 190.0f / 255.0f));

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

    float GetRadius(void) const { return m_fCurrentRadius; }

private:
    //円形ポリゴンの頂点を現在の半径に合わせて更新
    HRESULT UpdateVertexBuffer(void);

    //現在の範囲に入ったターゲットを記録
    void DetectTargets(void);

    //記録したターゲットを警戒状態に保つ
    void UpdateAlertTargets(void);

    //ターゲットがまだオブジェクトリストに存在するか確認
    bool IsTargetRegistered(const CTarget* pTarget) const;

    //記録中のターゲットが残っているか確認
    bool HasAlertTargets(void) const;

    static int m_nIdxTexture;

    LPDIRECT3DVERTEXBUFFER9 m_pVtxBuff;
    D3DXVECTOR3 m_pos;
    D3DXVECTOR3 m_size;
    D3DXCOLOR m_color;
    D3DXMATRIX m_mtxWorld;

    float m_fCurrentRadius;
    bool m_bRangeFinished;
    bool m_bReleased;

    CTarget* m_apAlertTarget[NOISE_MAX_ALERT_TARGETS];
    int m_anAlertTimer[NOISE_MAX_ALERT_TARGETS];
};

#endif
