//=============================================================================
// 
// ゲーム処理[game.h]
// Author : 眞鍋快陸
// 
//=============================================================================
#ifndef _GAME_H_                    //このマクロが定義されてなかったら
#define _GAME_H_                    //2重インクルード防止のマクロを定義

//インクルードファイル---------------------------------------------------------
#include "scene.h"
#include "objectX.h"

//マクロ定義-------------------------------------------------------------------
#define NUM_OBJ3D                   (70)
#define VER_OUTER_WALL              (26)        //縦の最大数
#define BESIDE_OUTER_WALL           (10)        //横の最大数
#define MAX_TARGET                  (100)

//集計スコアの計算設定---------------------------------------------------------
#define GAME_CLEAR_TIME_LIMIT       (180)       //制限時間（秒）
#define GAME_TIME_BONUS_PER_SECOND  (100)       //残り時間1秒あたりの加点
#define GAME_ALERT_PENALTY_SCORE    (500)       //警戒された1回あたりの減点
#define GAME_MAX_FINAL_SCORE        (GAME_CLEAR_TIME_LIMIT * GAME_TIME_BONUS_PER_SECOND)

//前方宣言---------------------------------------------------------------------
class CPause;            //ポーズ
class CPlayer;           //プレイヤー
class CBullet;           //弾
class CScore;            //スコア
class CTimer;             //タイマー
class CEffect;            //エフェクト
class CParticle;          //パーティクル
class CObject3D;          //3Dオブジェクト
class CMeshField;         //メッシュフィールド
class CEnergy;            //エナジー
class CObjectX;           //オブジェクトXの壁オブジェクト
class CWall;
class CField;
class CTarget;            //ターゲット
class CCrosshair;         //クロスヘア

//ゲームクラス-----------------------------------------------------------------
class CGame : public CScene
{
public:
    CGame();
    ~CGame();

    void Init(void);
    void Uninit(void);
    void Update(void);
    void Draw(void);

    static CPause* GetPause(void) { return m_pPause; }
    static CPlayer* GetPlayer(void) { return m_pPlayer; }
    static CBullet* GetBullet(void) { return m_pBullet; }
    static CScore* GetScore(void) { return m_pScore; }
    static CTimer* GetTimer(void) { return m_pTimer; }
    static int GetClearTime(void);
    static void RecordClearTime(void);
    static CEffect* GetEffect(void) { return m_pEffect; }
    static CParticle* GeParticle(void) { return m_pParticle; }
    static CObject3D** GetObject3D(void) { return &m_pObject3D[0]; }
    static CMeshField* GetMeshField(void) { return m_pMeshField; }
    static CEnergy* GetEnergy(void) { return m_pEnergy; }
    static CField* GetField(void) { return m_pField; }
    static CWall** GetWall(void) { return &m_pWall[0]; }
    static CObjectX** GetModelWall(void) { return &m_apObjxWall[0]; }
    static CObjectX** GetModelFloor(void) { return &m_apObjxFloor[0]; }
    static CObjectX** GetItem(void) { return &m_apObjxItem[0]; }
    static CObjectX** GetCore(void) { return &m_apObjxCore[0]; }
    static CTarget** GetTarget(void) { return &m_pTarget[0]; }
    static CCrosshair* GetCrosshair(void) { return m_pCrosshair; }

    static void SubTarget(CTarget* pTarget);
    static int GetNumTarget(void) { return m_nCntTraget; }
    static int GetNumModelWall(void) { return m_nCntModelWall; }
    static int GetNumModelFloor(void) { return m_nCntModelFloor; }
    static int GetNumWall(void) { return m_nCntWall; }
    static int GetNumCore(void) { return m_nCntCore; }

    static void SubItem(CObjectX* pItem);
    static void AddItemCount(void) { ++m_nItemGetCount; }
    static int GetItemGetCount(void) { return m_nItemGetCount; }
    static int GetClearItemCount(void) { return m_nClearItemCount; }
    static void SubCore(CObjectX* pCore);

    //集計用データ
    static void AddAlertCount(void);
    static int GetAlertCount(void) { return m_nAlertCount; }
    static int GetTimeBonus(void) { return m_nTimeBonus; }
    static int GetAlertPenalty(void) { return m_nAlertPenalty; }
    static int GetFinalScore(void) { return m_nFinalScore; }
    static void SetTallyResult(int timeBonus, int alertPenalty, int finalScore);

    HRESULT LoadObject(const std::string& fileName);
    void LoadEnableString(char* aStrCpy, char* pStart);
    void LoadPlayer(D3DXVECTOR3 pos, D3DXVECTOR3 rot, D3DXVECTOR3 size);
    void LoadField(const char* texPath, const D3DXVECTOR3 pos, const D3DXVECTOR3 size, const D3DXVECTOR3 rot);
    void LoadWall(const char* texPath, const D3DXVECTOR3 pos, const D3DXVECTOR3 size, const D3DXVECTOR3 rot);
    void LoadTarget(const D3DXVECTOR3 pos, const D3DXVECTOR3 rot);
    void LoadObjectX(const CObjectX::TYPE type, const char* objPath, const D3DXVECTOR3 pos, const D3DXVECTOR3 rot, const D3DXVECTOR3 scale);

private:
    static CPause* m_pPause;
    static CPlayer* m_pPlayer;
    static CBullet* m_pBullet;
    static CScore* m_pScore;
    static CTimer* m_pTimer;
    static CEffect* m_pEffect;
    static CParticle* m_pParticle;
    static CObject3D* m_pObject3D[256];
    static CMeshField* m_pMeshField;
    static CEnergy* m_pEnergy;
    static CObjectX* m_apObjxWall[MAX_WALL];
    static CObjectX* m_apObjxFloor[MAX_FLOOR];
    static CObjectX* m_apObjxItem[MAX_ITEM];
    static CObjectX* m_apObjxCore[MAX_CORE];
    static CField* m_pField;
    static CWall* m_pWall[10];
    static CTarget* m_pTarget[MAX_TARGET];
    static CCrosshair* m_pCrosshair;

    static int m_nCntWall;
    static int m_nCntModelWall;
    static int m_nCntModelFloor;
    static int m_nCntItem;
    static int m_nCntCore;
    static int m_nClearTime;
    static int m_nCntTraget;
    static int m_nItemGetCount;
    static int m_nClearItemCount;	//クリア時のデータチップ取得数

    static int m_nAlertCount;
    static int m_nTimeBonus;
    static int m_nAlertPenalty;
    static int m_nFinalScore;
};

#endif
