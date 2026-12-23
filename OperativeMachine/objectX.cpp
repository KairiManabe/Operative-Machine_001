//=============================================================================
//
// Xオブジェクト[objectX.h]
// 
// Author : 眞鍋快陸
// 
//=============================================================================

//インクルードファイル---------------------------------------------------------
#include "objectX.h"

#include "manager.h"
#include "renderer.h"
#include "ModelManager.h"
#include "debugproc.h"
#include "input.h"
#include "texture.h"
#include "color.h"
#include "sound.h"

#include "scene.h"
#include "title.h"
#include "tutorial.h"
#include "game.h"

#include "fade.h"
#include "player.h"
#include "number.h"
#include "camera.h"
#include "particle.h"

//マクロ定義-------------------------------------------------------------------
#define COLLISION_MODEL_W		(15.0f)
#define COLLISION_MODEL_H		(10.0f)
#define TRANSPARENCY			(0.25f)
#define FLOOR_STEP_HEIGHT		(20.0f)		//この高さまでの段差は、歩き込みや飛び乗りで上がれる

//静的メンバ変数宣言-----------------------------------------------------------
bool CObjectX::m_bWallClim = false;
int CObjectX::m_wallnum = 0;
static bool HasConnectedWallAbove(CObjectX* pCurrentWall, CPlayer* pPlayer, CScene* pScene, float currentWallTop)
{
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
        wallCount = MAX_WALL;
    }

    if (walls == NULL)
    {
        return false;
    }

    const D3DXVECTOR3 playerPos = pPlayer->GetPosition();
    const float playerRadius = pPlayer->GetCollsionSize();

    for (int i = 0; i < wallCount; ++i)
    {
        CObjectX* pUpperWall = walls[i];
        if (pUpperWall == NULL)
        {
            if (pScene->GetMode() == CScene::MODE_TUTORIAL)
            {
                break;
            }
            continue;
        }
        if (pUpperWall == pCurrentWall || pUpperWall->GetType() != CObjectX::TYPE_WALL)
        {
            continue;
        }

        const D3DXVECTOR3 upperMin = pUpperWall->GetMinBounds();
        const D3DXVECTOR3 upperMax = pUpperWall->GetMaxBounds();
        const D3DXVECTOR3 upperPos = pUpperWall->GetPosition();
        if (fabsf((upperPos.y + upperMin.y) - currentWallTop) > 1.0f)
        {
            continue;
        }

        const float yaw = pUpperWall->GetRotation().y;
        const float cosine = cosf(yaw);
        const float sine = sinf(yaw);
        const float localCenterX = (upperMin.x + upperMax.x) * 0.5f;
        const float localCenterZ = (upperMin.z + upperMax.z) * 0.5f;
        const float centerX = upperPos.x + localCenterX * cosine + localCenterZ * sine;
        const float centerZ = upperPos.z - localCenterX * sine + localCenterZ * cosine;
        const float relativeX = playerPos.x - centerX;
        const float relativeZ = playerPos.z - centerZ;
        const float localX = relativeX * cosine - relativeZ * sine;
        const float localZ = relativeX * sine + relativeZ * cosine;
        const float halfX = (upperMax.x - upperMin.x) * 0.5f;
        const float halfZ = (upperMax.z - upperMin.z) * 0.5f;
        const float closestX = max(-halfX, min(localX, halfX));
        const float closestZ = max(-halfZ, min(localZ, halfZ));
        const float diffX = localX - closestX;
        const float diffZ = localZ - closestZ;

        if (diffX * diffX + diffZ * diffZ <= playerRadius * playerRadius)
        {
            return true;
        }
    }

    return false;
}

//=============================================================================
//コンストラクタ
CObjectX::CObjectX(int nPriority) :CObject(nPriority)
{
	//値をクリア(初期化)
	memset(&m_nIdxTexture[0], 0, sizeof(m_nIdxTexture));
	m_pMesh = NULL;
	m_pBuffMat = NULL;
	m_dwNumMat = NULL;
	D3DXMatrixIdentity(&m_mtxWorld);
	m_vtxMin = D3DXVECTOR3(0.0f, 0.0f, 0.0f);
	m_vtxMax = D3DXVECTOR3(0.0f, 0.0f, 0.0f);
	m_Center = D3DXVECTOR3(0.0f, 0.0f, 0.0f);
	m_pos = D3DXVECTOR3(0.0f, 0.0f, 0.0f);
	m_enemyPos = D3DXVECTOR3(0.0f, 0.0f, 0.0f);
	m_move = D3DXVECTOR3(0.0f, 0.0f, 0.0f);
	m_rot = D3DXVECTOR3(0.0f, 0.0f, 0.0f);
	m_size = D3DXVECTOR3(0.0f, 0.0f, 0.0f);
	m_scale = D3DXVECTOR3(1.0f, 1.0f, 1.0f);
	m_col = D3DCOLOR_RGBA(255, 255, 255, 255);
	m_bCameraTransparent = false; //初期状態では壁を透過しない
	m_pFileName = {};
	m_type = TYPE_WALL;

	m_vItemBasePos = D3DXVECTOR3(0.0f, 0.0f, 0.0f);
	m_fItemAnimTime = 0.0f;
	m_fItemBaseRotY = 0.0f;
}

//=============================================================================
//デストラクタ
CObjectX::~CObjectX()
{
}

