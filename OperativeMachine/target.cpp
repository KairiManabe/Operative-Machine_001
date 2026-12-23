//=============================================================================
//
// ターゲット[target.cpp]
//
// Author : 眞鍋快陸
//
//=============================================================================

//インクルードファイル---------------------------------------------------------
#include "target.h"
#include "targetRay.h"


#include "manager.h"
#include "frame.h"
#include "renderer.h"
#include "debugproc.h"
#include "input.h"
#include "sound.h"
#include "color.h"
#include "texture.h"
#include "noise.h"

#include "tutorial.h"
#include "game.h"

#include "camera.h"
#include "field.h"
#include "number.h"
#include "player.h"
#include "particle.h"
#include "vigilance.h"
#include "range.h"
#include "wall.h"

// このtarget.cpp専用の脅威調整値。target.hの既存定義や他ファイルには影響させない。
#define TARGET_THREAT_FAN_RADIUS                 (300.0f)
#define TARGET_THREAT_FAN_RADIUS_SPIDER          (180.0f)
#define TARGET_THREAT_MOVE_SPEED                 (1.8f)
#define TARGET_THREAT_TURN_SPEED                 (0.07f)
#define TARGET_THREAT_ALERT_MOVE_SPEED           (4.0f)
#define TARGET_THREAT_ALERT_STOP_DISTANCE        (110.0f)
#define TARGET_THREAT_ALERT_DECISION_INTERVAL    (9)
#define TARGET_THREAT_ALERT_STUCK_INTERVAL       (24)
#define TARGET_THREAT_NOISE_SEARCH_FRAMES        (240)
#define TARGET_THREAT_NOISE_SEARCH_TURN_SPEED    (0.045f)

//マクロ定義-------------------------------------------------------------------
#define COLLISION_MODEL_W		(35.0f)
#define COLLISION_MODEL_H		(18.0f)
#define TARGET_FAN_ALERT_SCALE	(1.5f)
#define TARGET_SENSE_INTERVAL	(3)	//壁感知を3フレーム周期で分散
#define TARGET_MODEL_DRAW_DISTANCE (5000.0f)	//遠距離ターゲットの描画距離
#define TARGET_ALERT_MARK_HALF_WIDTH (18.0f)	//警戒アイコンの横半分
#define TARGET_ALERT_MARK_HEIGHT     (42.0f)	//警戒アイコンの高さ
#define TARGET_ALERT_MARK_OFFSET_Y   (20.0f)	//頭上からアイコンまでの間隔

//静的メンバ変数宣言-----------------------------------------------------------
//モデル壁・床の変換情報をキャッシュする。
//同じ壁・床に対して複数ターゲットが何度もレイ判定を行うため、
//位置・回転・境界箱が変わっていない間は回転行列を作り直さない。
//レイ判定そのものの計算式と判定範囲は従来どおり。
//警戒中に表示する「？」ビルボードのテクスチャ番号
static int g_nIdxAlertMarkTexture = -1;

//角度を-PI～PIの範囲に収める。
static float NormalizeAngle(float angle)
{
	while (angle > D3DX_PI)
	{
		angle -= D3DX_PI * 2.0f;
	}
	while (angle < -D3DX_PI)
	{
		angle += D3DX_PI * 2.0f;
	}
	return angle;
}

int CTarget::m_wallnum = 0;
CTarget::MODEL_INFO CTarget::m_aModelInfo[30];
CMotion::INFO CTarget::m_aMotionInfo[MOTIONTYPE_MAX];
float CTarget::m_fFanRadius = TARGET_THREAT_FAN_RADIUS;
bool CTarget::m_bChaseEnabled = true;

//=============================================================================
//コンストラクタ
CTarget::CTarget(int nPriority) :CObject(nPriority)
{
	memset(&m_nIdxTexture[0], 0, sizeof(m_nIdxTexture));
	m_pMesh = NULL;
	m_pAlertMarkVtxBuff = NULL;
	m_pBuffMat = NULL;
	m_dwNumMat = 0;
	D3DXMatrixIdentity(&m_mtxWorld);
	m_vtxMin = D3DXVECTOR3(-COLLISION_MODEL_W, 0.0f, -COLLISION_MODEL_W);
	m_vtxMax = D3DXVECTOR3(COLLISION_MODEL_W, COLLISION_MODEL_H * 2.0f, COLLISION_MODEL_W);
	m_Center = D3DXVECTOR3(0.0f, 0.0f, 0.0f);
	m_pos = D3DXVECTOR3(0.0f, 0.0f, 0.0f);
	m_enemyPos = D3DXVECTOR3(0.0f, 0.0f, 0.0f);
	m_move = D3DXVECTOR3(0.0f, 0.0f, 0.0f);
	m_rot = D3DXVECTOR3(0.0f, 0.0f, 0.0f);
	m_size = D3DXVECTOR3(0.0f, 0.0f, 0.0f);
	m_col = D3DCOLOR_RGBA(255, 255, 255, 255);
	m_type = TYPE_NONE;
	m_nFloating = 0;
	m_fInit = 0.0f;
	m_bCollisionOld = false;
	m_nCollisionCounter = 0;
	m_bEnable = true;
	m_bDying = false;
	m_bStageFixed = false;
	m_nDeathTimer = 0;
	m_fDeathVelocity = 0.0f;
	m_nAlertTimer = 0;
	m_nChaseDecisionTimer = 0;
	m_nChaseStuckTimer = 0;
	m_nChaseStuckCount = 0;
	m_vLastChasePos = m_pos;
	m_fChaseTurnSign = 1.0f;
	m_pMotion = NULL;
	memset(&m_apModel[0], NULL, sizeof(m_apModel));
	m_nNumModel = 0;

	m_pRange = NULL;
	m_fFanRadius = TARGET_THREAT_FAN_RADIUS;
	m_state = STATE_PATROL;
	m_fTargetRotY = 0.0f;
}

//=============================================================================
//デストラクタ
CTarget::~CTarget()
{
}

//=============================================================================
//ノイズを検知した瞬間の座標を記録し、その地点へ向かう。
void CTarget::SetNoiseAlert(const D3DXVECTOR3& source, int alertFrames)
{
    if (!m_bEnable || m_bDying)
    {
        return;
    }

    //通常巡回中から新しく警戒状態へ入ったときだけ、警戒回数を加算する。
    //警戒中・音源探索中に別の音を聞いても、同じ警戒状態として扱う。
    if (m_state != STATE_ALERT && m_state != STATE_SEARCH)
    {
        CScene* pScene = CManager::GetScene();
        if (pScene != NULL && pScene->GetMode() == CScene::MODE_GAME)
        {
            CGame::AddAlertCount();
        }
    }

    //音源の座標は通知された時点で固定する。プレイヤーの現在位置は追いかけない。
    m_enemyPos = source;
    m_nAlertTimer = (alertFrames > 0) ? alertFrames : 1;

    //新しい音を聞いたら、警戒中・探索中のどちらでも目的地を切り替える。
    m_nChaseDecisionTimer = 0;
    m_nChaseStuckTimer = 0;
    m_nChaseStuckCount = 0;
    m_vLastChasePos = m_pos;
    m_fChaseTurnSign = (rand() % 2 == 0) ? 1.0f : -1.0f;

    m_state = STATE_ALERT;
}

//=============================================================================
//生成
CTarget* CTarget::Create(TYPE type, D3DXVECTOR3 pos, D3DXVECTOR3 rot)
{
	CTarget* pTarget = new CTarget;
	if (pTarget != NULL)
	{
		pTarget->SetPosition(pos);
		pTarget->m_rot = rot;
		pTarget->m_fTargetRotY = rot.y;
		pTarget->m_type = type;
		pTarget->Init(pTarget->m_pos, pTarget->m_size);
	}
	return pTarget;
}

//=============================================================================
//初期化
HRESULT CTarget::Init(D3DXVECTOR3 pos, D3DXVECTOR3 size)
{
	m_fInit = m_pos.y;
	m_pMotion = new CMotion;
	if (m_pMotion == NULL)
	{
		return E_FAIL;
	}

	//ターゲットのモデルファイル、モーションファイルの読み込み
	LoadParentModel("data/SCRIPT/drone.txt");
	LoadMotionInfo("data/Motion/motion_drone.txt");

	for (int nCntModel = 0; nCntModel < m_nNumModel; nCntModel++)
	{
		m_apModel[nCntModel] = CModel::Create(m_aModelInfo[nCntModel].FileName, m_aModelInfo[nCntModel].pos, m_aModelInfo[nCntModel].rot);

		if (m_apModel[nCntModel] == NULL)
		{
			continue;
		}

		int nParent = m_aModelInfo[nCntModel].nIdxParent;
		if (nParent < 0 || nParent >= nCntModel || m_apModel[nParent] == NULL)
		{
			m_apModel[nCntModel]->SetParent(NULL);
		}
		else
		{
			m_apModel[nCntModel]->SetParent(m_apModel[nParent]);
		}
	}
	m_pMotion->SetModel(m_apModel, m_nNumModel);

	for (int nCntInfo = 0; nCntInfo < MOTIONTYPE_MAX; nCntInfo++)
	{
		m_pMotion->SetInfo(m_aMotionInfo[nCntInfo]);
	}

	m_pMotion->Set(MOTIONTYPE_NEUTRAL, 15);

	if (m_pRange == NULL && m_type == TYPE_FAN)
	{
		//半径を基準に、画像比率を保ったfanの描画サイズと位置を設定する。
		const float fanHalfDepth = m_fFanRadius * 0.5f;
		const float fanHalfWidth = fanHalfDepth * (TARGET_FAN_TEXTURE_WIDTH / TARGET_FAN_TEXTURE_HEIGHT);
		D3DXVECTOR3 rangePos = m_pos;
		rangePos.y = m_pos.y - 65.0f;
		rangePos.x -= sinf(m_rot.y) * fanHalfDepth;
		rangePos.z -= cosf(m_rot.y) * fanHalfDepth;
		m_pRange = CRange::Create(rangePos, D3DXVECTOR3(fanHalfWidth, 0.0f, fanHalfDepth), m_rot, m_type);
	}

	//警戒アイコンは表示用なので、読み込みに失敗してもターゲット本体の生成は続ける。
	InitAlertMark();

	return S_OK;
}

