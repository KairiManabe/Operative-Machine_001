//=============================================================================
// 
// カメラ[camera.cpp]
// Author : 眞鍋快陸
// 
//=============================================================================

//インクルードファイル---------------------------------------------------------
#include "camera.h"

#include "manager.h"
#include "renderer.h"
#include "debugproc.h"
#include "input.h"

#include "scene.h"
#include "title.h"
#include "tutorial.h"
#include "game.h"
#include "clear.h"
#include "fail.h"
#include "result.h"

#include "player.h"
#include "objectX.h"

//マクロ定義 ------------------------------------------------------------------
#define CAMERA_HUMAN_DIST    (CAMERA_ANGLE_PZ)	//人型時の距離
#define CAMERA_HUMAN_AT_Y    (70.0f)			//人型時の注視点高さ

#define CAMERA_SPIDER_DIST   (100.0f)          //クモ型時の距離
#define CAMERA_SPIDER_AT_Y   (15.0f)           //クモ型時の注視点高さ

#define CAMERA_CANNON_DIST   (80.0f)			//銃型時の距離
#define CAMERA_CANNON_AT_Y   (30.0f)           //銃型時の注視点高さ
#define CAMERA_CANNON_SHOULDER_OFFSET (32.0f)  //銃型時にカメラを右側へずらす距離
#define CAMERA_CANNON_AIM_DISTANCE    (200.0f) //銃型時にプレイヤー前方へ置く注視点の距離

//人型とクモ型で、それぞれ独立して上下視点の高さ範囲を調整する。
#define CAMERA_HUMAN_VERTICAL_MIN (-70.0f)
#define CAMERA_HUMAN_VERTICAL_MAX (100.0f)
#define CAMERA_SPIDER_VERTICAL_MIN (-20.0f)
#define CAMERA_SPIDER_VERTICAL_MAX (50.0f)

//銃型は-の方が上を向く
#define CAMERA_CANNON_VERTICAL_MAX (-25.0f)
#define CAMERA_CANNON_VERTICAL_MIN (20.0f)
#define CAMERA_CANNON_MOVESPEED		(0.2f)		//銃形態時のカメラ速度

//=============================================================================
//コンストラクタ
CCamera::CCamera()
{
	m_posV = D3DXVECTOR3(-CAMERA_ANGLE_PZ, CAMERA_ANGLE_PY, 0.0f);
	m_posR = D3DXVECTOR3(0.0f, 80.0f, 0.0f);
	m_posU = D3DXVECTOR3(0.0f, 1.0f, 0.0f);
	m_angle = D3DXVECTOR3(CAMERA_ANGLE_PZ, CAMERA_ANGLE_PY, CAMERA_ANGLE_PZ);
	m_posVDest = D3DXVECTOR3(0.0f, CAMERA_ANGLE_PY, -CAMERA_ANGLE_PZ);
	m_posRDest = D3DXVECTOR3(0.0f, 70.0f, 0.0f);
	m_rot = D3DXVECTOR3(0.0f, 0.0f, 0.0f);
	m_counter = STAND_BY;
	m_fastKeyPress = 0;
	m_cannonVertOffset = -7.0f; //銃形態の上下視点を初期位置にする
}

//=============================================================================
//デストラクタ
CCamera::~CCamera()
{

}

//=============================================================================
//初期化
void CCamera::Init(void)
{
}

//=============================================================================
//終了
void CCamera::Uninit(void)
{

}