//=============================================================================
//モデルの生成
CObjectX* CObjectX::Create(TYPE type, const std::string& fileName, D3DXVECTOR3 pos, D3DXVECTOR3 rot, D3DXVECTOR3 scale)
{
	//プレイヤー
	CObjectX* pObjX = NULL;

	if (pObjX == NULL)
	{
		//弾生成
		pObjX = new CObjectX;

		if (pObjX != NULL)
		{
			//各種代入
			pObjX->m_pos = pos;
			pObjX->m_rot = rot;

			//アイテムのアニメーション初期値
			pObjX->m_vItemBasePos = pos;
			pObjX->m_fItemBaseRotY = rot.y;

			//配置場所によって動き始めるタイミングをずらす
			pObjX->m_fItemAnimTime =
				fmodf(fabsf(pos.x) * 0.017f + fabsf(pos.z) * 0.011f, 3.0f);

			pObjX->m_scale = D3DXVECTOR3(scale.x == 0.0f ? 1.0f : scale.x,
				scale.y == 0.0f ? 1.0f : scale.y,
				scale.z == 0.0f ? 1.0f : scale.z);
			pObjX->m_pFileName = fileName;
			pObjX->m_type = type;

			if (type == TYPE_WALL)
			{
				m_wallnum++;
			}

			pObjX->Init(pObjX->m_pos, pObjX->m_size);
		}
	}
	return pObjX;
}

//=============================================================================
//オブジェクトの初期化
HRESULT CObjectX::Init(D3DXVECTOR3 pos, D3DXVECTOR3 size)
{
	//モデルマネージャーの取得
	CModelManager* pModelManager = CManager::GetModelManager();

	//登録（既にロード済みならキャッシュから即座にインデックスが返る）
	m_nIdxModel = pModelManager->Register(m_pFileName.c_str());

	//読み込んだ共有モデルデータから境界情報等を設定
	CModelManager::MODEL_DATA* pModelData = pModelManager->GetModelData(m_nIdxModel);
	if (pModelData != NULL)
	{
		m_vtxMax = D3DXVECTOR3(pModelData->vtxMax.x * m_scale.x, pModelData->vtxMax.y * m_scale.y, pModelData->vtxMax.z * m_scale.z);
		m_vtxMin = D3DXVECTOR3(pModelData->vtxMin.x * m_scale.x, pModelData->vtxMin.y * m_scale.y, pModelData->vtxMin.z * m_scale.z);
	}

	return S_OK;
}

//=============================================================================
//レイ判定で使う、モデル管理クラス上の共有メッシュを取得する。
LPD3DXMESH CObjectX::GetMesh(void) const
{
	CModelManager* pModelManager = CManager::GetModelManager();
	if (pModelManager == NULL)
	{
		return NULL;
	}

	CModelManager::MODEL_DATA* pModelData = pModelManager->GetModelData(m_nIdxModel);
	return (pModelData != NULL) ? pModelData->pMesh : NULL;
}

//=============================================================================
//オブジェクトの終了
void CObjectX::Uninit(void)
{
	//メッシュの破棄
	if (m_pMesh != NULL)
	{
		m_pMesh->Release();
		m_pMesh = NULL;
	}

	//マテリアルの破棄
	if (m_pBuffMat != NULL)
	{
		m_pBuffMat->Release();
		m_pBuffMat = NULL;
	}

	//破棄
	CObject::Release();
}

//=============================================================================
//オブジェクトの更新
void CObjectX::Update(void)
{
	//キーボード入力の取得
	CInputKeyboard* pInputKeyboard = CManager::GetInputKeyboard();

	//フェードを取得
	CFade* pFade = CManager::GetFade();

	//シーンの取得
	CScene* pScene = CManager::GetScene();

	//カメラの取得
	CCamera* pCamera = CManager::GetCamera();
	
	D3DXVECTOR3 rotCamera = pCamera->GetRotation();

	//アイテムの浮遊・回転アニメーション
	if (m_type == TYPE_ITEM)
	{
		//時間を進める（60FPS想定）
		m_fItemAnimTime += 1.0f / 60.0f;

		//上下にふよふよ浮かせる
		const float hoverHeight = 8.0f;
		const float hoverSpeed = 2.4f;

		m_pos.y = m_vItemBasePos.y +
			sinf(m_fItemAnimTime * hoverSpeed) * hoverHeight;

		//一定時間ごとに1回転させる
		const float spinCycle = 3.0f;
		const float spinDuration = 0.55f;

		float spinTime = fmodf(m_fItemAnimTime, spinCycle);

		if (spinTime < spinDuration)
		{
			//回転開始から終了まで滑らかに加速・減速
			float turn = spinTime / spinDuration;
			turn = turn * turn * (3.0f - 2.0f * turn);

			//初期角度から1周回転
			m_rot.y = m_fItemBaseRotY + turn * 6.2831853f;
		}
		else
		{
			//回転していない間は初期角度を維持
			m_rot.y = m_fItemBaseRotY;
		}
	}

	//オブジェクトの中心座標を計算する
	D3DXVECTOR3 localCenter((m_vtxMax.x + m_vtxMin.x) * 0.5f,0.0f,(m_vtxMax.z + m_vtxMin.z) * 0.5f);
	float centerCos = cosf(m_rot.y);
	float centerSin = sinf(m_rot.y);
	m_Center.x = m_pos.x + localCenter.x * centerCos + localCenter.z * centerSin;
	m_Center.z = m_pos.z - localCenter.x * centerSin + localCenter.z * centerCos;

	if (m_type == TYPE_GOAL && CollisionPlayer() == true && pScene->GetMode() == CScene::MODE_TUTORIAL)
	{//チュートリアルだったらゲームに移行
		pFade->SetFade(CScene::MODE_GAME);
	}

	if (m_type == TYPE_GOAL && CollisionPlayer() == true && pScene->GetMode() == CScene::MODE_GAME)
	{//ゲームだったらクリア
		CGame::RecordClearTime();
		pFade->SetFade(CScene::MODE_CLEAR);
	}
	else if (m_type == TYPE_WALL && CollisionPlayer() == true)
	{
		if (pScene->GetMode() == CScene::MODE_TUTORIAL && CTutorial::GetUI() == false)
		{//UIをオンにする
			CTutorial::SetUI(true);
		}
	}
	else if (m_type == TYPE_ITEM && pScene->GetMode() == CScene::MODE_GAME && CollisionPlayer() == true)
	{
		//データチップ取得時のエフェクト発生位置
		D3DXVECTOR3 effectPos = m_pos;
		effectPos.y += (m_vtxMin.y + m_vtxMax.y) * 0.5f;

		//取得時に中央から光を発生させる
		CEffect::Create(
			CEffect::TEX_CIRCLE,
			effectPos,
			D3DXVECTOR3(0.0f, 1.0f, 0.0f),
			D3DXVECTOR3(30.0f, 30.0f, 0.0f),
			COLOR_CYAN,
			18
		);

		//周囲8方向に光の粒子を飛ばす
		for (int nCntEffect = 0; nCntEffect < 8; ++nCntEffect)
		{
			const float angle = D3DX_PI * 2.0f * nCntEffect / 8.0f;

			const D3DXVECTOR3 effectMove(
				cosf(angle) * 0.8f,
				0.8f + (nCntEffect % 3) * 0.2f,
				sinf(angle) * 0.8f
			);

			CEffect::Create(
				CEffect::TEX_DIAMOND,
				effectPos,
				effectMove,
				D3DXVECTOR3(9.0f, 9.0f, 0.0f),
				COLOR_GREENBATTERY,
				28
			);
		}

		CSound::PlaySound(CSound::SOUND_LABEL_CURSORSE);

		//アイテムの回収数を増やす
		CGame::AddItemCount();

		//アイテム配列から削除する
		CGame::SubItem(this);

		//アイテムを消す
		Uninit();
		return;
	}
	else if (m_type == TYPE_CEILING&& CollisionPlayer() == true)
	{
	}

	//カメラの当たり判定
	//カメラとの遮蔽判定はカメラ側のレイ判定で行い、間にある壁を透過させる。
}