//=============================================================================
//終了
void CTarget::Uninit(void)
{
	if (!m_bEnable)
	{
		return;
	}

	m_bEnable = false;

	for (int nCntModel = 0; nCntModel < m_nNumModel; nCntModel++)
	{
		if (m_apModel[nCntModel] != NULL)
		{
			m_apModel[nCntModel]->Uninit();
			m_apModel[nCntModel]->SetParent(NULL);
			delete m_apModel[nCntModel];
			m_apModel[nCntModel] = NULL;
		}
	}
	m_nNumModel = 0;

	if (m_pMotion != NULL)
	{
		delete m_pMotion;
		m_pMotion = NULL;
	}
	if (m_pMesh != NULL)
	{
		m_pMesh->Release();
		m_pMesh = NULL;
	}
	if (m_pAlertMarkVtxBuff != NULL)
	{
		m_pAlertMarkVtxBuff->Release();
		m_pAlertMarkVtxBuff = NULL;
	}
	if (m_pBuffMat != NULL)
	{
		m_pBuffMat->Release();
		m_pBuffMat = NULL;
	}
	if (m_pRange != NULL)
	{
		m_pRange->Uninit();
		m_pRange = NULL;
	}

	CObject::Release();
}

//=============================================================================
//更新
void CTarget::Update(void)
{
	if (!m_bEnable)
	{
		return;
	}
	if (m_bDying)
	{
		const float previousY = m_pos.y;
		m_fDeathVelocity += 0.35f;
		m_pos.y -= m_fDeathVelocity;
		m_rot.x += 0.07f;
		m_rot.z += 0.11f;

		CScene* pDeathScene = CManager::GetScene();
		if (pDeathScene != NULL && pDeathScene->GetMode() == CScene::MODE_GAME && m_fDeathVelocity > 0.0f)
		{
			CObjectX** floors = CGame::GetModelFloor();
			const int floorCount = CGame::GetNumModelFloor();
			bool landed = false;
			float landingY = 0.0f;
			for (int index = 0; floors != NULL && index < floorCount; ++index)
			{
				CObjectX* floor = floors[index];
				if (floor == NULL || floor->GetType() != CObjectX::TYPE_FLOOR)
				{
					continue;
				}

				const D3DXVECTOR3 floorPos = floor->GetPosition();
				const D3DXVECTOR3 floorMin = floor->GetMinBounds();
				const D3DXVECTOR3 floorMax = floor->GetMaxBounds();
				const float floorTop = floorPos.y + floorMax.y;
				if (previousY < floorTop || m_pos.y > floorTop || (landed && floorTop <= landingY))
				{
					continue;
				}

				const D3DXVECTOR3 floorCenter(
					floorPos.x + (floorMin.x + floorMax.x) * 0.5f,
					floorPos.y,
					floorPos.z + (floorMin.z + floorMax.z) * 0.5f);
				const float relativeX = m_pos.x - floorCenter.x;
				const float relativeZ = m_pos.z - floorCenter.z;
				const float localX = relativeX * cosf(floor->GetRotation().y) - relativeZ * sinf(floor->GetRotation().y);
				const float localZ = relativeX * sinf(floor->GetRotation().y) + relativeZ * cosf(floor->GetRotation().y);
				const float halfX = (floorMax.x - floorMin.x) * 0.5f + COLLISION_MODEL_W;
				const float halfZ = (floorMax.z - floorMin.z) * 0.5f + COLLISION_MODEL_W;
				if (fabsf(localX) <= halfX && fabsf(localZ) <= halfZ)
				{
					landed = true;
					landingY = floorTop;
				}
			}
			if (landed)
			{
				if (m_fDeathVelocity > 0.35f)
				{
					D3DXVECTOR3 impactPos = m_pos;
					impactPos.y = landingY + 2.0f;
					CEffect::Create(CEffect::TEX_CIRCLE, impactPos, D3DXVECTOR3(0.0f, 0.0f, 0.0f), D3DXVECTOR3(40.0f, 40.0f, 0.0f), COLOR_THIN_ORANGE, 8);
				}
				m_pos.y = landingY;
				m_fDeathVelocity = 0.0f;
			}
		}

		if (m_nDeathTimer % 2 == 0)
		{
			for (int spark = 0; spark < 7; ++spark)
			{
				const float angle = static_cast<float>(rand() % 628) * 0.01f;
				const float speed = 1.5f + static_cast<float>(rand() % 25) * 0.1f;
				D3DXVECTOR3 sparkPos = m_pos;
				sparkPos.x += cosf(angle) * static_cast<float>(rand() % 31 - 15);
				sparkPos.y += (m_vtxMin.y + m_vtxMax.y) * 0.5f + static_cast<float>(rand() % 31 - 15);
				sparkPos.z += sinf(angle) * static_cast<float>(rand() % 31 - 15);
				const D3DXVECTOR3 sparkMove(cosf(angle) * speed, static_cast<float>(rand() % 31 - 15) * 0.2f, sinf(angle) * speed);
				const D3DXCOLOR sparkColor = (spark % 2 == 0) ? COLOR_YELLOW : COLOR_THIN_ORANGE;
				CEffect::Create(CEffect::TEX_DIAMOND, sparkPos, sparkMove, D3DXVECTOR3(6.0f, 30.0f, 0.0f), sparkColor, 7);
			}
		}
		--m_nDeathTimer;

		if (m_nDeathTimer <= 0)
		{
			CScene* pDeathScene = CManager::GetScene();

			//ゲーム中ならターゲット数を減らす
			if (pDeathScene != NULL &&
				pDeathScene->GetMode() == CScene::MODE_GAME)
			{
				CGame::SubTarget(this);
			}

			//死亡演出終了
			Uninit();
		}
		return;
	}

	//音源へ向かう時間、または到着後に周囲を調べる時間を減らす。
	if (m_nAlertTimer > 0) --m_nAlertTimer;

	//警戒・探索時間が終わったら通常巡回へ戻る。
	if ((m_state == STATE_ALERT || m_state == STATE_SEARCH) && m_nAlertTimer <= 0)
	{
		m_state = STATE_PATROL;
		m_nChaseDecisionTimer = 0;
		m_nChaseStuckTimer = 0;
		m_nChaseStuckCount = 0;
	}


	if (m_pMotion != NULL)
	{
		//移動モーションへの切り替えは、モーション種別が変わったときだけ行う。
		//毎フレームSetすると、全モデルパーツの補間値を毎回初期化してしまう。
		const int desiredMotion = m_bStageFixed ? MOTIONTYPE_NEUTRAL : MOTIONTYPE_MOVE;
		if (m_type != TYPE_NONE && m_pMotion->GetType() != desiredMotion)
		{
			m_pMotion->Set(desiredMotion, 3);
		}

		m_pMotion->Update();
	}

	if (CollisionVigilanceRange())
	{//警戒モードに入るときの当たり判定(今はdethのエフェクトを出してる)
		DethTarget();
		return;
	}

	m_Center.x = m_pos.x + (m_vtxMax.x + m_vtxMin.x) * 0.5f;
	m_Center.z = m_pos.z + (m_vtxMax.z + m_vtxMin.z) * 0.5f;

	CScene* pScene = CManager::GetScene();
	CPlayer* pPlayer = NULL;
	if (pScene->GetMode() == CScene::MODE_GAME)
	{
		pPlayer = CGame::GetPlayer();
	}
	else if (pScene->GetMode() == CScene::MODE_TUTORIAL)
	{
		pPlayer = CTutorial::GetPlayer();
	}

	//プレイヤー形態に応じた索敵範囲のサイズを求める。
	//サイズが変わったときだけ頂点バッファを書き換える。
	if (pPlayer != NULL && m_pRange != NULL)
	{
		const float baseRadius = (pPlayer->GetMode() == CPlayer::MODE_SPIDER)
			? TARGET_THREAT_FAN_RADIUS_SPIDER : TARGET_THREAT_FAN_RADIUS;
		const float alertScale = (m_nAlertTimer > 0) ? TARGET_FAN_ALERT_SCALE : 1.0f;
		const D3DXVECTOR3 desiredRangeSize = CTarget::SetFanRadius(baseRadius * alertScale);

		const D3DXVECTOR3 currentRangeSize = m_pRange->GetSize();
		const float sizeEpsilon = 0.001f;
		if (fabsf(currentRangeSize.x - desiredRangeSize.x) > sizeEpsilon ||
			fabsf(currentRangeSize.y - desiredRangeSize.y) > sizeEpsilon ||
			fabsf(currentRangeSize.z - desiredRangeSize.z) > sizeEpsilon)
		{
			m_pRange->SetSize(desiredRangeSize);
		}
	}

	//前方の壁チェックは毎フレーム行い、壁へ入り込むことを防ぐ。
	//負荷の大きい左右の壁チェックと中央寄せだけを3フレーム周期で分散する。
	const bool bUpdateSideWallSense = CFrame::ShouldUpdate(this, TARGET_SENSE_INTERVAL);

	if (!m_bStageFixed)
	{
		if (m_state == STATE_ALERT)
		{//警戒中はプレイヤーではなく、音が発生した固定座標へ向かう。
			UpdateAlertMovement();
		}
		else if (m_state == STATE_SEARCH)
		{//音源へ到着したら、その場で周囲を見回してプレイヤーを探す。
			m_rot.y = NormalizeAngle(m_rot.y + TARGET_THREAT_NOISE_SEARCH_TURN_SPEED);
			m_fTargetRotY = m_rot.y;
		}
		else if (m_state == STATE_TURN)
		{//巡回中の旋回処理
			UpdateTurn();
		}
		else
		{
			const D3DXVECTOR3 forward(-sinf(m_rot.y), 0.0f, -cosf(m_rot.y));
			D3DXVECTOR3 nextPos = m_pos;
			nextPos.x += forward.x * TARGET_THREAT_MOVE_SPEED;
			nextPos.z += forward.z * TARGET_THREAT_MOVE_SPEED;

			//前方レイ判定は3フレーム周期のままにし、次の移動位置の重なりも確認する。
			if (bUpdateSideWallSense &&
				DetectWallRay(forward, TARGET_FRONT_CHECK_DIST, &nextPos) >= 0.0f)
			{//前方に壁がある場合は移動せず、旋回方向を決める。
				DecideTurn();
			}
			else
			{
				m_pos = nextPos;
			}
		}
	}

	//左右の壁チェックと中央寄せはターゲットごとに3フレーム周期で分散する。
	if (bUpdateSideWallSense && m_state == STATE_PATROL && !m_bStageFixed)
	{
		float leftDistance = -1.0f;
		float rightDistance = -1.0f;
		const bool wall = DetectWallSides(500.0f, leftDistance, rightDistance);
		const float diff = leftDistance - rightDistance;

		if (wall && leftDistance >= 0.0f && rightDistance >= 0.0f &&
			fabsf(diff) < TARGET_WALL_CENTER_MAX_DIFF && fabsf(diff) > 0.01f)
		{
			const float moveToCenter = (rightDistance - leftDistance) * 0.5f;
			m_pos.x += cosf(m_rot.y) * moveToCenter;
			m_pos.z -= sinf(m_rot.y) * moveToCenter;
		}
	}

	//移動後の中心座標を当たり判定と描画に反映する。
	m_Center.x = m_pos.x + (m_vtxMax.x + m_vtxMin.x) * 0.5f;
	m_Center.z = m_pos.z + (m_vtxMax.z + m_vtxMin.z) * 0.5f;

	if (m_pRange != NULL)
	{
		D3DXVECTOR3 rangePos = m_pos;
		if (m_type == TYPE_FAN)
		{
			const float fanHalfDepth = m_pRange->GetSize().z;
			rangePos.x -= sinf(m_rot.y) * fanHalfDepth;
			rangePos.y = m_pos.y - 65.0f;
			rangePos.z -= cosf(m_rot.y) * fanHalfDepth;
		}
		m_pRange->SetPosition(rangePos);
		m_pRange->SetRotation(m_rot);
	}

	if (CollisionPlayer() == true && m_bCollisionOld != true)
	{
		//警戒・探索中にプレイヤーを視界内で捉えている間は、警戒を維持する。
		if (m_type == TYPE_FAN && m_state == STATE_ALERT)
		{
			m_nAlertTimer = NOISE_ALERT_FRAMES;
		}
		else if (m_type == TYPE_FAN && m_state == STATE_SEARCH)
		{
			m_nAlertTimer = TARGET_THREAT_NOISE_SEARCH_FRAMES;
		}
		return;
	}
}