//=============================================================================
//更新
void CCamera::Update(void)
{
	UPDATE_CONTEXT context;

	//デバッグ表示先を取得する。
	context.pDebug = CManager::GetDebugproc();

	//キーボード入力を取得する。
	context.pInputKey = CManager::GetInputKeyboard();

	//ゲームパッド入力を取得する。
	context.pInputJoypad = CManager::GetInputJoypad();

	//現在のシーンを取得する。
	context.pScene = CManager::GetScene();

	context.pPlayer = NULL;
	context.posPlayer = D3DXVECTOR3(0.0f, 0.0f, 0.0f);
	context.rotPlayer = D3DXVECTOR3(0.0f, 0.0f, 0.0f);
	context.targetDist = CAMERA_HUMAN_DIST;
	context.targetAtY = CAMERA_HUMAN_AT_Y;
	context.verticalOffsetMin = CAMERA_HUMAN_VERTICAL_MIN;
	context.verticalOffsetMax = CAMERA_HUMAN_VERTICAL_MAX;
	context.heightOffset = 30.0f;
	context.bIsClimbing = false;
	context.bIsCannonMode = false;

	//シーン内のプレイヤーと形態別カメラ設定
	SetMode(context);

	//形態に合わせてカメラ距離と注視点の高さを補間
	UpdateModeCamera(context);

	//上下入力を反映し、視点と注視点の目標位置を計算
	UpdateInput(context);

	//カメラのリセット入力を処理
	ResetInput(context);

	//右スティックで上下視点と水平旋回を操作
	UpdateStickInput(context);

	//人型・クモ型の上下視点を各上限下限に収める
	ClampVert(context);

	//キーボードの左右入力で水平旋回する。
	UpdateKeyboardYaw(context);

	//視点と注視点を目標位置へなめらかに移動
	CameraPositions();

	//壁との衝突を調べ、視線を遮る壁モデルを透過対象にする
	WallRayCamera(context.posPlayer);

	//カメラ座標と向きをデバッグ表示する
	PrintCameraDebug(context);
}

//=============================================================================
//シーンに応じたプレイヤーと、形態ごとのカメラ設定を取得する。
void CCamera::SetMode(UPDATE_CONTEXT& context)
{
	if (context.pScene != NULL)
	{
		if (context.pScene->GetMode() == CScene::MODE_GAME)
		{//ゲームシーンの時
			context.pPlayer = CGame::GetPlayer();
		}
		else if (context.pScene->GetMode() == CScene::MODE_TITLE)
		{//タイトルシーンの時
			context.pPlayer = CTitle::GetPlayer();
		}
		else if (context.pScene->GetMode() == CScene::MODE_TUTORIAL)
		{//チュートリアルシーンの時
			context.pPlayer = CTutorial::GetPlayer();
		}
		else if (context.pScene->GetMode() == CScene::MODE_CLEAR)
		{//クリアシーンの時
			context.pPlayer = CClear::GetPlayer();
		}
		else if (context.pScene->GetMode() == CScene::MODE_FAIL)
		{//ゲームオーバーシーンの時
			context.pPlayer = CFail::GetPlayer();
		}
		else if (context.pScene->GetMode() == CScene::MODE_RESULT)
		{//リザルトシーンの時
			context.pPlayer = NULL;
		}
	}

	if (context.pPlayer == NULL)
	{
		return;
	}

	//プレイヤーの各種取得
	context.posPlayer = context.pPlayer->GetPosition();
	context.rotPlayer = context.pPlayer->GetRotation();
	context.bIsCannonMode = (context.pPlayer->GetMode() == CPlayer::MODE_CANNON);
	context.bIsClimbing = context.pPlayer->IsClimbingWall();

	switch (context.pPlayer->GetMode())
	{//プレイヤーのモードによってカメラの設定
	case CPlayer::MODE_HUMAN:
		context.targetDist = CAMERA_HUMAN_DIST;
		context.targetAtY = CAMERA_HUMAN_AT_Y;
		break;

	case CPlayer::MODE_SPIDER:
		context.targetDist = CAMERA_SPIDER_DIST;
		context.targetAtY = CAMERA_SPIDER_AT_Y;
		context.verticalOffsetMin = CAMERA_SPIDER_VERTICAL_MIN;
		context.verticalOffsetMax = CAMERA_SPIDER_VERTICAL_MAX;
		break;

	case CPlayer::MODE_CANNON:
		context.targetDist = CAMERA_CANNON_DIST;
		context.targetAtY = CAMERA_CANNON_AT_Y;
		break;
	}

	//モードによってオフセットを設定
	context.heightOffset = (context.pPlayer->GetMode() == CPlayer::MODE_SPIDER ||
		context.pPlayer->GetMode() == CPlayer::MODE_CANNON) ? 10.0f : 30.0f;
}

//=============================================================================
//形態が切り替わったとき、カメラ距離と注視点高さをなめらかに合わせる。
void CCamera::UpdateModeCamera(UPDATE_CONTEXT& context)
{
	m_angle.z += (context.targetDist - m_angle.z) * 0.1f;
	m_angle.y += (context.targetAtY - m_angle.y) * 0.1f;
}

