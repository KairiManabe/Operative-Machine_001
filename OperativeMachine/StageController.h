//=============================================================================
// ステージ専用コントローラー [StageController.h]
//
// ステージに配置した特定のターゲットを制御するクラス。
// ターゲット本体の移動・索敵・衝突処理は変更せず、
// ステージ側から位置と向きを固定する。
//=============================================================================
#ifndef _STAGE_CONTROLLER_H_
#define _STAGE_CONTROLLER_H_

#include "object.h"

class CTarget;

//----------------------------------------------------------------------------- 
// ステージコントローラー
class CStageController : public CObject
{
public:
    CStageController();
    ~CStageController();

    static CStageController* Create(void);

    HRESULT Init(D3DXVECTOR3 pos, D3DXVECTOR3 size);
    void Uninit(void);
    void Update(void);
    void Draw(void);

    void SetPosition(const D3DXVECTOR3 pos);
    D3DXVECTOR3 GetPosition(void);
    D3DXVECTOR3 GetSize(void);

private:
    static CStageController* m_pInstance;
    CTarget* m_pControlledTarget;
    D3DXVECTOR3 m_homePosition;
    D3DXVECTOR3 m_homeRotation;
    D3DXVECTOR3 m_pos;
    D3DXVECTOR3 m_size;
    int m_nFrame;
    bool m_bReleased;
};

#endif