//=============================================================================
//描画
void CTarget::Draw(void)
{
	//遠くのターゲットは描画しない。索敵・移動処理は止めない。
	CCamera* pCamera = CManager::GetCamera();
	if (pCamera != NULL)
	{
		const D3DXVECTOR3 cameraPos = pCamera->GetPositionV();
		const D3DXVECTOR3 diff = m_pos - cameraPos;
		const float drawDistanceSq =
			TARGET_MODEL_DRAW_DISTANCE * TARGET_MODEL_DRAW_DISTANCE;

		if (D3DXVec3LengthSq(&diff) > drawDistanceSq)
		{
			return;
		}
	}

	//敵の影は一旦描画しない（FPS確認用）
	//DrawShadow();

	D3DXMATRIX mtxRot, mtxTrans;
	LPDIRECT3DDEVICE9 pDevice = CManager::GetRenderer()->GetDevice();

	//ワールドマトリックスの初期化
	D3DXMatrixIdentity(&m_mtxWorld);

	D3DXMatrixRotationYawPitchRoll(&mtxRot, m_rot.y, m_rot.x, m_rot.z);

	D3DXMatrixMultiply(&m_mtxWorld, &m_mtxWorld, &mtxRot);

	D3DXMatrixTranslation(&mtxTrans, m_pos.x, m_pos.y, m_pos.z);

	D3DXMatrixMultiply(&m_mtxWorld, &m_mtxWorld, &mtxTrans);

	pDevice->SetTransform(D3DTS_WORLD, &m_mtxWorld);

	for (int nCntModel = 0; nCntModel < m_nNumModel; nCntModel++)
	{
		//モデルの描画
		if (m_apModel[nCntModel] != NULL)
		{
			m_apModel[nCntModel]->Draw();
		}
	}

	//警戒中・音源探索中だけ、頭上に「？」を表示する。
	DrawAlertMark();
}

//=============================================================================
//警戒アイコン用ビルボードの初期化
HRESULT CTarget::InitAlertMark(void)
{
	if (m_pAlertMarkVtxBuff != NULL)
	{
		return S_OK;
	}

	CTexture* pTexture = CManager::GetTexture();
	CRenderer* pRenderer = CManager::GetRenderer();
	if (pTexture == NULL || pRenderer == NULL || pRenderer->GetDevice() == NULL)
	{
		return E_FAIL;
	}

	//テクスチャは全ターゲットで共有する。
	if (g_nIdxAlertMarkTexture < 0)
	{
		g_nIdxAlertMarkTexture = pTexture->Register("data/TEXTURE/UI/question001.png");
	}
	if (g_nIdxAlertMarkTexture < 0)
	{
		return E_FAIL;
	}

	LPDIRECT3DDEVICE9 pDevice = pRenderer->GetDevice();
	if (FAILED(pDevice->CreateVertexBuffer(
		sizeof(VERTEX_3D) * 4,
		D3DUSAGE_WRITEONLY,
		FVF_VERTEX_3D,
		D3DPOOL_MANAGED,
		&m_pAlertMarkVtxBuff,
		NULL)))
	{
		m_pAlertMarkVtxBuff = NULL;
		return E_FAIL;
	}

	VERTEX_3D* pVtx = NULL;
	if (FAILED(m_pAlertMarkVtxBuff->Lock(0, 0, (void**)&pVtx, 0)))
	{
		m_pAlertMarkVtxBuff->Release();
		m_pAlertMarkVtxBuff = NULL;
		return E_FAIL;
	}

	//カメラ正面を向く四角形。位置と向きは描画時にターゲットへ合わせる。
	pVtx[0].pos = D3DXVECTOR3(-TARGET_ALERT_MARK_HALF_WIDTH, TARGET_ALERT_MARK_HEIGHT, 0.0f);
	pVtx[1].pos = D3DXVECTOR3( TARGET_ALERT_MARK_HALF_WIDTH, TARGET_ALERT_MARK_HEIGHT, 0.0f);
	pVtx[2].pos = D3DXVECTOR3(-TARGET_ALERT_MARK_HALF_WIDTH, 0.0f, 0.0f);
	pVtx[3].pos = D3DXVECTOR3( TARGET_ALERT_MARK_HALF_WIDTH, 0.0f, 0.0f);

	for (int index = 0; index < 4; ++index)
	{
		pVtx[index].nor = D3DXVECTOR3(0.0f, 0.0f, -1.0f);
		pVtx[index].col = D3DCOLOR_XRGB(255, 255, 255);
	}

	pVtx[0].tex = D3DXVECTOR2(0.0f, 0.0f);
	pVtx[1].tex = D3DXVECTOR2(1.0f, 0.0f);
	pVtx[2].tex = D3DXVECTOR2(0.0f, 1.0f);
	pVtx[3].tex = D3DXVECTOR2(1.0f, 1.0f);

	m_pAlertMarkVtxBuff->Unlock();
	return S_OK;
}