//=============================================================================
//上下入力を処理し、形態ごとのカメラ位置と注視点を決める。
void CCamera::UpdateInput(UPDATE_CONTEXT& context)
{
	//キーボード操作-------------------------
	// キーボードの上下入力は、銃形態ではプレイヤー中心のカメラ軌道角に使う。
	if (context.pInputKey->GetPress(DIK_UP) == true)
	{
		if (context.bIsCannonMode)
		{
			m_cannonVertOffset -= CAMERA_CANNON_MOVESPEED;
			if (m_cannonVertOffset < CAMERA_CANNON_VERTICAL_MAX)
			{
				m_cannonVertOffset = CAMERA_CANNON_VERTICAL_MAX;
			}
		}
		else
		{
			m_rot.x -= 2.0f;
		}
	}
	if (context.pInputKey->GetPress(DIK_DOWN) == true)
	{
		if (context.bIsCannonMode)
		{
			m_cannonVertOffset += CAMERA_CANNON_MOVESPEED;
			if (m_cannonVertOffset > CAMERA_CANNON_VERTICAL_MIN)
			{
				m_cannonVertOffset = CAMERA_CANNON_VERTICAL_MIN;
			}
		}
		else
		{
			m_rot.x += 2.0f; 
		}
	}

	//銃形態だけ視点をプレイヤー中心の球面上で動かし、他形態は今までと同じの座標計算を使う
	if (context.bIsCannonMode)
	{
		const float pitch = D3DXToRadian(m_cannonVertOffset);
		const float horizontalDist = m_angle.z * cosf(pitch);

		//TPS用視点になるよう、注視点をプレイヤー前方へ置く
		m_posRDest.x = context.posPlayer.x + sinf(m_rot.y) * CAMERA_CANNON_AIM_DISTANCE;
		m_posRDest.y = context.posPlayer.y + CAMERA_CANNON_AT_Y - tanf(pitch) * CAMERA_CANNON_AIM_DISTANCE;
		m_posRDest.z = context.posPlayer.z + cosf(m_rot.y) * CAMERA_CANNON_AIM_DISTANCE;

		//カメラを後方かつ肩側へ配置し、プレイヤーが画面左寄りに見える構図にする
		m_posVDest.x = context.posPlayer.x - sinf(m_rot.y) * horizontalDist + cosf(m_rot.y) * CAMERA_CANNON_SHOULDER_OFFSET;
		m_posVDest.y = context.posPlayer.y + CAMERA_CANNON_AT_Y + sinf(pitch) * m_angle.z;
		m_posVDest.z = context.posPlayer.z - cosf(m_rot.y) * horizontalDist - sinf(m_rot.y) * CAMERA_CANNON_SHOULDER_OFFSET;
	}
	else
	{
		//通常形態のカメラ旋回は、補間中の注視点ではなくプレイヤー座標を中心にする。
		//元の座標計算構造のまま、m_rot.x を高さ(Y)のオフセットとして直接反映
		m_posVDest.x = context.posPlayer.x - sinf(m_rot.y) * m_angle.z;
		m_posVDest.z = context.posPlayer.z - cosf(m_rot.y) * m_angle.z;
		m_posVDest.y = context.posPlayer.y + m_angle.y + context.heightOffset + m_rot.x; //m_rot.xを加算

		m_posRDest.x = context.posPlayer.x;
		m_posRDest.z = context.posPlayer.z;
		m_posRDest.y = context.posPlayer.y + (context.bIsClimbing ? 10.0f : m_angle.y);
	}
}