//=============================================================================
//オブジェクトの描画
void CObjectX::Draw(void)
{
	//モデルデータを取得
	CModelManager::MODEL_DATA* pData = CManager::GetModelManager()->GetModelData(m_nIdxModel);

	//レンダラーを取得
	CRenderer* renderer = CManager::GetRenderer();

	//デバイスの取得
	LPDIRECT3DDEVICE9 pDevice = renderer->GetDevice();

	D3DXMATRIX mtxScale, mtxRot, mtxTrans;					//計算用マトリックス

	//ワールドマトリックスの初期化
	D3DXMatrixIdentity(&m_mtxWorld);
	D3DXMatrixScaling(&mtxScale, m_scale.x, m_scale.y, m_scale.z);
	D3DXMatrixMultiply(&m_mtxWorld, &m_mtxWorld, &mtxScale);

	//向きを反映
	D3DXMatrixRotationYawPitchRoll(&mtxRot,
		m_rot.y, m_rot.x, m_rot.z);

	D3DXMatrixMultiply(&m_mtxWorld, &m_mtxWorld, &mtxRot);

	//位置を反映
	D3DXMatrixTranslation(&mtxTrans,
		m_pos.x, m_pos.y, m_pos.z);

	D3DXMatrixMultiply(&m_mtxWorld, &m_mtxWorld, &mtxTrans);

	//ワールドマトリックスの設定
	pDevice->SetTransform(D3DTS_WORLD, &m_mtxWorld);

	//=========================================================================
	//モデル管理クラスを使う場合
	D3DXMATERIAL* pMat = (D3DXMATERIAL*)pData->pBuffMat->GetBufferPointer();

	//透過壁では深度を書き込まず、背後にいるプレイヤーも描画できるようにする。
	DWORD oldZWrite = TRUE;
	DWORD oldAlphaBlend = TRUE;
	DWORD oldSrcBlend = D3DBLEND_SRCALPHA;
	DWORD oldDestBlend = D3DBLEND_INVSRCALPHA;
	DWORD oldColorVertex = TRUE;

	if (m_bCameraTransparent == true)
	{
		pDevice->GetRenderState(D3DRS_ZWRITEENABLE, &oldZWrite);
		pDevice->GetRenderState(D3DRS_ALPHABLENDENABLE, &oldAlphaBlend);
		pDevice->GetRenderState(D3DRS_SRCBLEND, &oldSrcBlend);
		pDevice->GetRenderState(D3DRS_DESTBLEND, &oldDestBlend);
		pDevice->GetRenderState(D3DRS_COLORVERTEX, &oldColorVertex);
		pDevice->SetRenderState(D3DRS_COLORVERTEX, FALSE);
		pDevice->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
		pDevice->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
		pDevice->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
		pDevice->SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
	}

	for (int nCntMat = 0; nCntMat < (int)pData->dwNumMat; nCntMat++)
	{
		D3DMATERIAL9 material = pMat[nCntMat].MatD3D;
		if (m_bCameraTransparent == true)
		{
			material.Diffuse.a = TRANSPARENCY; //アルファ値を下げて壁を半透明にする
		}
		pDevice->SetMaterial(&material);
		pDevice->SetTexture(0, CManager::GetTexture()->GetAddres(pData->nIdxTexture[nCntMat]));
		pData->pMesh->DrawSubset(nCntMat);
	}

	if (m_bCameraTransparent == true)
	{
		pDevice->SetRenderState(D3DRS_ZWRITEENABLE, oldZWrite);
		pDevice->SetRenderState(D3DRS_ALPHABLENDENABLE, oldAlphaBlend);
		pDevice->SetRenderState(D3DRS_SRCBLEND, oldSrcBlend);
		pDevice->SetRenderState(D3DRS_DESTBLEND, oldDestBlend);
		pDevice->SetRenderState(D3DRS_COLORVERTEX, oldColorVertex);
	}
}

#if 0
//=============================================================================
//テクスチャの割り当て
void CObjectX::BindTexture(const LPDIRECT3DTEXTURE9 pTexture)
{
	m_pTexture = pTexture;
}
#endif

//=============================================================================
//ポジション設定
void CObjectX::SetPosition(const D3DXVECTOR3 pos)
{
	//posを代入
	m_pos = pos;
}