//=============================================================================
//警戒中の「？」をターゲットの頭上へビルボード表示する。
void CTarget::DrawAlertMark(void)
{
	if (m_bDying || m_pAlertMarkVtxBuff == NULL || g_nIdxAlertMarkTexture < 0 ||
		(m_state != STATE_ALERT && m_state != STATE_SEARCH))
	{
		return;
	}

	CRenderer* pRenderer = CManager::GetRenderer();
	CTexture* pTexture = CManager::GetTexture();
	if (pRenderer == NULL || pTexture == NULL || pRenderer->GetDevice() == NULL)
	{
		return;
	}

	LPDIRECT3DDEVICE9 pDevice = pRenderer->GetDevice();

	//描画ステートを保存し、アイコンの描画後に元へ戻す。
	DWORD oldAlphaBlend = FALSE;
	DWORD oldSrcBlend = D3DBLEND_ONE;
	DWORD oldDestBlend = D3DBLEND_ZERO;
	DWORD oldZEnable = TRUE;
	DWORD oldZWriteEnable = TRUE;
	DWORD oldZFunc = D3DCMP_LESSEQUAL;
	DWORD oldLighting = TRUE;
	DWORD oldCullMode = D3DCULL_CCW;
	D3DXMATRIX oldWorld;
	D3DXMATRIX view;
	D3DXMATRIX billboard;
	D3DXMATRIX trans;

	pDevice->GetRenderState(D3DRS_ALPHABLENDENABLE, &oldAlphaBlend);
	pDevice->GetRenderState(D3DRS_SRCBLEND, &oldSrcBlend);
	pDevice->GetRenderState(D3DRS_DESTBLEND, &oldDestBlend);
	pDevice->GetRenderState(D3DRS_ZENABLE, &oldZEnable);
	pDevice->GetRenderState(D3DRS_ZWRITEENABLE, &oldZWriteEnable);
	pDevice->GetRenderState(D3DRS_ZFUNC, &oldZFunc);
	pDevice->GetRenderState(D3DRS_LIGHTING, &oldLighting);
	pDevice->GetRenderState(D3DRS_CULLMODE, &oldCullMode);
	pDevice->GetTransform(D3DTS_WORLD, &oldWorld);
	pDevice->GetTransform(D3DTS_VIEW, &view);

	//奥の壁や床に隠れるよう深度テストは有効、深度書き込みは無効にする。
	pDevice->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
	pDevice->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
	pDevice->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
	pDevice->SetRenderState(D3DRS_ZENABLE, TRUE);
	pDevice->SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
	pDevice->SetRenderState(D3DRS_ZFUNC, D3DCMP_LESSEQUAL);
	pDevice->SetRenderState(D3DRS_LIGHTING, FALSE);
	pDevice->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);

	//ビューマトリックスの逆行列からカメラ正面向きの行列を作る。
	D3DXMatrixIdentity(&billboard);
	D3DXMatrixInverse(&billboard, NULL, &view);
	billboard._41 = 0.0f;
	billboard._42 = 0.0f;
	billboard._43 = 0.0f;

	//ターゲットの当たり判定上端より少し上へ配置する。
	D3DXMatrixTranslation(&trans,
		m_pos.x,
		m_pos.y + m_vtxMax.y + TARGET_ALERT_MARK_OFFSET_Y,
		m_pos.z);
	D3DXMatrixMultiply(&billboard, &billboard, &trans);
	pDevice->SetTransform(D3DTS_WORLD, &billboard);

	pDevice->SetStreamSource(0, m_pAlertMarkVtxBuff, 0, sizeof(VERTEX_3D));
	pDevice->SetFVF(FVF_VERTEX_3D);
	pDevice->SetTexture(0, pTexture->GetAddres(g_nIdxAlertMarkTexture));
	pDevice->DrawPrimitive(D3DPT_TRIANGLESTRIP, 0, 2);

	//他のモデル描画へ影響しないよう、変更した状態を復元する。
	pDevice->SetTransform(D3DTS_WORLD, &oldWorld);
	pDevice->SetRenderState(D3DRS_ALPHABLENDENABLE, oldAlphaBlend);
	pDevice->SetRenderState(D3DRS_SRCBLEND, oldSrcBlend);
	pDevice->SetRenderState(D3DRS_DESTBLEND, oldDestBlend);
	pDevice->SetRenderState(D3DRS_ZENABLE, oldZEnable);
	pDevice->SetRenderState(D3DRS_ZWRITEENABLE, oldZWriteEnable);
	pDevice->SetRenderState(D3DRS_ZFUNC, oldZFunc);
	pDevice->SetRenderState(D3DRS_LIGHTING, oldLighting);
	pDevice->SetRenderState(D3DRS_CULLMODE, oldCullMode);
}

//=============================================================================
//扇形索敵範囲の設定
D3DXVECTOR3 CTarget::SetFanRadius(const float radius)
{
	m_fFanRadius = radius;
	const float fanHalfDepth = m_fFanRadius * 0.5f;
	const float fanHalfWidth = fanHalfDepth * (TARGET_FAN_TEXTURE_WIDTH / TARGET_FAN_TEXTURE_HEIGHT);

	return D3DXVECTOR3(fanHalfWidth, 0.0f, fanHalfDepth);
}

//=============================================================================
// ステージコントローラーから位置・向きを反映する
void CTarget::SetStageControlPose(const D3DXVECTOR3 pos, const D3DXVECTOR3 rot)
{
	if (!m_bEnable || m_bDying)
	{
		return;
	}

	// 固定警備ターゲットは警戒・探索状態になっても位置と向きを変えない。
	m_bStageFixed = true;
	m_pos = pos;
	m_rot = rot;
	m_fTargetRotY = rot.y;
	m_state = STATE_PATROL;
	m_nAlertTimer = 0;
	m_nChaseDecisionTimer = 0;
	m_nChaseStuckTimer = 0;
	m_nChaseStuckCount = 0;
	m_vLastChasePos = pos;

	m_Center.x = m_pos.x + (m_vtxMax.x + m_vtxMin.x) * 0.5f;
	m_Center.z = m_pos.z + (m_vtxMax.z + m_vtxMin.z) * 0.5f;

	// 索敵範囲も固定警備ターゲットの位置と向きへ追従させる。
	if (m_pRange != NULL)
	{
		D3DXVECTOR3 rangePos = m_pos;
		if (m_type == TYPE_FAN)
		{
			const float fanHalfDepth = m_pRange->GetSize().z;
			rangePos.x -= sinf(m_rot.y) * fanHalfDepth;
			rangePos.y = m_pos.y - 65.0f;
			rangePos.z -= cosf(m_rot.y) * fanHalfDepth;
		}
		m_pRange->SetPosition(rangePos);
		m_pRange->SetRotation(m_rot);
	}
}

//=============================================================================
//爆弾破壊処理
void CTarget::Vigilance(void)
{
	//既に無効化されている場合はスキップ
	if (!m_bEnable)
	{
		return;
	}

	//自身の終了処理
	Uninit();

	//爆風領域を生成（パーティクルやSEはCVigilance側に任せる）
	CVigilance* pVigilance = CVigilance::Create(m_pos, 400.0f, 8.0f);
}

//=============================================================================
//爆風判定処理
bool CTarget::CollisionVigilanceRange(void)
{
	//CBombが登録されているPriorityのリストの先頭を取得
	CObject* pObj = CObject::GetTop(VIGILANCE_PRIORITY);

	while (pObj != NULL)
	{
		//TYPE_BOMB→タイプ判定で識別してキャストする
		if (pObj->GetType() == CObject::TYPE_TARGET)
		{
			CVigilance* pVigilance = static_cast<CVigilance*>(pObj);

			if (pVigilance != NULL)
			{
				//距離計算
				D3DXVECTOR3 diff = m_pos - pVigilance->GetPosition();
				float fDistSq = D3DXVec3LengthSq(&diff);

				float fRadius = pVigilance->GetRadius();
				float fRadiusSq = fRadius * fRadius;

				if (fDistSq <= fRadiusSq)
				{
					return true;	//爆発の範囲内に入っている
				}
			}
		}

		pObj = pObj->GetNext();		//次のオブジェクトへ
	}

	return false;
}

//=============================================================================
//ターゲットの死亡時処理
//ここでは Uninit() や Vigilance() を呼ばない。
//死亡演出が終わるまでターゲットを残す。
void CTarget::DethTarget(void)
{
	//既に無効化されている場合はスキップ
	if (!m_bEnable || m_bDying)
	{
		return;
	}

	//死亡演出開始
	m_bDying = true;
	m_nDeathTimer = 36;

	//最初から下方向へ落下させる
	m_fDeathVelocity = 2.5f;

	//死亡時のエフェクト位置
	D3DXVECTOR3 flashPos = m_pos;
	flashPos.y += (m_vtxMin.y + m_vtxMax.y) * 0.5f;

	//円形エフェクト
	CEffect::Create(
		CEffect::TEX_CIRCLE, flashPos, D3DXVECTOR3(0.0f, 0.0f, 0.0f), D3DXVECTOR3(55.0f, 55.0f, 0.0f), COLOR_YELLOW, 8);

	//火花エフェクト
	for (int spark = 0; spark < 18; ++spark)
	{
		const float angle = static_cast<float>(rand() % 628) * 0.01f;
		const float speed = 2.0f + static_cast<float>(rand() % 30) * 0.1f;

		const D3DXVECTOR3 sparkMove(
			cosf(angle) * speed,
			static_cast<float>(rand() % 41 - 20) * 0.1f,
			sinf(angle) * speed
		);

		const D3DXCOLOR sparkColor =
			(spark % 2 == 0) ? COLOR_YELLOW : COLOR_THIN_ORANGE;

		CEffect::Create(CEffect::TEX_DIAMOND, flashPos, sparkMove, D3DXVECTOR3(7.0f, 34.0f, 0.0f), sparkColor, 9);
		CSound::PlaySound_(CSound::SOUND_LABEL_EXPLOSION);
	}

	//索敵範囲を削除
	if (m_pRange != NULL)
	{
		m_pRange->Uninit();
		m_pRange = NULL;
	}

	//撃破音による警戒範囲を発生させる
	//銃を撃ったときと同じCNoiseを使用する
	CNoise::Create(D3DXVECTOR3(m_pos.x, m_pos.y - 69.0f, m_pos.z), COLOR_YELLOW);
}

//=============================================================================
//=============================================================================
//左右に壁があるかを調べる
bool CTarget::DetectWallSides(float maxDistance, float& leftDistance, float& rightDistance) const
{
	TARGET_RAY_INFO rayInfo = {};
	rayInfo.bEnable = m_bEnable;
	rayInfo.pos = m_pos;
	rayInfo.rot = m_rot;
	rayInfo.vtxMin = m_vtxMin;
	rayInfo.vtxMax = m_vtxMax;

	return CTargetRay::DetectWallSides(rayInfo, maxDistance, leftDistance, rightDistance);
}

