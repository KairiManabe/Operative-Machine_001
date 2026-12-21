//=============================================================================
//
// 的(ドローンorロボットの予定or電子機器→精密機器のような？)[target.h]
//
// Author : 眞鍋快陸
//
//=============================================================================
#ifndef _TARGET_H_
#define _TARGET_H_

#include "main.h"
#include "object.h"
#include "model.h"
#include "motion.h"
#include "load.h"

//マクロ定義-------------------------------------------------------------------
#define MAX_TARGET                      (100)
#define TARGET_FAN_ANGLE_DEGREES        (90.0f)
#define TARGET_FAN_RADIUS               (250.0f)
#define TARGET_FAN_RADIUS_SPIDER        (150.0f)
#define TARGET_FAN_TEXTURE_WIDTH        (500.0f)
#define TARGET_FAN_TEXTURE_HEIGHT       (360.0f)
#define TARGET_WALL_CENTER_MAX_DIFF     (220.0f)
#define TARGET_WALL_MIN_DISTANCE        (180.0f)
#define TARGET_MOVE_SPEED               (1.5f)
#define TARGET_FRONT_CHECK_DIST         (250.0f)
#define TARGET_SIDE_CHECK_DIST          (500.0f)
#define TARGET_SIDE_OPEN_DIST           (300.0f)
#define TARGET_TURN_SPEED               (0.06f)
#define TARGET_PRIORITY                 (4)
#define TARGET_ALERT_MOVE_SPEED        (3.2f)	    //警戒中の移動速度
#define TARGET_ALERT_LOOKAHEAD         (320.0f)	    //進路を先読みする距離
#define TARGET_ALERT_STOP_DISTANCE     (130.0f)	//音源の手前で止まる距離
#define TARGET_ALERT_DECISION_INTERVAL (12)	    //進路を再確認する間隔
#define TARGET_ALERT_STUCK_INTERVAL    (30)	    //スタック確認の間隔
#define TARGET_NOISE_SEARCH_FRAMES    (180)	    //音源到着後に周囲を調べる時間(約3秒)
#define TARGET_NOISE_SEARCH_TURN_SPEED (0.035f)	//音源到着後に周囲を見回す速度

//前方宣言---------------------------------------------------------------------
class CRange;

//ターゲットクラス-------------------------------------------------------------
class CTarget : public CObject
{
public:
    struct MODEL_INFO
    {
        std::string FileName;
        D3DXVECTOR3 pos;
        D3DXVECTOR3 rot;
        int nIdxParent;
        int nIdxModel;
    };

    CTarget(int nPriority = TARGET_PRIORITY);
    ~CTarget();

    typedef enum
    {
        TYPE_NONE = -1,
        TYPE_RANGE,
        TYPE_FAN,
        TYPE_MAX,
    } TYPE;

    typedef enum
    {
        STATE_PATROL = 0,
        STATE_TURN,
        STATE_ALERT,
        STATE_SEARCH,
        STATE_MAX,
    } STATE;

    static CTarget* Create(TYPE type, D3DXVECTOR3 pos, D3DXVECTOR3 rot);

    HRESULT Init(D3DXVECTOR3 pos, D3DXVECTOR3 size);
    void Uninit(void);
    void Update(void);
    void Draw(void);

    void Vigilance(void);
    void DethTarget(void);
    bool CollisionBullet(const D3DXVECTOR3& start, const D3DXVECTOR3& end, float radius) const;
    bool DetectWallSides(float maxDistance, float& leftDistance, float& rightDistance) const;
    float DetectWallRay(const D3DXVECTOR3& dir, float maxDistance) const;

    void SetPosition(const D3DXVECTOR3 pos) { m_pos = pos; }
    void SetCollisionBounds(const D3DXVECTOR3& minBounds, const D3DXVECTOR3& maxBounds) { m_vtxMin = minBounds; m_vtxMax = maxBounds; }
    void SetColor(const D3DXCOLOR col) { m_col = col; }