//=============================================================================
//足場(TYPE_FLOOR)の天面への着地判定。
//着地したら pPos のYを天面に合わせて true を返す
bool CObjectX::LandOnTop(const D3DXVECTOR3& posOld, D3DXVECTOR3* pPos, float fMoveY, float radius) const
{
	if ((m_type != TYPE_FLOOR && m_type != TYPE_VENT) || pPos == NULL)
	{
		return false;
	}

	//上昇中は着地しない(下から飛び上がった時に、板の上へ引き上げられないようにする)
	if (fMoveY > 0.0f)
	{
		return false;
	}

	//天面の高さ
	const float topY = m_pos.y + m_vtxMax.y;

	//前の位置が天面より上(段差の許容分は下でもよい)で、今の位置が天面以下の時だけ着地
	if (posOld.y < topY - FLOOR_STEP_HEIGHT || pPos->y > topY)
	{
		return false;
	}

	//天面の矩形(オブジェクトのローカル座標)の内側にいるか(プレイヤーの半径ぶん広げる)
	const float relativeX = pPos->x - m_Center.x;
	const float relativeZ = pPos->z - m_Center.z;
	const float localX = relativeX * cosf(m_rot.y) - relativeZ * sinf(m_rot.y);
	const float localZ = relativeX * sinf(m_rot.y) + relativeZ * cosf(m_rot.y);

	const float halfWidthX = (m_vtxMax.x - m_vtxMin.x) * 0.5f + radius;
	const float halfWidthZ = (m_vtxMax.z - m_vtxMin.z) * 0.5f + radius;

	if (fabsf(localX) > halfWidthX || fabsf(localZ) > halfWidthZ)
	{
		return false;
	}

	pPos->y = topY;
	return true;
}

//=============================================================================
//プレイヤーがベント床の上にいるか判定
bool CObjectX::IsPlayerOnVent(const D3DXVECTOR3& pos, float radius) const
{
	if (m_type != TYPE_VENT)
	{
		return false;
	}

	//ベント床の天面
	const float topY = m_pos.y + m_vtxMax.y;

	//プレイヤーの足元がベント床の高さにあるか確認
	if (fabsf(pos.y - topY) > 30.0f)
	{
		return false;
	}

	//モデルの中心座標を計算
	const D3DXVECTOR3 localCenter(
		(m_vtxMax.x + m_vtxMin.x) * 0.5f,
		0.0f,
		(m_vtxMax.z + m_vtxMin.z) * 0.5f);

	const float centerCos = cosf(m_rot.y);
	const float centerSin = sinf(m_rot.y);

	const float centerX =
		m_pos.x + localCenter.x * centerCos + localCenter.z * centerSin;

	const float centerZ =
		m_pos.z - localCenter.x * centerSin + localCenter.z * centerCos;

	//プレイヤーの位置をベント床のローカル座標に変換
	const float relativeX = pos.x - centerX;
	const float relativeZ = pos.z - centerZ;

	const float localX =
		relativeX * centerCos - relativeZ * centerSin;

	const float localZ =
		relativeX * centerSin + relativeZ * centerCos;

	//プレイヤーの半径ぶん判定範囲を広げる
	const float halfWidthX =
		(m_vtxMax.x - m_vtxMin.x) * 0.5f + radius;

	const float halfWidthZ =
		(m_vtxMax.z - m_vtxMin.z) * 0.5f + radius;

	if (fabsf(localX) > halfWidthX || fabsf(localZ) > halfWidthZ)
	{
		return false;
	}

	return true;
}

//=============================================================================
//下からの当たり判定
bool CObjectX::HitBottom(const D3DXVECTOR3& posOld, D3DXVECTOR3* pPos, float fMoveY, float radius, float playerHeight) const
{
	if ((m_type != TYPE_FLOOR && m_type != TYPE_VENT) || pPos == NULL)
	{
		return false;
	}

	//上昇中のみ
	if (fMoveY <= 0.0f)
	{
		return false;
	}

	//床の下面
	const float bottomY = m_pos.y + m_vtxMin.y;

	// 上昇中のみ
	if (fMoveY <= 0.0f)
	{
		return false;
	}

	// 足が床下面より上にいる場合は衝突しない
	if (pPos->y >= bottomY)
	{
		return false;
	}

	//足が下面より下で、頭が下面に入り込んでいる時に押し戻す
	//(「通過した瞬間」ではなく状態で見る。壁登りの +0.5 の持ち上げで抜けないようにする)
	if (pPos->y >= bottomY || pPos->y + playerHeight <= bottomY)
	{
		return false;
	}

	//XZ範囲判定
	const float relativeX = pPos->x - m_Center.x;
	const float relativeZ = pPos->z - m_Center.z;
	const float localX = relativeX * cosf(m_rot.y) - relativeZ * sinf(m_rot.y);
	const float localZ = relativeX * sinf(m_rot.y) + relativeZ * cosf(m_rot.y);

	const float halfWidthX = (m_vtxMax.x - m_vtxMin.x) * 0.5f + radius;
	const float halfWidthZ = (m_vtxMax.z - m_vtxMin.z) * 0.5f + radius;

	//前の位置が範囲の外だった時は、下をくぐっているのではなく、横から近づいているだけなので頭は打たない
	//(横から押し当てながらジャンプした時に、下へ押し戻されるのを防ぐ)
	const float oldRelativeX = posOld.x - m_Center.x;
	const float oldRelativeZ = posOld.z - m_Center.z;
	const float oldLocalX = oldRelativeX * cosf(m_rot.y) - oldRelativeZ * sinf(m_rot.y);
	const float oldLocalZ = oldRelativeX * sinf(m_rot.y) + oldRelativeZ * cosf(m_rot.y);

	if (fabsf(oldLocalX) >= halfWidthX - 0.01f || fabsf(oldLocalZ) >= halfWidthZ - 0.01f)
	{
		return false;
	}

	if (fabsf(localX) > halfWidthX || fabsf(localZ) > halfWidthZ)
	{
		return false;
	}

	//頭を床の下面に合わせて押し戻す
	pPos->y = bottomY - playerHeight;
	return true;
}