//=============================================================================
//指定方向の壁までの距離を調べる
float CTarget::DetectWallRay(const D3DXVECTOR3& dir, float maxDistance, const D3DXVECTOR3* pCheckPosition) const
{
	TARGET_RAY_INFO rayInfo = {};
	rayInfo.bEnable = m_bEnable;
	rayInfo.pos = m_pos;
	rayInfo.rot = m_rot;
	rayInfo.vtxMin = m_vtxMin;
	rayInfo.vtxMax = m_vtxMax;

	return CTargetRay::DetectWallRay(rayInfo, dir, maxDistance, pCheckPosition);
}

//前方に壁があるとき、どちらへ曲がるか決める
//=============================================================================
//警戒中の音源地点への移動
//プレイヤーの現在位置ではなく、音を聞いた瞬間に記録した座標へ向かう。
//進路上の壁を確認し、壁がある場合は別方向へ回り込む。
void CTarget::UpdateAlertMovement(void)
{
	D3DXVECTOR3 toNoise = m_enemyPos - m_pos;
	toNoise.y = 0.0f;
	const float distanceSq = D3DXVec3LengthSq(&toNoise);

	//追跡機能がオフなら移動せず、音がした方向を向いて警戒する。
	if (!m_bChaseEnabled)
	{
		if (distanceSq > 0.0001f)
		{
			m_fTargetRotY = atan2f(-toNoise.x, -toNoise.z);
		}

		const float lookAngleDiff = NormalizeAngle(m_fTargetRotY - m_rot.y);
		if (fabsf(lookAngleDiff) <= TARGET_THREAT_TURN_SPEED * 1.5f)
		{
			m_rot.y = m_fTargetRotY;
		}
		else
		{
			m_rot.y += (lookAngleDiff > 0.0f) ? TARGET_THREAT_TURN_SPEED : -TARGET_THREAT_TURN_SPEED;
		}
		m_rot.y = NormalizeAngle(m_rot.y);
		return;
	}

	//音源に十分近づいたら移動を終了し、その場で周囲を調べる。
	if (distanceSq <= TARGET_THREAT_ALERT_STOP_DISTANCE * TARGET_THREAT_ALERT_STOP_DISTANCE)
	{
		m_state = STATE_SEARCH;
		m_nAlertTimer = TARGET_THREAT_NOISE_SEARCH_FRAMES;
		m_nChaseDecisionTimer = 0;
		m_nChaseStuckTimer = 0;
		m_nChaseStuckCount = 0;
		m_fTargetRotY = atan2f(-toNoise.x, -toNoise.z);
		return;
	}

	if (m_nChaseDecisionTimer <= 0)
	{//進路の再判定。壁を避けながら音源までの距離が短くなる方向を選ぶ。
		const float desiredYaw = atan2f(-toNoise.x, -toNoise.z);
		const float angleOffsets[8] =
		{
			0.0f,
			D3DX_PI / 4.0f,
			-D3DX_PI / 4.0f,
			D3DX_PI / 2.0f,
			-D3DX_PI / 2.0f,
			D3DX_PI * 0.75f,
			-D3DX_PI * 0.75f,
			D3DX_PI
		};

		float bestScore = FLT_MAX;
		float bestYaw = desiredYaw;
		bool foundDirection = false;
		float longestClearDistance = -1.0f;
		float safestYaw = m_rot.y;

		for (int index = 0; index < 8; ++index)
		{
			const float candidateYaw = NormalizeAngle(desiredYaw + angleOffsets[index]);
			const D3DXVECTOR3 direction(
				-sinf(candidateYaw),
				0.0f,
				-cosf(candidateYaw));

			const float wallDistance = DetectWallRay(direction, TARGET_ALERT_LOOKAHEAD);
			const float clearDistance = (wallDistance < 0.0f)
				? TARGET_ALERT_LOOKAHEAD : wallDistance;

			if (clearDistance > longestClearDistance)
			{
				longestClearDistance = clearDistance;
				safestYaw = candidateYaw;
			}

			//近い位置に壁がある方向は候補から外す。
			if (wallDistance >= 0.0f && wallDistance < TARGET_ALERT_LOOKAHEAD - 65.0f)
			{
				continue;
			}

			const D3DXVECTOR3 nextPos = m_pos + direction * TARGET_ALERT_LOOKAHEAD;
			D3DXVECTOR3 remain = m_enemyPos - nextPos;
			remain.y = 0.0f;

			//音源へ近づけるほど低評価（小さい値）にする。
			//向きの変更が大きすぎる候補には軽いペナルティを加える。
			const float turnAmount = fabsf(NormalizeAngle(candidateYaw - m_rot.y));
			const float score = D3DXVec3Length(&remain) + turnAmount * 85.0f;

			if (score < bestScore)
			{
				bestScore = score;
				bestYaw = candidateYaw;
				foundDirection = true;
			}
		}

		if (foundDirection)
		{
			m_fTargetRotY = bestYaw;
		}
		else
		{//周囲がふさがっている場合は、最も空間のある方向へ一度切り返す。
			m_fChaseTurnSign *= -1.0f;
			m_fTargetRotY = NormalizeAngle(safestYaw + m_fChaseTurnSign * D3DX_PI * 0.5f);
		}

		m_nChaseDecisionTimer = TARGET_THREAT_ALERT_DECISION_INTERVAL;
	}

	//一定間隔で実際に移動できているか調べる。
	if (++m_nChaseStuckTimer >= TARGET_THREAT_ALERT_STUCK_INTERVAL)
	{
		D3DXVECTOR3 moved = m_pos - m_vLastChasePos;
		moved.y = 0.0f;
		if (D3DXVec3LengthSq(&moved) < 36.0f)
		{
			++m_nChaseStuckCount;
		}
		else
		{
			m_nChaseStuckCount = 0;
		}

		m_vLastChasePos = m_pos;
		m_nChaseStuckTimer = 0;

		if (m_nChaseStuckCount >= 2)
		{//同じ場所に留まり続けたら旋回方向を反転して進路を再選択する。
			m_fChaseTurnSign *= -1.0f;
			m_fTargetRotY = NormalizeAngle(m_rot.y + m_fChaseTurnSign * D3DX_PI * 0.5f);
			m_nChaseDecisionTimer = TARGET_THREAT_ALERT_DECISION_INTERVAL;
			m_nChaseStuckCount = 0;
		}
	}

	//目標方向へ少しずつ旋回する。
	const float angleDiff = NormalizeAngle(m_fTargetRotY - m_rot.y);
	if (fabsf(angleDiff) <= TARGET_THREAT_TURN_SPEED * 1.5f)
	{
		m_rot.y = m_fTargetRotY;
	}
	else
	{
		m_rot.y += (angleDiff > 0.0f) ? TARGET_THREAT_TURN_SPEED : -TARGET_THREAT_TURN_SPEED;
	}
	m_rot.y = NormalizeAngle(m_rot.y);

	//旋回しながら前進し、進路上の壁と次の移動位置の重なりを確認する。
	const D3DXVECTOR3 forward(-sinf(m_rot.y), 0.0f, -cosf(m_rot.y));
	D3DXVECTOR3 nextPos = m_pos;
	nextPos.x += forward.x * TARGET_THREAT_ALERT_MOVE_SPEED;
	nextPos.z += forward.z * TARGET_THREAT_ALERT_MOVE_SPEED;

	const float wallDistance = DetectWallRay(
		forward, TARGET_THREAT_ALERT_MOVE_SPEED * 2.0f + 35.0f, &nextPos);

	if (wallDistance < 0.0f || wallDistance > TARGET_THREAT_ALERT_MOVE_SPEED + 25.0f)
	{
		m_pos = nextPos;
	}
	else
	{
		//進路上に壁がある場合は、次のフレームで別方向を探す。
		m_nChaseDecisionTimer = 0;
	}

	if (m_nChaseDecisionTimer > 0)
	{
		--m_nChaseDecisionTimer;
	}
}

void CTarget::DecideTurn(void)
{
	float leftDistance = -1.0f;
	float rightDistance = -1.0f;
	DetectWallSides(TARGET_SIDE_CHECK_DIST, leftDistance, rightDistance);

	const bool leftOpen = (leftDistance < 0.0f || leftDistance > TARGET_SIDE_OPEN_DIST);
	const bool rightOpen = (rightDistance < 0.0f || rightDistance > TARGET_SIDE_OPEN_DIST);

	float turn;		//rot.yに足す角度(+が左)
	if (leftOpen && rightOpen)
	{//両方開いていればランダム
		turn = (rand() % 2 == 0) ? D3DX_PI * 0.5f : -D3DX_PI * 0.5f;
	}
	else if (leftOpen)
	{
		turn = D3DX_PI * 0.5f;
	}
	else if (rightOpen)
	{
		turn = -D3DX_PI * 0.5f;
	}
	else
	{//行き止まりなので反転
		turn = D3DX_PI;
	}

	m_fTargetRotY = NormalizeAngle(m_rot.y + turn);
	m_state = STATE_TURN;
}

//=============================================================================
//目標の向きまで旋回する
void CTarget::UpdateTurn(void)
{
	const float diff = NormalizeAngle(m_fTargetRotY - m_rot.y);

	if (fabsf(diff) <= TARGET_THREAT_TURN_SPEED)
	{
		m_rot.y = m_fTargetRotY;
		m_state = STATE_PATROL;
	}
	else
	{
		m_rot.y += (diff > 0.0f) ? TARGET_THREAT_TURN_SPEED : -TARGET_THREAT_TURN_SPEED;
	}
	m_rot.y = NormalizeAngle(m_rot.y);
}