//=============================================================================
//BACKSPACEによるカメラ位置・向きのリセットを処理する。
void CCamera::ResetInput(UPDATE_CONTEXT& context)
{
	//キー入力操作-------------------------------------------------------------
	if (context.pInputKey->GetTrigger(DIK_BACKSPACE) == true)
	{
		m_posV = D3DXVECTOR3(-m_angle.z, m_angle.y, 0.0f);
		m_posR = D3DXVECTOR3(0.0f, 80.0f, 0.0f);
		m_posU = D3DXVECTOR3(0.0f, 1.0f, 0.0f);
		m_posVDest = D3DXVECTOR3(0.0f, m_angle.y, -m_angle.z);
		m_posRDest = D3DXVECTOR3(0.0f, 70.0f, 0.0f);
		m_rot = D3DXVECTOR3(0.0f, 0.0f, 0.0f);

		m_counter = STAND_BY;
		m_fastKeyPress = 0;
		m_cannonVertOffset = 0.0f; // 銃形態の上下視点を初期位置にする

		//プレイヤーの後ろから見る向きにする
		m_rot.y = context.pPlayer->GetRotation().y - D3DX_PI;
	}

	//視点をプレイヤーの向きにリセット
	if (context.pInputKey->GetPress(DIK_T) == true)
	{
		m_rot.y = context.rotPlayer.y - D3DX_PI;
		m_rot.x = 0.0f; // 上下オフセットもリセット
	}
}

//=============================================================================
//右スティック入力による上下視点と水平旋回を処理する。
void CCamera::UpdateStickInput(UPDATE_CONTEXT& context)
{
	int RValueH, RValueV;

	//アナログスティック右の処理-----------------------------------------------
	if (context.pInputJoypad->GetStickRight(&RValueH, &RValueV))
	{
		float rotSpeed = 0.0f;
		if (RValueH >= 20000.0f)
		{
			rotSpeed = 0.03f;
		}
		else if (RValueH >= 10000.0f)
		{
			rotSpeed = 0.015f;
		}
		else if (RValueH <= -20000.0f)
		{
			rotSpeed = -0.03f;
		}
		else if (RValueH <= -10000.0f)
		{
			rotSpeed = -0.015f;
		}

		//右スティックで上下始点操作-------------
		if (RValueV >= 5000.0f)
		{
			if (context.bIsCannonMode)
			{
				//右スティックでも銃形態の軌道角だけを動かす。
				m_cannonVertOffset -= CAMERA_CANNON_MOVESPEED;
				if (m_cannonVertOffset < CAMERA_CANNON_VERTICAL_MAX) m_cannonVertOffset = CAMERA_CANNON_VERTICAL_MAX;
			}
			else
			{
				m_rot.x -= 3.0f;
				if (m_rot.x < -70.0f) m_rot.x = -70.0f; // 上限制限
			}
		}
		else if (RValueV <= -5000.0f)
		{
			if (context.bIsCannonMode)
			{
				//右スティックでも銃形態の軌道角だけを動かす。
				m_cannonVertOffset += CAMERA_CANNON_MOVESPEED;
				if (m_cannonVertOffset > CAMERA_CANNON_VERTICAL_MIN) m_cannonVertOffset = CAMERA_CANNON_VERTICAL_MIN;
			}
			else
			{
				m_rot.x += 3.0f;
				if (m_rot.x > 100.0f) m_rot.x = 100.0f; // 下限制限
			}
		}

		if (rotSpeed != 0.0f)
		{
			m_rot.y += rotSpeed;

			//角度の正規化 (-PI ~ PI)
			if (m_rot.y <= -D3DX_PI)
			{
				m_rot.y += D3DX_PI * 2.0f;
			}
			else if (m_rot.y >= D3DX_PI)
			{
				m_rot.y -= D3DX_PI * 2.0f;
			}

			//銃形態は専用のTPS用座標を使うため、通常形態の視点座標を直接更新しない。
			if (context.bIsCannonMode == false)
			{
				float offsetDist = (context.pInputKey->GetPress(DIK_W) || context.pInputKey->GetPress(DIK_A) ||
				context.pInputKey->GetPress(DIK_S) || context.pInputKey->GetPress(DIK_D)) ? 20.0f : 0.0f;

				m_posV.x = m_posR.x + sinf(m_rot.y + D3DX_PI) * (m_angle.z + offsetDist);
				m_posV.z = m_posR.z + cosf(m_rot.y + D3DX_PI) * (m_angle.z + offsetDist);
			}
		}
	}
}

//=============================================================================
//人型・クモ型の上下視点を、それぞれの上限下限に収める。
void CCamera::ClampVert(const UPDATE_CONTEXT& context)
{
	if (context.pPlayer != NULL && (context.pPlayer->GetMode() == CPlayer::MODE_HUMAN ||context.pPlayer->GetMode() == CPlayer::MODE_SPIDER))
	{
		if (m_rot.x < context.verticalOffsetMin)
		{
			m_rot.x = context.verticalOffsetMin;
		}
		if (m_rot.x > context.verticalOffsetMax)
		{
			m_rot.x = context.verticalOffsetMax;
		}
	}
}