    D3DXVECTOR3 GetPosition(void) { return m_pos; }
    D3DXVECTOR3 GetRotation(void) { return m_rot; }
    D3DXVECTOR3 GetSize(void) { return m_size; }
    LPD3DXMESH GetMesh(void) const { return m_pMesh; }
    D3DXMATRIX GetWorldMatrix(void) const { return m_mtxWorld; }
    TYPE GetType(void) const { return m_type; }

    CRange* GetRange(void) { return m_pRange; }
    static D3DXVECTOR3 SetFanRadius(const float radius);
    static float GetFanRadius(void) { return m_fFanRadius; }

    void SetStageControlPose(const D3DXVECTOR3 pos, const D3DXVECTOR3 rot);

    bool IsStageControlAvailable(void) const
    {
        return m_bEnable && !m_bDying;
    }

    void DrawShadow(void);

    bool IsEnable(void) const { return m_bEnable; }
    void SetEnable(bool bEnable) { m_bEnable = bEnable; }

    bool CollisionPlayer(void);
    bool CollisionCamera(void);
    bool CollisionVigilanceRange(void);

    //ノイズを検知した瞬間の座標を記録し、その地点へ移動する。
    void SetNoiseAlert(const D3DXVECTOR3& source, int alertFrames);

    //追跡機能のオン・オフ（全ターゲット共通）。初期状態はオン。
    static void SetChaseEnabled(bool bEnable) { m_bChaseEnabled = bEnable; }
    static bool IsChaseEnabled(void) { return m_bChaseEnabled; }

    HRESULT LoadParentModel(const std::string& fileName);
    void LoadParentFile(const std::string& fileName, int nIdxFile, int nMaxModel);
    void LoadOffSet(D3DXVECTOR3 pos, D3DXVECTOR3 rot, int nIdxParent, int nIdxModel);
    HRESULT LoadMotionInfo(const std::string& fileName);
    void LoadMotion(bool bLoop, int nNumKey, CMotion::KEY_INFO* pKeyInfo, int nMotion);
    void LoadEnableString(char* aStrCpy, char* pStart);

private:
    int m_nIdxTexture[100];
    LPD3DXMESH m_pMesh;
    LPDIRECT3DVERTEXBUFFER9 m_pAlertMarkVtxBuff;
    LPD3DXBUFFER m_pBuffMat;
    DWORD m_dwNumMat;
    D3DXMATRIX m_mtxWorld;
    D3DXVECTOR3 m_vtxMin, m_vtxMax;
    D3DXVECTOR3 m_Center;
    D3DXVECTOR3 m_pos;
    D3DXVECTOR3 m_move;
    D3DXVECTOR3 m_rot;
    D3DXVECTOR3 m_size;
    D3DXCOLOR m_col;
    TYPE m_type;
    D3DXVECTOR3 m_enemyPos;

    static int m_wallnum;
    static float m_fFanRadius;
    static bool m_bChaseEnabled;

    int m_nFloating;
    float m_fInit;
    bool m_bCollisionOld;
    int m_nCollisionCounter;
    bool m_bEnable;
    bool m_bDying;
    int m_nDeathTimer;
    float m_fDeathVelocity;

    CModel* m_apModel[30];
    CMotion* m_pMotion;
    int m_nNumModel;
    int m_nAlertTimer;
    int m_nChaseDecisionTimer;
    int m_nChaseStuckTimer;
    int m_nChaseStuckCount;
    D3DXVECTOR3 m_vLastChasePos;
    float m_fChaseTurnSign;

    static MODEL_INFO m_aModelInfo[30];
    static CMotion::INFO m_aMotionInfo[MOTIONTYPE_MAX];

    CRange* m_pRange;

    void DecideTurn(void);
    void UpdateTurn(void);
    void UpdateAlertMovement(void);
    HRESULT InitAlertMark(void);
    void DrawAlertMark(void);
    STATE m_state;
    float m_fTargetRotY;
};

#endif
