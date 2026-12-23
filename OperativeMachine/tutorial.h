//=============================================================================
// 
// チュートリアル処理[tutorial.h]
// Author : 眞鍋快陸
// 
//=============================================================================
#ifndef _TUTORIAL_H_                    //このマクロが定義されてなかったら
#define _TUTORIAL_H_                    //2重インクルード防止のマクロを定義

//インクルードファイル---------------------------------------------------------
#include "scene.h"
#include "objectX.h"

//マクロ定義-------------------------------------------------------------------
#define NUM_OBJ3D1                   (20)    //なんちゃってメッシュの数(仮)
#define VER_OUTER_WALL               (26)    //縦の最大数
#define BESIDE_OUTER_WALL            (10)    //横の最大数

//前方宣言---------------------------------------------------------------------
class CPause;            //ポーズ
class CPlayer;           //プレイヤー
class CBullet;           //弾
class CScore;            //スコア
class CEffect;           //エフェクト
class CParticle;         //パーティクル
class CObject3D;         //3Dオブジェクト
class CMeshField;        //メッシュフィールド
class CEnergy;           //エナジー
class CObjectX;          //オブジェクトXの壁オブジェクト
class CTextureUI;        //テクスチャUI
class CCrosshair;        //クロスヘア
class CWall;
class CTarget;           //ターゲット

//ゲームクラス-----------------------------------------------------------------
class CTutorial : public CScene
{
public:
    CTutorial();
    ~CTutorial();

    typedef enum
    {
        TASK_TRANSFORM = 0,     //クモ型に変形
        TASK_WALL_CLIMB,        //壁を登る
        TASK_TARGET_DESTROY,    //ターゲットを破壊
        TASK_CORE_DESTROY,      //コアを破壊
        TASK_MAX
    }TASK;

    typedef enum
    {
        UI_TASK_PANEL = 0,
        UI_TASK_LINE_0,
        UI_TASK_LINE_1,
        UI_TASK_LINE_2,
        UI_TASK_LINE_3,
        UI_TASK_COMPLETE,
        UI_KEY_SPIDER,          // クモ形態切り替え操作
        UI_KEY_AIM,             // 照準切り替え操作
        UI_MAX
    }TUTORIAL_UI;

    void Init(void);
    void Uninit(void);
    void Update(void);
    void Draw(void);

    static CPause* GetPause(void) { return m_pPause; }
    static CPlayer* GetPlayer(void) { return m_pPlayer; }
    static CBullet* GetBullet(void) { return m_pBullet; }
    static CScore* GetScore(void) { return m_pScore; }
    static CEffect* GetEffect(void) { return m_pEffect; }
    static CParticle* GeParticle(void) { return m_pParticle; }
    static CObject3D** GetObject3D(void) { return &m_pObject3D[0]; }
    static CMeshField* GetMeshField(void) { return m_pMeshField; }
    static CEnergy* GetEnergy(void) { return m_pEnergy; }
    static CObjectX** GetObjectXWall(void) { return &m_apObjxWall[0]; }
    static CCrosshair* GetCrosshair(void) { return m_pCrosshair; }
    static CWall** GetWall(void) { return &m_pWall[0]; }

    //各タスクの達成状態を管理する。
    static void SetTaskClear(TASK task);
    static bool IsTaskClear(TASK task);

    //既存のチュートリアル用フラグとの互換性を残す。
    static void SetUI(bool UI) { m_tutorialUI = UI; }
    static bool GetUI(void) { return m_tutorialUI; }

private:
    static CPause* m_pPause;
    static CPlayer* m_pPlayer;
    static CBullet* m_pBullet;
    static CScore* m_pScore;
    static CEffect* m_pEffect;
    static CParticle* m_pParticle;
    static CObject3D* m_pObject3D[256];
    static CMeshField* m_pMeshField;
    static CEnergy* m_pEnergy;
    static CObjectX* m_apObjxWall[MAX_WALL];
    static CTextureUI* m_pTextureUI[UI_MAX];
    static CCrosshair* m_pCrosshair;
    static CWall* m_pWall[10];
    static CTarget* m_pTarget;
    static CObjectX* m_pCore;

    static bool m_bTaskClear[TASK_MAX];
    static bool m_bClimbTracking;
    static float m_fClimbStartY;
    static int m_nCompleteWaitFrame;
    static bool m_bGameStartRequested;
    static bool m_tutorialUI;
};

#endif
