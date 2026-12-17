//=============================================================================
//
// 的(ドローンorロボットの予定or電子機器→精密機器のような？)[target.h]
//
// Author : 眞鍋快陸
//
//=============================================================================
#ifndef _TARGET_H_
#define _TARGET_H_

//インクルードファイル---------------------------------------------------------
#include "main.h"
#include "object.h"
#include "model.h"
#include "motion.h"
#include "load.h"

//マクロ定義-------------------------------------------------------------------
#define MAX_TARGET                   (100)
#define TARGET_FAN_ANGLE_DEGREES     (90.0f)
#define TARGET_FAN_RADIUS            (250.0f)
#define TARGET_FAN_RADIUS_SPIDER     (150.0f)
#define TARGET_FAN_TEXTURE_WIDTH     (500.0f)
#define TARGET_FAN_TEXTURE_HEIGHT    (360.0f)
#define TARGET_WALL_CENTER_MAX_DIFF  (220.0f)
#define TARGET_WALL_MIN_DISTANCE     (180.0f)
#define TARGET_MOVE_SPEED            (1.0f)
#define TARGET_FRONT_CHECK_DIST      (250.0f)
#define TARGET_SIDE_CHECK_DIST       (500.0f)
#define TARGET_SIDE_OPEN_DIST        (300.0f)
#define TARGET_TURN_SPEED            (0.06f)
#define TARGET_PRIORITY              (4)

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
        STATE_PATROL = 0,   //前進
        STATE_TURN,         //その場で旋回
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

    //左右へレイを飛ばし、壁までの距離を返す。未検出側の距離は -1.0f。
    bool DetectWallSides(float maxDistance, float& leftDistance, float& rightDistance) const;

    //指定方向へレイを飛ばし、壁までの距離を返す。見つからなければ -1.0f。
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

    //ステージ制御用
    void SetStageControlPose(const D3DXVECTOR3 pos, const D3DXVECTOR3 rot);

    //ステージ制御が可能か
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

    //ノイズを感知したときに音源の方向を向く。
    //既存の旋回処理を利用するため、ターゲット本体のUpdate処理は増やさない。
    void SetNoiseAlert(const D3DXVECTOR3& source)
    {
        if (!m_bEnable || m_bDying)
        {
            return;
        }

        D3DXVECTOR3 toNoise = source - m_pos;
        toNoise.y = 0.0f;

        if (D3DXVec3LengthSq(&toNoise) <= 0.0001f)
        {
            return;
        }

        //ターゲットの前方向は(-sin(yaw), -cos(yaw))なので、この角度で音源を向く。
        m_fTargetRotY = atan2f(-toNoise.x, -toNoise.z);
        m_rot.y = m_fTargetRotY;
        m_state = STATE_TURN;
    }

    HRESULT LoadParentModel(const std::string& fileName);
    void LoadParentFile(const std::string& fileName, int nIdxFile, int nMaxModel);
    void LoadOffSet(D3DXVECTOR3 pos, D3DXVECTOR3 rot, int nIdxParent, int nIdxModel);
    HRESULT LoadMotionInfo(const std::string& fileName);
    void LoadMotion(bool bLoop, int nNumKey, CMotion::KEY_INFO* pKeyInfo, int nMotion);
    void LoadEnableString(char* aStrCpy, char* pStart);

private:
    int m_nIdxTexture[100];
    LPD3DXMESH m_pMesh;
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
    int m_nWalkTimer;

    static MODEL_INFO m_aModelInfo[30];
    static CMotion::INFO m_aMotionInfo[MOTIONTYPE_MAX];

    CRange* m_pRange;

    void DecideTurn(void);
    void UpdateTurn(void);
    STATE m_state;
    float m_fTargetRotY;
};

#endif