//=============================================================================
//キーボードの左右入力による水平旋回を処理する。
void CCamera::UpdateKeyboardYaw(const UPDATE_CONTEXT& context)
{
	//キーボード操作回転-------------------------------------------------------
	if (context.pInputKey->GetPress(DIK_RIGHT) == true || context.pInputKey->GetPress(DIK_RSHIFT) == true)
	{
		if (CPlayer::GetMode() != CPlayer::MODE_CANNON)
		{
			m_rot.y += 0.03f;
		}
		else
		{
			m_rot.y += 0.015f;
		}

		if (m_rot.y >= D3DX_PI)
		{
			m_rot.y -= D3DX_PI * 2.0f;
		}

		//銃形態は専用のTPS用座標を使うため、通常形態の視点座標を直接更新しない。
		if (context.bIsCannonMode == false)
		{
			float offsetDist = (context.pInputKey->GetPress(DIK_W) || context.pInputKey->GetPress(DIK_A) ||
			context.pInputKey->GetPress(DIK_S) || context.pInputKey->GetPress(DIK_D)) ? 20.0f : 0.0f;

			m_posV.x = m_posR.x + sinf(m_rot.y + D3DX_PI) * (m_angle.z + offsetDist);
			m_posV.z = m_posR.z + cosf(m_rot.y + D3DX_PI) * (m_angle.z + offsetDist);
		}
	}

	if (context.pInputKey->GetPress(DIK_LEFT) == true || context.pInputKey->GetPress(DIK_LSHIFT) == true)
	{
		if (CPlayer::GetMode() != CPlayer::MODE_CANNON)
		{
			m_rot.y -= 0.03f;
		}
		else
		{
			m_rot.y -= 0.015f;
		}

		if (m_rot.y <= -D3DX_PI)
		{
			m_rot.y += D3DX_PI * 2.0f;
		}

		//銃形態は専用のTPS用座標を使うため、通常形態の視点座標を直接更新しない。
		if (context.bIsCannonMode == false)
		{
			float offsetDist = (context.pInputKey->GetPress(DIK_W) || context.pInputKey->GetPress(DIK_A) ||
			context.pInputKey->GetPress(DIK_S) || context.pInputKey->GetPress(DIK_D)) ? 20.0f : 0.0f;

			m_posV.x = m_posR.x + sinf(m_rot.y + D3DX_PI) * (m_angle.z + offsetDist);
			m_posV.z = m_posR.z + cosf(m_rot.y + D3DX_PI) * (m_angle.z + offsetDist);
		}
	}
}

//=============================================================================
//注視点と視点を目標位置へなめらかに移動させる。
void CCamera::CameraPositions(void)
{
	//注視点および視点の移動
	m_posR.x += (m_posRDest.x - m_posR.x) * 0.3f;
	m_posR.y += (m_posRDest.y - m_posR.y) * 0.3f;
	m_posR.z += (m_posRDest.z - m_posR.z) * 0.3f;

	m_posV.x += (m_posVDest.x - m_posV.x) * 0.3f;
	m_posV.y += (m_posVDest.y - m_posV.y) * 0.3f;
	m_posV.z += (m_posVDest.z - m_posV.z) * 0.3f;
}