//=============================================================================
//足場(TYPE_FLOOR)の側面からの押し戻し。
//横移動で新しく重なった時だけ、前の位置があった側の辺へ戻す
bool CObjectX::PushOutSide(const D3DXVECTOR3& posOld, D3DXVECTOR3* pPos, float radius, float playerHeight) const
{
	if ((m_type != TYPE_FLOOR && m_type != TYPE_VENT) || pPos == NULL)
	{
		return false;
	}

	const float bottomY = m_pos.y + m_vtxMin.y;
	const float topY = m_pos.y + m_vtxMax.y;

	// Leave upward underside contacts to HitBottom only when its previous-position check can succeed.
	const float cosR = cosf(m_rot.y);
	const float sinR = sinf(m_rot.y);
	const float oldRelativeX = posOld.x - m_Center.x;
	const float oldRelativeZ = posOld.z - m_Center.z;
	const float oldLocalX = oldRelativeX * cosR - oldRelativeZ * sinR;
	const float oldLocalZ = oldRelativeX * sinR + oldRelativeZ * cosR;
	const float modelHalfX = (m_vtxMax.x - m_vtxMin.x) * 0.5f;
	const float modelHalfZ = (m_vtxMax.z - m_vtxMin.z) * 0.5f;
	if (pPos->y > posOld.y && pPos->y < bottomY && pPos->y + playerHeight > bottomY &&
		 fabsf(oldLocalX) < modelHalfX && fabsf(oldLocalZ) < modelHalfZ)
	{
		return false;
	}

	//足が天面の近く(段差の許容内)か上にいる時は、上に乗れるので押し戻さない
	if (pPos->y >= topY - FLOOR_STEP_HEIGHT)
	{
		return false;
	}

	//頭が下面に届かない時は、板の下をくぐれる
	if (pPos->y + playerHeight <= bottomY)
	{
		return false;
	}

	//プレイヤーの半径ぶん広げた矩形の半分の大きさ
	const float halfX = (m_vtxMax.x - m_vtxMin.x) * 0.5f + radius;
	const float halfZ = (m_vtxMax.z - m_vtxMin.z) * 0.5f + radius;

	//今の位置(オブジェクトのローカル座標)
	const float relativeX = pPos->x - m_Center.x;
	const float relativeZ = pPos->z - m_Center.z;
	float localX = relativeX * cosR - relativeZ * sinR;
	float localZ = relativeX * sinR + relativeZ * cosR;

	if (fabsf(localX) >= halfX || fabsf(localZ) >= halfZ)
	{//重なっていない
		return false;
	}

	//前の位置(オブジェクトのローカル座標)


	if (fabsf(oldLocalX) < modelHalfX && fabsf(oldLocalZ) < modelHalfZ)
	{
		return false;
	}

	//前の位置が、矩形の外側にどれだけ離れていたか(負なら、その軸では重なっていた)
	const float separateX = fabsf(oldLocalX) - halfX;
	const float separateZ = fabsf(oldLocalZ) - halfZ;

	
	//前の位置が離れていた側の辺まで戻す(反対側へ突き抜けない)
	if (separateX >= separateZ)
	{
		localX = (oldLocalX >= 0.0f) ? halfX : -halfX;
	}
	else
	{
		localZ = (oldLocalZ >= 0.0f) ? halfZ : -halfZ;
	}

	//ワールド座標へ戻す
	pPos->x = m_Center.x + localX * cosR + localZ * sinR;
	pPos->z = m_Center.z - localX * sinR + localZ * cosR;
	return true;
}