//=============================================================================
//弾の当たり判定
bool CTarget::CollisionBullet(const D3DXVECTOR3& start, const D3DXVECTOR3& end, float radius) const
{
	if (!m_bEnable || m_bDying || radius < 0.0f)
	{
		return false;
	}

	//ターゲットの回転と位置から、ワールド行列と逆行列を作る
	D3DXMATRIX rotation, translation, world, inverseWorld;
	D3DXMatrixRotationYawPitchRoll(&rotation, m_rot.y, m_rot.x, m_rot.z);
	D3DXMatrixTranslation(&translation, m_pos.x, m_pos.y, m_pos.z);
	D3DXMatrixMultiply(&world, &rotation, &translation);

	if (D3DXMatrixInverse(&inverseWorld, NULL, &world) == NULL)
	{
		return false;
	}

	//弾の移動区間を、ターゲット基準の座標に変換する
	D3DXVECTOR3 localStart, localEnd;
	D3DXVec3TransformCoord(&localStart, &start, &inverseWorld);
	D3DXVec3TransformCoord(&localEnd, &end, &inverseWorld);

	//弾の半径分だけターゲットの箱を広げる
	const float minBounds[3] = { m_vtxMin.x - radius, m_vtxMin.y - radius, m_vtxMin.z - radius };
	const float maxBounds[3] = { m_vtxMax.x + radius, m_vtxMax.y + radius, m_vtxMax.z + radius };
	const float from[3] = { localStart.x, localStart.y, localStart.z };
	const float to[3] = { localEnd.x, localEnd.y, localEnd.z };

	//線分が箱に入る時刻と、箱から出る時刻
	float enter = 0.0f;
	float leave = 1.0f;

	for (int axis = 0; axis < 3; ++axis)
	{
		const float delta = to[axis] - from[axis];

		//この軸に移動していなければ、箱の外にある時点で衝突しない
		if (fabsf(delta) < 0.000001f)
		{
			if (from[axis] < minBounds[axis] || from[axis] > maxBounds[axis])
			{
				return false;
			}
			continue;
		}

		//この軸で箱に入る時刻と出る時刻を求める
		float time1 = (minBounds[axis] - from[axis]) / delta;
		float time2 = (maxBounds[axis] - from[axis]) / delta;

		if (time1 > time2)
		{
			const float temp = time1;
			time1 = time2;
			time2 = temp;
		}

		if (time1 > enter)
		{
			enter = time1;
		}
		if (time2 < leave)
		{
			leave = time2;
		}

		//3軸に共通する通過時間がなければ衝突しない
		if (enter > leave)
		{
			return false;
		}
	}

	return true;
}

//=============================================================================
//シャドウ
void CTarget::DrawShadow(void)
{
	if (!m_bEnable)
	{
		return;
	}

	CRenderer* pRenderer = CManager::GetRenderer();
	LPDIRECT3DDEVICE9 pDevice = pRenderer->GetDevice();

	//光源方向の設定
	D3DXVECTOR4 lightDir(-10.0f, 20.0f, 10.0f, 0.0f);

	//CFieldから平面情報（位置と法線）を取得
	D3DXVECTOR3 planePoint(0.0f, 0.0f, 0.0f);
	D3DXVECTOR3 planeNormal(0.0f, 1.0f, 0.0f);

	CField* pField = CGame::GetField(); //ゲーム管理クラスからフィールドを取得

	if (pField != NULL)
	{
		planePoint = pField->GetPlanePoint();
		planePoint.y += 1.0f;
		planeNormal = pField->GetPlaneNormal();
	}

	//影行列の生成(※webサイト:〇×の深度バッファシャドウ。忘れたら見る)
	D3DXPLANE plane;
	D3DXPlaneFromPointNormal(&plane, &planePoint, &planeNormal);

	//マトリックスシャドウ
	D3DXMATRIX mtxShadow;
	D3DXMatrixShadow(&mtxShadow, &lightDir, &plane);

	//ワールド行列の計算と合成
	D3DXMATRIX mtxRot, mtxTrans, mtxWorld;
	D3DXMatrixIdentity(&mtxWorld);
	D3DXMatrixRotationYawPitchRoll(&mtxRot, m_rot.y, m_rot.x, m_rot.z);
	D3DXMatrixTranslation(&mtxTrans, m_pos.x, m_pos.y, m_pos.z);
	mtxWorld = mtxRot * mtxTrans;

	D3DXMATRIX mtxShadowWorld = mtxWorld * mtxShadow;
	pDevice->SetTransform(D3DTS_WORLD, &mtxShadowWorld);

	//チラつき防止設定
	float fSlopeBias = 1.0f;
	float fDepthBias = -0.0001f;
	float fZeroBias = 0.0f;

	pDevice->SetRenderState(D3DRS_SLOPESCALEDEPTHBIAS, *reinterpret_cast<DWORD*>(&fSlopeBias));
	pDevice->SetRenderState(D3DRS_DEPTHBIAS, *reinterpret_cast<DWORD*>(&fDepthBias));

	//減算合成(大事)
	pDevice->SetRenderState(D3DRS_BLENDOP, D3DBLENDOP_REVSUBTRACT);
	pDevice->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
	pDevice->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_ONE);

	//テクスチャはいらない
	pDevice->SetTexture(0, NULL);

	D3DMATERIAL9 matShadow;
	ZeroMemory(&matShadow, sizeof(matShadow));
	matShadow.Diffuse = D3DXCOLOR(1.0f, 1.0f, 1.0f, 0.5f); //アルファ値0.5で半透明
	pDevice->SetMaterial(&matShadow);

	for (int nCntModel = 0; nCntModel < m_nNumModel; nCntModel++)
	{
		if (m_apModel[nCntModel] != NULL) m_apModel[nCntModel]->Draw();
	}

	//減算合成をリセット
	pDevice->SetRenderState(D3DRS_BLENDOP, D3DBLENDOP_ADD);
	pDevice->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
	pDevice->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);

	//ステートの復元
	pDevice->SetRenderState(D3DRS_SLOPESCALEDEPTHBIAS, *reinterpret_cast<DWORD*>(&fZeroBias));
	pDevice->SetRenderState(D3DRS_DEPTHBIAS, *reinterpret_cast<DWORD*>(&fZeroBias));
}

//=============================================================================
//プレイヤーとの当たり判定
bool CTarget::CollisionPlayer(void)
{
	if (!m_bEnable || m_bDying)
	{
		return false;
	}

	//プレイヤーとシーンの取得
	CScene* pScene = CManager::GetScene();
	CPlayer* pPlayer = NULL;

	if (pScene->GetMode() == CScene::MODE_GAME)
	{
		pPlayer = CGame::GetPlayer();
	}
	else if (pScene->GetMode() == CScene::MODE_TUTORIAL)
	{
		pPlayer = CTutorial::GetPlayer();
	}

	if (pPlayer == NULL)
	{//NULLたったらfalseを返す
		return false;
	}

	//プレイヤーの座標
	D3DXVECTOR3 pos = pPlayer->GetPosition();

	//プレイヤーが高さの範囲内にいるか
	if (m_type == TYPE_FAN)
	{//FANタイプの時は扇形の当たり判定にする
		const float fanHeight = m_pRange->GetPosition().y;
		if (fabsf(pos.y - fanHeight) > 100.0f)
		{
			return false;
		}
		if (!m_pRange->CollisionFan(pos, m_pRange->GetRotation().y))
		{
			return false;
		}

		D3DXVECTOR3 rayStart(m_pos.x, m_pos.y + (m_vtxMin.y + m_vtxMax.y) * 0.5f, m_pos.z);
		D3DXVECTOR3 rayEnd = pos;
		rayEnd.y += (pPlayer->GetMode() == CPlayer::MODE_SPIDER) ? 15.0f : 70.0f;
		CObjectX** walls = NULL;
		int wallCount = 0;
		if (pScene->GetMode() == CScene::MODE_GAME)
		{
			walls = CGame::GetModelWall();
			wallCount = CGame::GetNumModelWall();
		}
		else if (pScene->GetMode() == CScene::MODE_TUTORIAL)
		{
			walls = CTutorial::GetObjectXWall();
			while (wallCount < MAX_WALL && walls[wallCount] != NULL)
			{
				++wallCount;
			}
		}

		const D3DXVECTOR3 rayDelta = rayEnd - rayStart;
		const float rayLength = D3DXVec3Length(&rayDelta);
		for (int index = 0; walls != NULL && index < wallCount; ++index)
		{
			CObjectX* pWall = walls[index];
			float hitDistance = 0.0f;
			if (pWall != NULL && pWall->GetType() == CObjectX::TYPE_WALL &&
				CTargetRay::RayIntersectsObjectXBounds(pWall, rayStart, rayEnd, &hitDistance) &&
				hitDistance > 1.0f && hitDistance < rayLength - 1.0f)
			{
				return false;
			}
		}
		return true;
	}

	if (pos.y < m_pos.y + m_vtxMin.y || pos.y > m_pos.y + m_vtxMax.y)
	{
		return false;
	}

	//プレイヤーの半径
	float playerRadius = pPlayer->GetCollsionSize();

	//オブジェクトの中心を原点とした、プレイヤーの相対座標
	float relativeX = pos.x - m_Center.x;
	float relativeZ = pos.z - m_Center.z;

	//プレイヤーの座標を、オブジェクトの向きの逆に回転させて計算
	float localPlayerX = relativeX * cosf(-m_rot.y) - relativeZ * sinf(-m_rot.y);
	float localPlayerZ = relativeX * sinf(-m_rot.y) + relativeZ * cosf(-m_rot.y);

	//最小・最大幅
	float halfWidthX = (m_vtxMax.x - m_vtxMin.x) * 0.5f;
	float halfWidthZ = (m_vtxMax.z - m_vtxMin.z) * 0.5f;

	float minX = -halfWidthX;
	float maxX = halfWidthX;
	float minZ = -halfWidthZ;
	float maxZ = halfWidthZ;

	//四角形上で、プレイヤーに一番近い「最近傍点」を求める
	float closestX = max(minX, min(localPlayerX, maxX));
	float closestZ = max(minZ, min(localPlayerZ, maxZ));

	//プレイヤーと最近傍点の距離を計算する
	float diffX = localPlayerX - closestX;
	float diffZ = localPlayerZ - closestZ;
	float distanceSq = (diffX * diffX) + (diffZ * diffZ);

	//当たり判定
	if (distanceSq <= (playerRadius * playerRadius))
	{
		float distance = sqrtf(distanceSq);

		if (distance == 0.0f)
		{
			diffX = 0.0f;
			diffZ = 1.0f;
			distance = 1.0f;
		}

		//めり込んでいる長さ
		float overlap = playerRadius - distance;

		//-----------------------------------------------------------------
		//壁に向かって進んでいるかチェック
		D3DXVECTOR3 playerMove = pPlayer->GetMove();

		//XZ平面(水平方向)での移動量
		float moveSpeedXZSq = playerMove.x * playerMove.x + playerMove.z * playerMove.z;
		bool bIsMovingTowardsWall = false;

		//水平方向に少しでも移動していれば判定を行う
		if (moveSpeedXZSq > 0.0001f)
		{
			//プレイヤーの移動ベクトルを壁のローカル空間に変換
			float localMoveX = playerMove.x * cosf(-m_rot.y) - playerMove.z * sinf(-m_rot.y);
			float localMoveZ = playerMove.x * sinf(-m_rot.y) + playerMove.z * cosf(-m_rot.y);

			//壁の最近傍点に向かうベクトルと移動ベクトルの内積
			float dot = (diffX * localMoveX) + (diffZ * localMoveZ);

			//内積がマイナス→壁に向かって進んでいる
			if (dot < 0.0f)
			{
				bIsMovingTowardsWall = true;
			}
		}

		//壁の表面(XZ軸)への押し戻し
		//押し戻しベクトルの計算(diffX or Y / distance)
		localPlayerX += diffX / distance * overlap;
		localPlayerZ += diffZ / distance * overlap;

		float origCos = cosf(m_rot.y);
		float origSin = sinf(m_rot.y);

		float worldCorrectedX = localPlayerX * origCos - localPlayerZ * origSin;
		float worldCorrectedZ = localPlayerX * origSin + localPlayerZ * origCos;

		pos.x = m_Center.x + worldCorrectedX;
		pos.z = m_Center.z + worldCorrectedZ;

		//押し戻した位置を確定
		pPlayer->SetPosition(pos);
		return true;
	}
	return false;
}