//=============================================================================
//壁とのレイ判定を行い、カメラとプレイヤーの間にある壁を透過させる。
static bool CheckRayToObjectXBounds(CObjectX* pObjX, const D3DXVECTOR3& rayStart, const D3DXVECTOR3& rayEnd)
{
	if (pObjX == NULL)
	{
		return false;
	}

	D3DXMATRIX rotation, translation, world, inverseWorld;
	const D3DXVECTOR3 wallRot = pObjX->GetRotation();
	const D3DXVECTOR3 wallPos = pObjX->GetPosition();
	D3DXMatrixRotationYawPitchRoll(&rotation, wallRot.y, wallRot.x, wallRot.z);
	D3DXMatrixTranslation(&translation, wallPos.x, wallPos.y, wallPos.z);
	D3DXMatrixMultiply(&world, &rotation, &translation);
	if (D3DXMatrixInverse(&inverseWorld, NULL, &world) == NULL)
	{
		return false;
	}

	D3DXVECTOR3 localStart, localEnd;
	D3DXVec3TransformCoord(&localStart, &rayStart, &inverseWorld);
	D3DXVec3TransformCoord(&localEnd, &rayEnd, &inverseWorld);
	const D3DXVECTOR3 localDirection = localEnd - localStart;
	const D3DXVECTOR3 minimum = pObjX->GetMinBounds();
	const D3DXVECTOR3 maximum = pObjX->GetMaxBounds();
	const float start[3] = { localStart.x, localStart.y, localStart.z };
	const float direction[3] = { localDirection.x, localDirection.y, localDirection.z };
	const float minBounds[3] = { minimum.x, minimum.y, minimum.z };
	const float maxBounds[3] = { maximum.x, maximum.y, maximum.z };
	float enter = 0.0f;
	float leave = 1.0f;

	for (int axis = 0; axis < 3; ++axis)
	{
		if (fabsf(direction[axis]) < 0.0001f)
		{
			if (start[axis] < minBounds[axis] || start[axis] > maxBounds[axis])
			{
				return false;
			}
			continue;
		}

		float first = (minBounds[axis] - start[axis]) / direction[axis];
		float second = (maxBounds[axis] - start[axis]) / direction[axis];
		if (first > second)
		{
			const float swap = first;
			first = second;
			second = swap;
		}
		if (first > enter) enter = first;
		if (second < leave) leave = second;
		if (enter > leave)
		{
			return false;
		}
	}
	return true;
}