//=============================================================================
//プレイヤーとの当たり判定
bool CObjectX::CollisionPlayer(void)
{
	//シーンの取得
	CScene *pScene = CManager::GetScene();
	CPlayer* pPlayer = NULL;

	if (pScene->GetMode() == CScene::MODE_GAME)
	{
		//プレイヤーの取得
		pPlayer = CGame::GetPlayer();
	}
	else if (pScene->GetMode() == CScene::MODE_TUTORIAL)
	{
		//プレイヤーの取得
		pPlayer = CTutorial::GetPlayer();
	}

	if (pPlayer == NULL)
	{//NULLたったらfalseを返す
		return false;
	}

	//プレイヤーの座標
	D3DXVECTOR3 pos = pPlayer->GetPosition();

	//アイテム専用の取得判定
	//壁のように押し戻さず、接触したかどうかだけを返す
	if (m_type == TYPE_ITEM)
	{
		//形態によってプレイヤーの高さを変更
		const float playerHeight =
			(pPlayer->GetMode() == CPlayer::MODE_SPIDER) ? 30.0f : 120.0f;

		//アイテムの高さ
		const float itemMinY = m_pos.y + m_vtxMin.y;
		const float itemMaxY = m_pos.y + m_vtxMax.y;

		//少し余裕を持たせて高さを判定
		const float pickupMargin = 25.0f;

		if (pos.y + playerHeight + pickupMargin < itemMinY ||
			pos.y - pickupMargin > itemMaxY)
		{
			return false;
		}

		//プレイヤーの当たり判定半径
		const float playerRadius = pPlayer->GetCollsionSize();

		//プレイヤー座標をアイテムのローカル座標に変換
		const float relativeX = pos.x - m_Center.x;
		const float relativeZ = pos.z - m_Center.z;

		const float localX =
			relativeX * cosf(m_rot.y) - relativeZ * sinf(m_rot.y);
		const float localZ =
			relativeX * sinf(m_rot.y) + relativeZ * cosf(m_rot.y);

		//アイテムの横幅
		const float halfWidthX = (m_vtxMax.x - m_vtxMin.x) * 0.5f;
		const float halfWidthZ = (m_vtxMax.z - m_vtxMin.z) * 0.5f;

		//アイテムの矩形上で、プレイヤーに最も近い点を取得
		const float closestX = max(-halfWidthX, min(localX, halfWidthX));
		const float closestZ = max(-halfWidthZ, min(localZ, halfWidthZ));

		//プレイヤーと最近接点との距離
		const float diffX = localX - closestX;
		const float diffZ = localZ - closestZ;

		const float distanceSq = diffX * diffX + diffZ * diffZ;

		//接触していれば取得可能
		return distanceSq <= playerRadius * playerRadius;
	}


	//プレイヤーが壁の高さの範囲内にいるか
	const float wallMinY = m_pos.y + m_vtxMin.y;
	const float wallMaxY = m_pos.y + m_vtxMax.y;
	if (pos.y < wallMinY)
	{
		return false;
	}
	if (pos.y > wallMaxY)
	{
		if (m_type == TYPE_WALL && pPlayer->GetMode() == CPlayer::MODE_SPIDER && pPlayer->IsClimbingWall())
		{
			const D3DXVECTOR3 oldPos = pPlayer->GetPosOld();
			if (oldPos.y <= wallMaxY)
			{
				const float radius = pPlayer->GetCollsionSize();
				const float relativeX = pos.x - m_Center.x;
				const float relativeZ = pos.z - m_Center.z;
				const float localX = relativeX * cosf(m_rot.y) - relativeZ * sinf(m_rot.y);
				const float localZ = relativeX * sinf(m_rot.y) + relativeZ * cosf(m_rot.y);
				const float halfX = (m_vtxMax.x - m_vtxMin.x) * 0.5f;
				const float halfZ = (m_vtxMax.z - m_vtxMin.z) * 0.5f;
				const float closestX = max(-halfX, min(localX, halfX));
				const float closestZ = max(-halfZ, min(localZ, halfZ));
				const float diffX = localX - closestX;
				const float diffZ = localZ - closestZ;
				if (diffX * diffX + diffZ * diffZ <= radius * radius &&
					!HasConnectedWallAbove(this, pPlayer, pScene, wallMaxY))
				{
					pPlayer->JumpAtWallTop(4.0f);
				}
			}
		}
		return false;
	}

	//プレイヤーの半径
	float playerRadius = pPlayer->GetCollsionSize();

	//オブジェクトの中心を原点とした、プレイヤーの相対座標
	float relativeX = pos.x - m_Center.x;
	float relativeZ = pos.z - m_Center.z;

	//プレイヤーの座標を、オブジェクトの向きの逆に回転させて計算
	float localPlayerX = relativeX * cosf(m_rot.y) - relativeZ * sinf(m_rot.y);
	float localPlayerZ = relativeX * sinf(m_rot.y) + relativeZ * cosf(m_rot.y);

	//最小・最大幅
	float halfWidthX = (m_vtxMax.x - m_vtxMin.x) * 0.5f;
	float halfWidthZ = (m_vtxMax.z - m_vtxMin.z) * 0.5f;

	float minX = -halfWidthX;
	float maxX = halfWidthX;
	float minZ = -halfWidthZ;
	float maxZ = halfWidthZ;

	//プレイヤーに最も近い壁の矩形上の点を求める
	float closestX = max(minX, min(localPlayerX, maxX));
	float closestZ = max(minZ, min(localPlayerZ, maxZ));

	float diffX = localPlayerX - closestX;
	float diffZ = localPlayerZ - closestZ;
	//プレイヤーと最近接点との距離の二乗を計算する
	float distanceSq = (diffX * diffX) + (diffZ * diffZ);

	// Sweep the player path so diagonal movement cannot cross a thin wall in one frame.
	if (m_type == TYPE_WALL && distanceSq > playerRadius * playerRadius)
	{
		const D3DXVECTOR3 oldPos = pPlayer->GetPosOld();
		const float oldRelX = oldPos.x - m_Center.x;
		const float oldRelZ = oldPos.z - m_Center.z;
		const float oldLocalX = oldRelX * cosf(m_rot.y) - oldRelZ * sinf(m_rot.y);
		const float oldLocalZ = oldRelX * sinf(m_rot.y) + oldRelZ * cosf(m_rot.y);
		const float travelX = localPlayerX - oldLocalX;
		const float travelZ = localPlayerZ - oldLocalZ;
		const float travelLength = sqrtf(travelX * travelX + travelZ * travelZ);
		const float sampleStep = max(0.5f, playerRadius * 0.1f);
		const int sampleCount = min(512, max(1, (int)ceilf(travelLength / sampleStep)));
		for (int sample = 1; sample <= sampleCount; ++sample)
		{
			const float t = (float)sample / (float)sampleCount;
			const float sampleX = oldLocalX + travelX * t;
			const float sampleZ = oldLocalZ + travelZ * t;
			const float nearX = max(minX, min(sampleX, maxX));
			const float nearZ = max(minZ, min(sampleZ, maxZ));
			const float sampleDiffX = sampleX - nearX;
			const float sampleDiffZ = sampleZ - nearZ;
			const float sampleDistanceSq = sampleDiffX * sampleDiffX + sampleDiffZ * sampleDiffZ;
			if (sampleDistanceSq <= playerRadius * playerRadius)
			{
				localPlayerX = sampleX;
				localPlayerZ = sampleZ;
				closestX = nearX;
				closestZ = nearZ;
				diffX = sampleDiffX;
				diffZ = sampleDiffZ;
				distanceSq = sampleDistanceSq;
				break;
			}
		}
	}

	if (distanceSq <= (playerRadius * playerRadius))
	{
		float distance = sqrtf(distanceSq);
		float dirX = 0.0f;
		float dirZ = 0.0f;
		float overlap = 0.0f;
		//プレイヤーの中心が矩形内にある場合、最も近い辺を選ぶ
		bool playerInside = (localPlayerX >= minX && localPlayerX <= maxX &&
			localPlayerZ >= minZ && localPlayerZ <= maxZ);

		if (playerInside)
		{
			const D3DXVECTOR3 oldPos = pPlayer->GetPosOld();
			const float oldRelX = oldPos.x - m_Center.x;
			const float oldRelZ = oldPos.z - m_Center.z;
			const float oldLocalX = oldRelX * cosf(m_rot.y) - oldRelZ * sinf(m_rot.y);
			const float oldLocalZ = oldRelX * sinf(m_rot.y) + oldRelZ * cosf(m_rot.y);
			const float outsideX = max(minX - oldLocalX, oldLocalX - maxX);
			const float outsideZ = max(minZ - oldLocalZ, oldLocalZ - maxZ);
			float nearestEdge;

			if (outsideX > 0.0f || outsideZ > 0.0f)
			{
				if (outsideX >= outsideZ)
				{
					dirX = oldLocalX >= maxX ? 1.0f : -1.0f;
					nearestEdge = dirX > 0.0f ? maxX - localPlayerX : localPlayerX - minX;
				}
				else
				{
					dirZ = oldLocalZ >= maxZ ? 1.0f : -1.0f;
					nearestEdge = dirZ > 0.0f ? maxZ - localPlayerZ : localPlayerZ - minZ;
				}
			}
			else
			{
				float toMinX = localPlayerX - minX;
				float toMaxX = maxX - localPlayerX;
				float toMinZ = localPlayerZ - minZ;
				float toMaxZ = maxZ - localPlayerZ;
				nearestEdge = toMinX;

				dirX = -1.0f;
				if (toMaxX < nearestEdge)
				{
					nearestEdge = toMaxX;
					dirX = 1.0f;
				}
				if (toMinZ < nearestEdge)
				{
					nearestEdge = toMinZ;
					dirX = 0.0f;
					dirZ = -1.0f;
				}
				if (toMaxZ < nearestEdge)
				{
					nearestEdge = toMaxZ;
					dirX = 0.0f;
					dirZ = 1.0f;
				}
			}
			overlap = playerRadius + nearestEdge;
		}
		else
		{
			//矩形の外側では、最近接点から離れる方向へ押し戻す
			if (distance > 0.0f)
			{
				dirX = diffX / distance;
				dirZ = diffZ / distance;
			}
			overlap = playerRadius - distance;
		}

		//-----------------------------------------------------------------
		// 壁に向かって進んでいるかを確認する
		D3DXVECTOR3 playerMove = pPlayer->GetMove();
		//プレイヤーが壁に向かって移動しているか確認する
		float moveSpeedXZSq = playerMove.x * playerMove.x + playerMove.z * playerMove.z;
		bool bIsMovingTowardsWall = false;
		bool bIsMovingAlongWall = false;

		if (moveSpeedXZSq > 0.0001f && (distance > 0.0f || playerInside))
		{
			//プレイヤーの移動ベクトルを壁のローカル座標系に変換する
			float localMoveX = playerMove.x * cosf(m_rot.y) - playerMove.z * sinf(m_rot.y);
			float localMoveZ = playerMove.x * sinf(m_rot.y) + playerMove.z * cosf(m_rot.y);
			//内積が負の場合、壁に向かって移動している
			float normalMove = (dirX * localMoveX) + (dirZ * localMoveZ);
			float tangentMove = (-dirZ * localMoveX) + (dirX * localMoveZ);
			float moveLength = sqrtf(moveSpeedXZSq);
			float normalThreshold = moveLength * 0.35f;
			if (normalMove < -normalThreshold)
			{
				bIsMovingTowardsWall = true;
			}
			if (fabsf(tangentMove) > normalThreshold)
			{
				bIsMovingAlongWall = true;
			}
		}

		//ローカル座標系でプレイヤーを壁の外へ押し戻す
		localPlayerX += dirX * overlap;
		localPlayerZ += dirZ * overlap;

		float origCos = cosf(m_rot.y);
		float origSin = sinf(m_rot.y);

		//押し戻した位置をワールド座標系に戻す
		float worldCorrectedX = localPlayerX * origCos + localPlayerZ * origSin;
		float worldCorrectedZ = -localPlayerX * origSin + localPlayerZ * origCos;

		pos.x = m_Center.x + worldCorrectedX;
		pos.z = m_Center.z + worldCorrectedZ;

		//押し戻した位置をプレイヤーに反映する
		pPlayer->SetPosition(pos);
		if (m_type == TYPE_WALL && pPlayer->GetMode() == CPlayer::MODE_SPIDER && (bIsMovingTowardsWall || bIsMovingAlongWall || pPlayer->IsClimbingWall()))
		{
			//壁登りフラグを立てて、Y軸上昇速度をセット
			m_bWallClim = true;
			D3DXVECTOR3 wallNormal(dirX * origCos + dirZ * origSin, 0.0f, -dirX * origSin + dirZ * origCos);
			pPlayer->SetWallClimbing(wallNormal);

			//地上判定で床にめり込まないよう、位置を少しだけ上にする
			pPlayer->SetPosition(pos);
		}

		return true;
	}
	return false;
}