//=============================================================================
//カメラとの当たり判定	(プレイヤーの判定とほぼ同じ)
bool CTarget::CollisionCamera(void)
{
	//カメラの取得posの取得
	CCamera* pCamera = CManager::GetCamera();
	D3DXVECTOR3 pos = pCamera->GetPositionV();

	//カメラの半径
	float cameraRadius = 20.0f;

	//オブジェクトの中心を原点とした、カメラの相対座標(relative→相対座標の英語)
	float relativeX = pos.x - m_Center.x;
	float relativeZ = pos.z - m_Center.z;

	//カメラの座標を、オブジェクトの向き(m_rot.y)の逆に回転させて計算
	float localCameraX = relativeX * cosf(-m_rot.y) - relativeZ * sinf(-m_rot.y);
	float localCameraZ = relativeX * sinf(-m_rot.y) + relativeZ * cosf(-m_rot.y);

	//シンプルに計算したいからローカル空間（回転していないもの）として、最小・最大幅を定義
	float halfWidthX = (m_vtxMax.x - m_vtxMin.x) * 0.5f;
	float halfWidthZ = (m_vtxMax.z - m_vtxMin.z) * 0.5f;

	//わかりやすく変換。オブジェクトのAABB範囲
	float minX = -halfWidthX;
	float maxX = halfWidthX;
	float minZ = -halfWidthZ;
	float maxZ = halfWidthZ;

	//四角形上で、カメラに一番近い「最近傍点」を求める
	float closestX = max(minX, min(localCameraX, maxX));
	float closestZ = max(minZ, min(localCameraZ, maxZ));

	//カメラと最近傍点の距離を計算する
	float diffX = localCameraX - closestX;
	float diffZ = localCameraZ - closestZ;
	float distanceSq = (diffX * diffX) + (diffZ * diffZ);

	//当たり判定とローカル空間での押し戻し
	if (distanceSq <= (cameraRadius * cameraRadius))
	{
		float distance = sqrtf(distanceSq);

		if (distance == 0.0f)
		{//distanceが0
			return false;
		}

		//めり込んでいる長さ
		float overlap = cameraRadius - distance;

		//ローカル空間側で、カメラの位置をめり込んだ分だけ押し戻す(押し戻しベクトルの計算（ローカル空間))
		localCameraX += (diffX / distance) * overlap;
		localCameraZ += (diffZ / distance) * overlap;

		//補正したローカル座標を、元のワールド空間（回転した世界）に逆翻訳して戻す
		float origCos = cosf(m_rot.y);
		float origSin = sinf(m_rot.y);

		//本来の向き（m_rot.y）に回転を戻す
		float worldCorrectedX = localCameraX * origCos - localCameraZ * origSin;
		float worldCorrectedZ = localCameraX * origSin + localCameraZ * origCos;

		//オブジェクトの中心座標を足して、最終的なカメラのワールド座標を決定
		pos.x = m_Center.x + worldCorrectedX;
		pos.z = m_Center.z + worldCorrectedZ;

		//座標をカメラに渡す
		pCamera->SetPositionV(pos);

		return true;
	}
	return false;
}

//=============================================================================
//影の描画
HRESULT CTarget::LoadParentModel(const std::string& fileName)
{
	FILE* pFile = fopen(fileName.c_str(), "r");

	if (pFile == NULL)
	{//読み込み失敗
		return E_FAIL;
	}

	static char aStr[MAX_STRING] = {};		    //文字列読み込み
	static char aStrCpy[MAX_STRING] = {};	    //文字列複製(整理)
	static char* pStart = NULL;				    //文字列開始位置
	static char aModelPath[FILE_MAX] = {};		//モデルのファイル名読み込み
	int nIdx = 0;								//モデルのインデックス読み込み
	int nParent = 0;							//モデルの親インデックス読み込み
	D3DXVECTOR3 pos = {};						//位置読み込み
	D3DXVECTOR3 rot = {};						//向き読み込み
	int nCntParts = 0;							//パーツ数カウント
	int nCntFileName = 0;							//ファイル名カウント
	int nCntModel = 0;							//モデル数

	while (true)
	{
		memset(aStr, 0, sizeof(aStr));			//文字列クリア
		(void)fgets(aStr, sizeof(aStr), pFile);	//一列読み込み

		if (strstr(aStr, LOAD_START) != NULL)
		{//LOAD_STARTを読み込めば読み込み開始
			break;
		}

		if (feof(pFile) != NULL)
		{//読み込み失敗
			return E_FAIL;
		}
	}

	while (true)
	{
		memset(aStr, 0, sizeof(aStr));				//文字列クリア
		memset(aStrCpy, 0, sizeof(aStrCpy));		//コピーもクリア
		(void)fgets(aStr, sizeof(aStr), pFile);		//一列読み込み
		LoadEnableString(&aStrCpy[0], &aStr[0]);	//有効文字だけ抜き取って複製

		if (strstr(aStr, LOAD_NUMMODEL))
		{//NUM_MODELを読み込んだ
			if ((pStart = strchr(aStr, '=')) == NULL)
			{
				continue;
			}

			(void)sscanf(pStart + 1, "%d", &nCntModel);
		}

		if (strstr(aStr, LOAD_MODEL))
		{//MODEL_FILENAMEを読み込んだ

			if ((pStart = strchr(aStr, '=')) == NULL)
			{
				continue;
			}

			(void)sscanf(pStart + 1, "%s", &aModelPath);

			LoadParentFile(aModelPath, nCntFileName, nCntModel);
			nCntFileName++;
		}

		if (strstr(aStr, LOAD_PLAYER))
		{//CHARACTERSETを読み込んだ
			while (true)
			{
				memset(aStr, 0, sizeof(aStr));				//文字列クリア
				memset(aStrCpy, 0, sizeof(aStrCpy));		//コピーもクリア
				(void)fgets(aStr, sizeof(aStr), pFile);		//一列読み込み
				LoadEnableString(&aStrCpy[0], &aStr[0]);	//有効文字だけ抜き取って複製

				if (strcmp(aStrCpy, LOAD_PARTS) == 0)
				{//PARTSSETを読み込んだ
					while (true)
					{
						memset(aStr, 0, sizeof(aStr));
						memset(aStrCpy, 0, sizeof(aStrCpy));
						(void)fgets(aStr, sizeof(aStr), pFile);
						LoadEnableString(&aStrCpy[0], &aStr[0]);

						if (strstr(aStr, LOAD_INDEX))
						{//INDEXを読み込んだ
							if ((pStart = strchr(aStr, '=')) == NULL)
							{
								continue;
							}

							(void)sscanf(pStart + 1, "%d", &nIdx);
							continue;
						}

						if (strstr(aStr, LOAD_PARENT))
						{//PARENTを読み込んだ
							if ((pStart = strchr(aStr, '=')) == NULL)
							{
								continue;
							}

							(void)sscanf(pStart + 1, "%d", &nParent);
							continue;
						}

						if (strstr(aStr, LOAD_POS))
						{//POSを読み込んだ
							if ((pStart = strchr(aStr, '=')) == NULL)
							{
								continue;
							}

							(void)sscanf(pStart + 1, "%f %f %f", &pos.x, &pos.y, &pos.z);
							continue;
						}

						if (strstr(aStr, LOAD_ROT))
						{//ROTを読み込んだ
							if ((pStart = strchr(aStr, '=')) == NULL)
							{
								continue;
							}

							(void)sscanf(pStart + 1, "%f %f %f", &rot.x, &rot.y, &rot.z);
							continue;
						}

						if (strcmp(aStrCpy, LOAD_ENDPARTS) == 0)
						{//END_PARTSSETを読み込んだ
							LoadOffSet(pos, rot, nParent, nIdx);
							nCntParts++;

							//値をクリア
							memset(&pos, NULL, sizeof(D3DXVECTOR3));
							memset(&rot, NULL, sizeof(D3DXVECTOR3));
							nIdx = 0;
							nParent = 0;
							break;
						}
					}
				}

				if (strcmp(aStrCpy, LOAD_ENDPLAYER) == 0)
				{//END_CHARACTERSETを読み込んだ
					nCntParts = 0;
					break;
				}
			}
		}

		if (strcmp(aStrCpy, LOAD_END) == 0)
		{// END_SCRIPTを読み込んだ
			// 読み込み終了
			fclose(pFile);
			break;
		}
	}

	return S_OK;
}