void CCamera::WallRayCamera(const D3DXVECTOR3& posPlayer)
{
	//壁判定・遮蔽物回避(レイキャスト)
	//カメラを押し出さず、カメラとプレイヤーの間にある壁を透過対象にする。
	//前方の注視点ではなく、実際のプレイヤー位置からカメラまでを判定する。
	D3DXVECTOR3 rayStart = posPlayer;
	//プレイヤーの高さに合わせて、足元ではなく胴体付近からレイを開始する。
	rayStart.y += m_angle.y;
	//始点から現在のカメラ位置までの区間だけを、遮蔽判定の対象にする。
	D3DXVECTOR3 rayDir = m_posV - rayStart;
	float fullDist = D3DXVec3Length(&rayDir); //D3DXVec3Length→ベクトルの長さ

	if (fullDist > 0.0001f)
	{
		//壁モデルを順番に調べ、各壁の透過状態をこのフレームの結果で更新する。

		for (int nPriority = 0; nPriority < PRIORITY_MAX; nPriority++)
		{
			for (CObject* pObj = CObject::GetTop(nPriority); pObj != NULL; pObj = pObj->GetNext())
			{
				//ダウンキャスト
				CObjectX* pObjX = dynamic_cast<CObjectX*>(pObj);

				if (pObjX != NULL && pObjX->GetType() == CObjectX::TYPE_WALL)
				{
					//毎フレーム判定を初期化し、視線を遮る壁だけを透過対象にする。
					pObjX->SetCameraTransparent(false);

					//壁が描画に使う共有メッシュとワールド行列を取得して、実モデルにレイを当てる。
					LPD3DXMESH pMesh = pObjX->GetMesh();
					D3DXMATRIX mtxWorld = pObjX->GetWorldMatrix();

					float hitDist = 0.0f; //交点までの距離を受け取る
					if (CheckRayToCamera(pMesh, mtxWorld, rayStart, m_posV, &hitDist) ||
					CheckRayToObjectXBounds(pObjX, rayStart, m_posV))
					{//レイを使った判定
						pObjX->SetCameraTransparent(true);
					}
				}
			}
		}
	}
	int nWallAll = 0;			//壁の総数
	int nWallUpper = 0;			//2階の壁(Y>=300)の数
	int nFlagAll = 0;			//透過した壁の数
	int nFlagUpper = 0;			//透過した2階の壁の数
	int nMeshHitUpper = 0;		//2階の壁でメッシュ判定が当たった数
	int nBoundsHitUpper = 0;	//2階の壁で範囲判定が当たった数

	for (int nPriority = 0; nPriority < PRIORITY_MAX; nPriority++)
	{
		for (CObject* pObj = CObject::GetTop(nPriority); pObj != NULL; pObj = pObj->GetNext())
		{
			CObjectX* pObjX = dynamic_cast<CObjectX*>(pObj);
			if (pObjX == NULL || pObjX->GetType() != CObjectX::TYPE_WALL)
			{
				continue;
			}

			const bool bUpper = (pObjX->GetPosition().y >= 300.0f);
			nWallAll++;
			if (bUpper)
			{
				nWallUpper++;
			}

			float hitDist = 0.0f;
			const bool bMesh = CheckRayToCamera(pObjX->GetMesh(), pObjX->GetWorldMatrix(), rayStart, m_posV, &hitDist);
			const bool bBounds = CheckRayToObjectXBounds(pObjX, rayStart, m_posV);

			if (bMesh || bBounds)
			{
				nFlagAll++;
				if (bUpper)
				{
					nFlagUpper++;
				}
			}
			if (bUpper && bMesh)
			{
				nMeshHitUpper++;
			}
			if (bUpper && bBounds)
			{
				nBoundsHitUpper++;
			}
		}
}

	CManager::GetDebugproc()->PrintDebugProc(
		"\n[壁透過] 壁 %d枚(2階 %d枚) / 透過 %d枚(2階 %d枚)\n[壁透過] 2階壁のレイ命中 メッシュ%d 範囲%d\n[壁透過] レイ開始Y %.1f / カメラY %.1f / プレイヤーY %.1f\n",
		nWallAll, nWallUpper, nFlagAll, nFlagUpper, nMeshHitUpper, nBoundsHitUpper,
		rayStart.y, m_posV.y, posPlayer.y);
	//従来のカメラ押し出し処理は、壁モデルの透過に置き換えたため無効化して残す。
#if 0
	if (bHitAny == true)
	{
		//壁とカメラの間のマージンを小さくして、極端に近づきすぎるのを防止
		float margin = 5.0f;
		float adjustedDist = max(20.0f, closestHitDist - margin); //最低距離を20.0fに保持
		m_posV = m_posR + rayDir * adjustedDist;
	}
#endif
}
//=============================================================================
//デバッグ用にカメラ座標と視点角を出力する。
void CCamera::PrintCameraDebug(const UPDATE_CONTEXT& context)
{
	if (context.pDebug != NULL)
	{
		context.pDebug->PrintDebugProc("\n********カメラの表示********\n");
		context.pDebug->PrintDebugProc("視点の座標[X:%.2f | Y:%.2f | Z:%.2f]\n", m_posV.x, m_posV.y, m_posV.z);
		context.pDebug->PrintDebugProc("視点の向き[X:%.2f | Y:%.2f | Z:%.2f]\n", m_rot.x, m_rot.y, m_rot.z);
		context.pDebug->PrintDebugProc("注視点の座標[X:%.2f | Y:%.2f | Z:%.2f]\n", m_posR.x, m_posR.y, m_posR.z);
		context.pDebug->PrintDebugProc("銃形態時のvec : %.2f\n", m_cannonVertOffset);
	}
}

//=============================================================================
//カメラの設定
void CCamera::SetCamera(void)
{
	//レンダラーの取得
	CRenderer* pRenderer = CManager::GetRenderer();
	
	//デバイスの取得
	LPDIRECT3DDEVICE9 pDevice = pRenderer->GetDevice();

	D3DXMATRIX mtxRot, mtxTrans;		//計算用マトリックス

	//ワールドマトリックスの初期化
	D3DXMatrixIdentity(&m_mtxWorld);

	//向きを反映
	D3DXMatrixRotationYawPitchRoll(&mtxRot,
		m_rot.y, m_rot.x, m_rot.z);

	D3DXMatrixMultiply(&m_mtxWorld, &m_mtxWorld, &mtxRot);

	//位置を反映
	D3DXMatrixTranslation(&mtxTrans,
		m_posV.x, m_posV.y, m_posV.z);

	D3DXMatrixMultiply(&m_mtxWorld, &m_mtxWorld, &mtxTrans);

	//ワールドマトリックスの設定
	pDevice->SetTransform(D3DTS_WORLD, &m_mtxWorld);

	//プロジェクションマトリックスの初期化
	D3DXMatrixIdentity(&m_mtxProjection);

	//プロジェクションマトリックスを作成
	D3DXMatrixPerspectiveFovLH(&m_mtxProjection,
		D3DXToRadian(60.0f),		//視野角
		(float)SCREEN_WIDTH / (float)SCREEN_HEIGHT,
		10.0f,			//Z値の最小値
		20000.0f);		//Z値の最大値

	//プロジェクションマトリックスの設定
	pDevice->SetTransform(D3DTS_PROJECTION, &m_mtxProjection);

	//ビューマトリックスの初期化
	D3DXMatrixIdentity(&m_mtxView);

	//ビューマトリックスの作成
	D3DXMatrixLookAtLH(&m_mtxView,
		&m_posV,
		&m_posR,
		&m_posU);

	//ビューマトリックスの設定
	pDevice->SetTransform(D3DTS_VIEW, &m_mtxView);
}

