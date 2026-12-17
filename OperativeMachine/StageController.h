//=============================================================================
// ステージ専用コントローラー [StageController.h]
// 
// Author : 眞鍋快陸
// 
// ステージに配置した特定のターゲットを制御するクラス。
// ターゲット本体の移動・索敵・衝突処理は変更せず、
// ターゲットの更新後に位置と向きだけを上書きする。
//=============================================================================
#ifndef _STAGE_CONTROLLER_H_
#define _STAGE_CONTROLLER_H_

#include "object.h"

class CTarget;

//-----------------------------------------------------------------------------
//ステージコントローラー
class CStageController : public CObject
{
public:
    //コンストラクタ・デストラクタ
    CStageController();
    ~CStageController();

    //コントローラーを生成する
    //すでに生成済みの場合は、既存のインスタンスを返す
    static CStageController* Create(void);

    //CObjectから継承する処理
    HRESULT Init(D3DXVECTOR3 pos, D3DXVECTOR3 size);
    void Uninit(void);
    void Update(void);
    void Draw(void);

    //位置・サイズの取得と設定
    void SetPosition(const D3DXVECTOR3 pos);
    D3DXVECTOR3 GetPosition(void);
    D3DXVECTOR3 GetSize(void);

private:
    //同じステージ内でコントローラーが二重生成されるのを防ぐ
    static CStageController* m_pInstance;

    //このコントローラーが操作するターゲット
    CTarget* m_pControlledTarget;

    //ターゲットの初期位置と初期向き
    //ステージ開始時の状態を保存しておく
    D3DXVECTOR3 m_homePosition;
    D3DXVECTOR3 m_homeRotation;

    //CObjectの仮想関数で使用する位置とサイズ
    D3DXVECTOR3 m_pos;
    D3DXVECTOR3 m_size;

    //経過フレーム数
    //現在のゲームはフレーム単位で更新されるため、
    //60FPSを基準としてターゲットの向きを切り替える
    int m_nFrame;

    //Uninitの二重実行を防止する
    bool m_bReleased;
};

#endif