//=============================================================================
//敵との当たり判定	(range.cppで)
bool CObjectX::CollisionEnemy(D3DXVECTOR3 pos, D3DXVECTOR3 size)
{
	if (m_type != TYPE_WALL)
	{
		return false;
	}

	//対象物の半径
	float playerRadius = size.x;	//見えているサイズより少し小さく判定

	//オブジェクトの中心を原点とした、対象物の相対座標
	float relativeX = pos.x - m_Center.x;
	float relativeZ = pos.z - m_Center.z;

	//対象物の座標を、オブジェクトの向きの逆に回転させて計算
	float localPlayerX = relativeX * cosf(m_rot.y) - relativeZ * sinf(m_rot.y);
	float localPlayerZ = relativeX * sinf(m_rot.y) + relativeZ * cosf(m_rot.y);

	//シンプルに計算したいからローカル空間として、最小・最大幅を定義
	float halfWidthX = (m_vtxMax.x - m_vtxMin.x) * 0.5f;
	float halfWidthZ = (m_vtxMax.z - m_vtxMin.z) * 0.5f;

	//わかりやすく変換。オブジェクトのAABB範囲
	float minX = -halfWidthX;
	float maxX = halfWidthX;
	float minZ = -halfWidthZ;
	float maxZ = halfWidthZ;

	//四角形上で、対象物に一番近い「最近傍点」を求める
	//プレイヤーに最も近い壁の矩形上の点を求める
	float closestX = max(minX, min(localPlayerX, maxX));
	float closestZ = max(minZ, min(localPlayerZ, maxZ));

	//対象物の最近傍点の距離を計算する
	float diffX = localPlayerX - closestX;
	float diffZ = localPlayerZ - closestZ;
	//プレイヤーと最近接点との距離の二乗を計算する
	float distanceSq = (diffX * diffX) + (diffZ * diffZ);

	//当たり判定
	if (distanceSq <= (playerRadius * playerRadius))
	{
		float distance = sqrtf(distanceSq);

		if (distance == 0.0f)
		{
			return false;
		}

		//押し戻しベクトルの計算
		float dirX = diffX / distance;
		float dirZ = diffZ / distance;

		//めり込んでいる長さ
		float overlap = playerRadius - distance;

		//対象物の位置をめり込んだ分だけ押し戻す
		// ローカル座標系でプレイヤーを壁の外へ押し戻す
		localPlayerX += dirX * overlap;
		localPlayerZ += dirZ * overlap;

		//補正した座標を逆翻訳して戻す
		float origCos = cosf(m_rot.y);
		float origSin = sinf(m_rot.y);

		//本来の向きに回転を戻す
		//押し戻した位置をワールド座標系に戻す
		float worldCorrectedX = localPlayerX * origCos + localPlayerZ * origSin;
		float worldCorrectedZ = -localPlayerX * origSin + localPlayerZ * origCos;

		//オブジェクトの中心座標を足して、最終的なプレイヤーの座標を決定
		pos.x = m_Center.x + worldCorrectedX;
		pos.z = m_Center.z + worldCorrectedZ;

		m_enemyPos = pos;

		return true;
	}
	return false;
}