//=============================================================================
//全設定(初期化)
D3DXVECTOR3 CCamera::GetRayDirection(float screenX, float screenY)
{
    D3DXMATRIX view, projection, world;
    D3DXVECTOR3 nearPoint(screenX, screenY, 0.0f);
    D3DXVECTOR3 farPoint(screenX, screenY, 1.0f);
    D3DVIEWPORT9 viewport = { 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, 0.0f, 1.0f };

    D3DXMatrixLookAtLH(&view, &m_posV, &m_posR, &m_posU);
    D3DXMatrixPerspectiveFovLH(&projection, D3DXToRadian(60.0f),
        (float)SCREEN_WIDTH / (float)SCREEN_HEIGHT, 10.0f, 5000.0f);

    D3DXMatrixIdentity(&world);
    D3DXVec3Unproject(&nearPoint, &nearPoint, &viewport, &projection, &view, &world);
    D3DXVec3Unproject(&farPoint, &farPoint, &viewport, &projection, &view, &world);

    D3DXVECTOR3 direction = farPoint - nearPoint;
    if (D3DXVec3LengthSq(&direction) > 0.0001f)
    {
        D3DXVec3Normalize(&direction, &direction);
    }
    return direction;
}

//=============================================================================
//カメラ値設定(初期位置に戻したいとき)
void CCamera::SetAll(D3DXVECTOR3 posV, D3DXVECTOR3 posR, D3DXVECTOR3 posU, D3DXVECTOR3 rot)
{
	m_posV = posV;
	m_posR = posR;
	m_posU = posU;
	m_rot = rot;
}

//=============================================================================
//レイのカメラとメッシュの判定
bool CCamera::CheckRayToCamera(LPD3DXMESH pMesh, const D3DXMATRIX& mtxWorld, 
	const D3DXVECTOR3& rayStart, const D3DXVECTOR3& rayEnd, float* pOutHitDist)
{
	if (pMesh == NULL)
	{
		return false;
	}

	//逆行列を算出(レイをメッシュのローカル座標系に変換)
	D3DXMATRIX mtxInvWorld;
	D3DXMatrixInverse(&mtxInvWorld, NULL, &mtxWorld);

	//レイの始点と終点localStartに変換する
	D3DXVECTOR3 localStart, localEnd;
	D3DXVec3TransformCoord(&localStart, &rayStart, &mtxInvWorld);
	D3DXVec3TransformCoord(&localEnd, &rayEnd, &mtxInvWorld);

	//方向ベクトルと距離を計算
	D3DXVECTOR3 localDir = localEnd - localStart;
	float maxDist = D3DXVec3Length(&localDir);
	if (maxDist < 0.0001f) return false;

	D3DXVec3Normalize(&localDir, &localDir);

	//交差判定用変数
	BOOL hit = FALSE;
	DWORD faceIndex = 0;
	FLOAT U = 0.0f, V = 0.0f, distance = 0.0f;

	//D3DXIntersectでメッシュとレイの当たり判定
	HRESULT hr = D3DXIntersect(
		pMesh,
		&localStart,
		&localDir,
		&hit,
		&faceIndex,
		&U,
		&V,
		&distance,
		NULL,
		NULL);

	if (SUCCEEDED(hr) && hit)
	{//正常に通っていたら
		//遮蔽物がレイの終点(カメラ位置)より手前にある場合
		if (distance < maxDist)
		{
			if (pOutHitDist)
			{
				*pOutHitDist = distance;
			}
			return true;
		}
	}

	return false;
}