//=============================================================================
//階層構造のモデルファイルをロード
void CTarget::LoadParentFile(const std::string& fileName, int nIdxFile, int nMaxModel)
{
	if (nIdxFile < nMaxModel)
	{
		m_aModelInfo[nIdxFile].FileName = fileName;
	}
}

//=============================================================================
//オフセット読み込み処理
void CTarget::LoadOffSet(D3DXVECTOR3 pos, D3DXVECTOR3 rot, int nIdxParent, int nIdxModel)
{
	CDebugproc* pDebug = CManager::GetDebugproc();

	int nIdx = m_nNumModel;

	m_aModelInfo[nIdx].nIdxModel = nIdxModel;
	m_aModelInfo[nIdx].nIdxParent = nIdxParent;
	m_aModelInfo[nIdx].pos = pos;
	m_aModelInfo[nIdx].rot = rot;

	m_nNumModel++;
}

//=============================================================================
//モーション情報読み込み処理
HRESULT CTarget::LoadMotionInfo(const std::string& fileName)
{
	FILE* pMotionFile = fopen(fileName.c_str(), "r");

	if (pMotionFile == NULL)
	{// 読み込み失敗
		return E_FAIL;
	}

	static char aStr[MAX_STRING] = {};				// 文字列読み込み
	static char aStrCpy[MAX_STRING] = {};			// 文字列複製(整理)
	static char* pStart = NULL;						// 文字列開始位置
	static char aModelPath[FILE_MAX] = {};			// モデルのファイル名読み込み
	int nIdx = 0;									// モデルのインデックス読み込み
	int nParent = 0;								// モデルの親インデックス読み込み
	D3DXVECTOR3 pos = {};							// 位置読み込み
	D3DXVECTOR3 rot = {};							// 向き読み込み
	int nNumModel = 0;								// モデル数読み込み
	int nCntMotion = 0;								// モーション数カウント
	int bLoop = false;								// ループするかどうか読み込み
	int nNumKey = 0;								// キー数読み込み
	static CMotion::KEY_INFO KeyInfo[MAX_KEY] = {};	// キー情報読み込み
	int nCntKey = 0;								// キー数カウント
	int nCntParts = 0;								// パーツ数カウント

	while (true)
	{
		memset(aStr, NULL, sizeof(aStr));				// 文字列クリア
		(void)fgets(aStr, sizeof(aStr), pMotionFile);	// 一列読み込み

		if (strstr(aStr, LOAD_START) != NULL)
		{// LOAD_STARTを読み込めば読み込み開始
			break;
		}

		if (feof(pMotionFile) != NULL)
		{// 読み込み失敗
			return E_FAIL;
		}
	}

	while (true)
	{
		memset(aStr, NULL, sizeof(aStr));
		memset(aStrCpy, NULL, sizeof(aStrCpy));
		(void)fgets(aStr, sizeof(aStr), pMotionFile);
		LoadEnableString(&aStrCpy[0], &aStr[0]);

		if (strcmp(aStrCpy, LOAD_MOTIONINFO) == 0)
		{// MOTIONSETを読み込んだ
			while (true)
			{
				memset(aStr, NULL, sizeof(aStr));
				memset(aStrCpy, NULL, sizeof(aStrCpy));
				(void)fgets(aStr, sizeof(aStr), pMotionFile);
				LoadEnableString(&aStrCpy[0], &aStr[0]);

				if (strstr(aStr, LOAD_MOTIONLOOP))
				{// LOOPを読み込んだ
					if ((pStart = strchr(aStr, '=')) == NULL)
					{
						continue;
					}

					(void)sscanf(pStart + 1, "%d", &bLoop);
					continue;
				}

				if (strstr(aStr, LOAD_NUMKEY))
				{// NUM_KEYを読み込んだ
					if ((pStart = strchr(aStr, '=')) == NULL)
					{
						continue;
					}

					(void)sscanf(pStart + 1, "%d", &nNumKey);
					continue;
				}

				if (strcmp(aStrCpy, LOAD_KEYSET) == 0)
				{// KEYSETを読み込んだ
					while (true)
					{
						memset(aStr, NULL, sizeof(aStr));
						memset(aStrCpy, NULL, sizeof(aStrCpy));
						(void)fgets(aStr, sizeof(aStr), pMotionFile);
						LoadEnableString(&aStrCpy[0], &aStr[0]);

						if (strstr(aStr, LOAD_FRAME))
						{// FRAMEを読み込んだ
							if ((pStart = strchr(aStr, '=')) == NULL)
							{
								continue;
							}

							(void)sscanf(pStart + 1, "%d", &KeyInfo[nCntKey].nFrame);
							continue;
						}

						if (strcmp(aStrCpy, LOAD_KEY) == 0)
						{// KEYを読み込んだ
							while (true)
							{
								memset(aStr, NULL, sizeof(aStr));
								memset(aStrCpy, NULL, sizeof(aStrCpy));
								(void)fgets(aStr, sizeof(aStr), pMotionFile);
								LoadEnableString(&aStrCpy[0], &aStr[0]);

								if (strstr(aStr, LOAD_POS))
								{// POSを読み込んだ
									if ((pStart = strchr(aStr, '=')) == NULL)
									{
										continue;
									}

									(void)sscanf(pStart + 1, "%f %f %f", &KeyInfo[nCntKey].aKey[nCntParts].fPosX, &KeyInfo[nCntKey].aKey[nCntParts].fPosY, &KeyInfo[nCntKey].aKey[nCntParts].fPosZ);
									continue;
								}

								if (strstr(aStr, LOAD_ROT))
								{// ROTを読み込んだ
									if ((pStart = strchr(aStr, '=')) == NULL)
									{
										continue;
									}

									(void)sscanf(pStart + 1, "%f %f %f", &KeyInfo[nCntKey].aKey[nCntParts].fRotX, &KeyInfo[nCntKey].aKey[nCntParts].fRotY, &KeyInfo[nCntKey].aKey[nCntParts].fRotZ);
									continue;
								}

								if (strcmp(aStrCpy, LOAD_ENDKEY) == 0)
								{// END_KEYを読み込んだ
									nCntParts++;
									break;
								}
							}
						}

						if (strcmp(aStrCpy, LOAD_ENDKEYSET) == 0)
						{// END_KEYSET
							nCntKey++;
							nCntParts = 0;
							break;
						}
					}
				}

				if (strcmp(aStrCpy, LOAD_ENDMOTIONINFO) == 0)
				{// END_MOTIONSETを読み込んだ
					LoadMotion(bLoop, nNumKey, &KeyInfo[0], nCntMotion);
					nCntMotion++;

					// 各種変数初期化
					memset(&KeyInfo, NULL, sizeof(CMotion::KEY_INFO));
					bLoop = false;
					nNumKey = 0;
					nCntKey = 0;
					break;
				}
			}
		}

		if (strcmp(aStrCpy, LOAD_END) == 0)
		{// END_SCRIPTを読み込んだ
			// 読み込み終了
			fclose(pMotionFile);
			break;
		}
	}
	return S_OK;
}

//=============================================================================
//	モーション読み込み処理
void CTarget::LoadMotion(bool bLoop, int nNumKey, CMotion::KEY_INFO* pKeyInfo, int nMotion)
{
	if (nMotion < MOTIONTYPE_MAX)
	{
		m_aMotionInfo[nMotion].bLoop = bLoop;
		m_aMotionInfo[nMotion].nNumKey = nNumKey;

		for (int nCntKey = 0; nCntKey < m_aMotionInfo[nMotion].nNumKey; nCntKey++)
		{
			m_aMotionInfo[nMotion].aKeyInfo[nCntKey] = pKeyInfo[nCntKey];
		}
	}
}

//=============================================================================
//有効文字抜き出し処理
void CTarget::LoadEnableString(char* aStrCpy, char* pStart)
{
	while (true)
	{
		if (*pStart == '\n')
		{
			pStart++;
			continue;
		}
		else if (*pStart == '\t')
		{
			pStart++;
			continue;
		}
		else if (*pStart == 0x32)
		{
			pStart++;
			continue;
		}
		else if (*pStart == '#' || *pStart == '\0')
		{
			break;
		}
		else
		{
			strncat(aStrCpy, pStart, 1);
			pStart++;
		}
	}
}