//=============================================================================
//弾との当たり判定
bool CObjectX::CollisionBullet(CBullet* pBullet)
{
	if (pBullet == NULL)
	{//NULLたったらfalseを返す
		return false;
	}

	//シーン取得
	CScene* pScene = CManager::GetScene();

	//弾の座標
	D3DXVECTOR3 pos = pBullet->GetPosition();

	//弾が壁の高さの範囲内にいるか
	float wallMinY = m_pos.y + m_vtxMin.y;
	float wallMaxY = m_pos.y + m_vtxMax.y;
	if (pos.y < wallMinY || pos.y > wallMaxY)
	{
		return false;
	}

	//弾の半径
	float BulletRadius = pBullet->GetCollsionSize();

	//オブジェクトの中心を原点とした、弾の相対座標
	float relativeX = pos.x - m_Center.x;
	float relativeZ = pos.z - m_Center.z;

	//弾の座標を、オブジェクトの向きの逆に回転させて計算
	float localBulletX = relativeX * cosf(-m_rot.y) - relativeZ * sinf(-m_rot.y);
	float localBulletZ = relativeX * sinf(-m_rot.y) + relativeZ * cosf(-m_rot.y);

	//最小・最大幅
	float halfWidthX = (m_vtxMax.x - m_vtxMin.x) * 0.5f;
	float halfWidthZ = (m_vtxMax.z - m_vtxMin.z) * 0.5f;

	float minX = -halfWidthX;
	float maxX = halfWidthX;
	float minZ = -halfWidthZ;
	float maxZ = halfWidthZ;

	//四角形上で、弾に一番近い「最近傍点」を求める
	float closestX = max(minX, min(localBulletX, maxX));
	float closestZ = max(minZ, min(localBulletZ, maxZ));

	//弾と最近傍点の距離を計算する
	float diffX = localBulletX - closestX;
	float diffZ = localBulletZ - closestZ;
	float distanceSq = (diffX * diffX) + (diffZ * diffZ);

	//当たり判定
	if (distanceSq <= (BulletRadius * BulletRadius))
	{
		float distance = sqrtf(distanceSq);

		if (distance == 0.0f)
		{
			diffX = 0.0f;
			diffZ = 1.0f;
			distance = 1.0f;
		}

		//押し戻しベクトルの計算
		float dirX = diffX / distance;
		float dirZ = diffZ / distance;

		//めり込んでいる長さ
		float overlap = BulletRadius - distance;

		//壁の表面(XZ軸)への押し戻し
		localBulletX += dirX * overlap;
		localBulletZ += dirZ * overlap;

		float worldCorrectedX = localBulletX * cosf(m_rot.y) - localBulletZ * sinf(m_rot.y);
		float worldCorrectedZ = localBulletX * sinf(m_rot.y) + localBulletZ * cosf(m_rot.y);

		pos.x = m_Center.x + worldCorrectedX;
		pos.z = m_Center.z + worldCorrectedZ;

		return true;
	}
	return false;
}

//=============================================================================
//カメラとの当たり判定	(プレイヤーの判定とほぼ同じ)
bool CObjectX::CollisionCamera(void)
{
	if (m_type == TYPE_CEILING)
	{
		return false;
	}

	//カメラの取得posの取得
	CCamera* pCamera = CManager::GetCamera();
	D3DXVECTOR3 pos = pCamera->GetPositionV();

	//カメラの半径
	float cameraRadius = 20.0f;

	//オブジェクトの中心を原点とした、カメラの相対座標(relative→相対座標の英語)
	float relativeX = pos.x - m_Center.x;
	float relativeZ = pos.z - m_Center.z;

	//カメラの座標を、オブジェクトの向き(m_rot.y)の逆に回転させて計算
	float localCameraX = relativeX * cosf(m_rot.y) - relativeZ * sinf(m_rot.y);
	float localCameraZ = relativeX * sinf(m_rot.y) + relativeZ * cosf(m_rot.y);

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
	// プレイヤーと最近接点との距離の二乗を計算する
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
		float worldCorrectedX = localCameraX * origCos + localCameraZ * origSin;
		float worldCorrectedZ = -localCameraX * origSin + localCameraZ * origCos;

		//オブジェクトの中心座標を足して、最終的なカメラのワールド座標を決定
		pos.x = m_Center.x + worldCorrectedX;
		pos.z = m_Center.z + worldCorrectedZ;

		//座標をカメラに渡す
		pCamera->SetPositionV(pos);

		return true;
	}
	return false;
}

