//=============================================================================
//
// 敵の作的範囲など[range.cpp]
// 
// Author : 眞鍋快陸
// 
//=============================================================================

//インクルードファイル---------------------------------------------------------
#include "range.h"

#include "main.h"
#include "manager.h"
#include "renderer.h"
#include "debugproc.h"
#include "texture.h"
#include "fade.h"
#include "color.h"

#include "scene.h"
#include "game.h"
#include "fail.h"

#include "player.h"
#include "objectX.h"
#include "particle.h"

// 扇形索敵は、敵が立っている床と同じ高さを基準に判定する。
#define TARGET_FAN_HEIGHT_TOLERANCE (100.0f)

//静的メンバ変数宣言-----------------------------------------------------------
int CRange::m_nNumAll = 0;
int CRange::m_nIdxTexture[CTarget::TYPE_MAX] = { -1 };

//=============================================================================
//コンストラクタ
CRange::CRange(int nPriority) :CObject(nPriority)
{
	m_pVtxBuff = NULL;
	m_pos = D3DXVECTOR3(0.0f, 0.0f, 0.0f);
	m_posOld = D3DXVECTOR3(0.0f, 0.0f, 0.0f);
	m_size = D3DXVECTOR3(1.0f, 1.0f, 1.0f);
	m_rot = D3DXVECTOR3(0.0f, 0.0f, 0.0f);
	m_col = D3DCOLOR_RGBA(255, 255, 255, 255);
	//m_Type = CEnemy::TYPE_NONE;
	m_type = CTarget::TYPE_NONE;

	m_nTurnCounter = 0;
	m_bTurn = false;
	m_mtxWorld = {};
	nBoom = 0;
	m_nNumAll++;
}

//=============================================================================
// デストラクタ
CRange::~CRange()
{
}

//=============================================================================
//テクスチャの生成
HRESULT CRange::Load(void)
{
	//テクスチャインデックスの取得
	CTexture* pTexture = CManager::GetTexture();
	m_nIdxTexture[CTarget::TYPE_RANGE] = pTexture->Register("data/TEXTURE/range000.png");
	m_nIdxTexture[CTarget::TYPE_FAN] = pTexture->Register("data/TEXTURE/fan_shape000.png");

	return S_OK;
}

//=============================================================================
//テクスチャの破棄
void CRange::Unload(void)
{
}

//=============================================================================
//生成処理
CRange* CRange::Create(const D3DXVECTOR3 pos, const D3DXVECTOR3 size, const D3DXVECTOR3 rot, const CTarget::TYPE type)
{
	// 扇形索敵範囲は不透明な床・壁を描画した後に重ねる。
	// CObject::DrawAll() は優先順位の小さい順に描画するため、
	// TYPE_FAN だけを敵(優先順位4)より後の5に登録する。
	// 透明ポリゴンが床より先に深度を書き込み、床に穴が開いたように見える現象を防ぐ。
	CRange* pRange = new CRange(type == CTarget::TYPE_FAN ? 5 : 3);

	if (pRange != NULL)
	{
		//各種代入
		pRange->SetRotation(rot);
		pRange->SetType(type);

		//初期化処理
		pRange->Init(pos, size);
	}

	return pRange;
}

//=============================================================================
//初期化処理
HRESULT CRange::Init(D3DXVECTOR3 pos, D3DXVECTOR3 size)
{
	m_pos = pos;
	m_size = size;

	//レンダラーを取得
	CRenderer* renderer = CManager::GetRenderer();

	//デバイス取得
	LPDIRECT3DDEVICE9 pDevice = renderer->GetDevice();

	//頂点バッファの生成
	pDevice->CreateVertexBuffer(sizeof(VERTEX_3D) * 4,
		D3DUSAGE_WRITEONLY,
		FVF_VERTEX_3D,
		D3DPOOL_MANAGED,
		&m_pVtxBuff,
		NULL);

	VERTEX_3D* pVtx;		//頂点情報へのポインタ

	//頂点バッファをロック
	m_pVtxBuff->Lock(0, 0, (void**)&pVtx, 0);

	//頂点座標
	pVtx[0].pos = D3DXVECTOR3(-m_size.x, 0.0f, m_size.z);
	pVtx[1].pos = D3DXVECTOR3(m_size.x, m_size.y, m_size.z);
	pVtx[2].pos = D3DXVECTOR3(-m_size.x, m_size.y, -m_size.z);
	pVtx[3].pos = D3DXVECTOR3(m_size.x, 0.0f, -m_size.z);

	//法線ベクトルの設定
	pVtx[0].nor = D3DXVECTOR3(0.0f, 1.0f, 0.0f);
	pVtx[1].nor = D3DXVECTOR3(0.0f, 1.0f, 0.0f);
	pVtx[2].nor = D3DXVECTOR3(0.0f, 1.0f, 0.0f);
	pVtx[3].nor = D3DXVECTOR3(0.0f, 1.0f, 0.0f);

	//カラー
	pVtx[0].col = D3DCOLOR_RGBA(255, 255, 255, 255);
	pVtx[1].col = D3DCOLOR_RGBA(255, 255, 255, 255);
	pVtx[2].col = D3DCOLOR_RGBA(255, 255, 255, 255);
	pVtx[3].col = D3DCOLOR_RGBA(255, 255, 255, 255);

	//テクスチャ座標
	pVtx[0].tex = D3DXVECTOR2(0.0f, 0.0f);
	pVtx[1].tex = D3DXVECTOR2(1.0f, 0.0f);
	pVtx[2].tex = D3DXVECTOR2(0.0f, 1.0f);
	pVtx[3].tex = D3DXVECTOR2(1.0f, 1.0f);

	//頂点バッファのアンロック
	m_pVtxBuff->Unlock();

	return S_OK;
}

//=============================================================================
//終了処理
void CRange::Uninit(void)
{
	//頂点バッファの破棄
	if (m_pVtxBuff != NULL)
	{
		m_pVtxBuff->Release();
		m_pVtxBuff = NULL;
	}

	//総数を減らす
	m_nNumAll--;

	//破棄
	CObject::Release();
}

//=============================================================================
//更新処理
void CRange::Update(void)
{
	//前回の位置を保存
	m_posOld = m_pos;

	//扇形索敵(TYPE_FAN)は親ターゲットが位置を管理し、
	//壁との押し戻し判定も必要ないため、壁配列を調べない。
	if (m_type != CTarget::TYPE_FAN)
	{
		//モデル壁の配列と実際の登録数を取得
		CObjectX** pWall = CGame::GetModelWall();
		const int wallCount = CGame::GetNumModelWall();

		//登録されているモデル壁だけを調べる
		for (int nCntWall = 0; pWall != NULL && nCntWall < wallCount; nCntWall++)
		{
			if (pWall[nCntWall] == NULL ||
				pWall[nCntWall]->GetType() == CObjectX::TYPE_CEILING)
			{
				continue;
			}

			//当たり判定チェック
			if (pWall[nCntWall]->CollisionEnemy(m_pos, m_size) == true)
			{
				//当たり判定が起きている間は、常に壁の外へ押し戻す
				m_pos = pWall[nCntWall]->GetEnemyPos();
			}
		}
	}

	//クールダウンタイマー更新
	if (m_bTurn == true)
	{
		m_nTurnCounter++;

		if (m_nTurnCounter >= 30)
		{
			m_bTurn = false;
			m_nTurnCounter = 0;
		}
	}

	//シーン・フェードおよびプレイヤーとの判定
	CScene* pScene = CManager::GetScene();
	CFade* pFade = CManager::GetFade();

	if (pScene != NULL && pScene->GetMode() == CScene::MODE_GAME)
	{
		CPlayer* pPlayer = CGame::GetPlayer();

		if (pPlayer != NULL)
		{
			D3DXVECTOR3 playerPos = pPlayer->GetPosition();

			bool bPlayerInRange = false;

			if (m_type == CTarget::TYPE_FAN)
			{
				bPlayerInRange = CollisionFan(playerPos, m_rot.y);
			}
			else
			{
				const float fDispX = playerPos.x - m_pos.x;
				const float fDispZ = playerPos.z - m_pos.z;
				const float fDistSq = (fDispX * fDispX) + (fDispZ * fDispZ);
				bPlayerInRange = (fDistSq <= (m_size.x * m_size.z));
			}
			// 扇形のワールドY座標は、敵が立っている床の高さに合わせている。
			// 以前の playerPos.y <= 30.0f では1階しか判定できず、
			// 2階(Y=400)の敵に見つかっても反応しなかった。
			// プレイヤーの足元と扇形の高さを比べ、同じ階だけを索敵対象にする。
			const bool bPlayerOnSameFloor =
				fabsf(playerPos.y - m_pos.y) <= TARGET_FAN_HEIGHT_TOLERANCE;

			if (bPlayerInRange && bPlayerOnSameFloor && pFade != NULL)
			{
				pFade->SetFade(CScene::MODE_FAIL);
			}
		}
	}

	//CManager::GetDebugproc()->PrintDebugProc("索敵範囲の向き Y[%.2f]\n", m_rot.y);
}

//=============================================================================
//描画処理
void CRange::Draw(void)
{
	//デバイスの取得
	CRenderer* pRenderer = CManager::GetRenderer();
	LPDIRECT3DDEVICE9 pDevice = pRenderer->GetDevice();

	//扇形は透明テクスチャなので、現在の描画ステートを保存してから描画する。
	//深度テストは有効のままにし、壁や敵より奥にある部分は隠す。
	//一方、透明な四角形全体が深度バッファを上書きしないよう深度書き込みを止める。
	const bool bDrawFan = (m_type == CTarget::TYPE_FAN);
	DWORD oldAlphaBlend = FALSE;
	DWORD oldSrcBlend = D3DBLEND_ONE;
	DWORD oldDestBlend = D3DBLEND_ZERO;
	DWORD oldZEnable = TRUE;
	DWORD oldZWriteEnable = TRUE;
	DWORD oldZFunc = D3DCMP_LESSEQUAL;

	if (bDrawFan)
	{
		pDevice->GetRenderState(D3DRS_ALPHABLENDENABLE, &oldAlphaBlend);
		pDevice->GetRenderState(D3DRS_SRCBLEND, &oldSrcBlend);
		pDevice->GetRenderState(D3DRS_DESTBLEND, &oldDestBlend);
		pDevice->GetRenderState(D3DRS_ZENABLE, &oldZEnable);
		pDevice->GetRenderState(D3DRS_ZWRITEENABLE, &oldZWriteEnable);
		pDevice->GetRenderState(D3DRS_ZFUNC, &oldZFunc);

		pDevice->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
		pDevice->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
		pDevice->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
		pDevice->SetRenderState(D3DRS_ZENABLE, TRUE);
		pDevice->SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
		pDevice->SetRenderState(D3DRS_ZFUNC, D3DCMP_LESSEQUAL);
	}

	D3DXMATRIX mtxRot, mtxTrans;		//計算用マトリックス

	//ワールドマトリックスの初期化
	D3DXMatrixIdentity(&m_mtxWorld);

	//向きを反映
	float rotationY = m_rot.y;
	if (m_type == CTarget::TYPE_FAN)
	{
		rotationY += D3DX_PI;
	}

	D3DXMatrixRotationYawPitchRoll(&mtxRot,
		rotationY, m_rot.x, m_rot.z);

	D3DXMatrixMultiply(&m_mtxWorld, &m_mtxWorld, &mtxRot);

	//位置を反映
	D3DXMatrixTranslation(&mtxTrans,
		m_pos.x, m_pos.y, m_pos.z);

	D3DXMatrixMultiply(&m_mtxWorld, &m_mtxWorld, &mtxTrans);

	//ワールドマトリックスの設定
	pDevice->SetTransform(D3DTS_WORLD, &m_mtxWorld);

	//頂点バッファをデータストリームに設定
	pDevice->SetStreamSource(0, m_pVtxBuff, 0, sizeof(VERTEX_3D));

	//頂点フォーマットの設定
	pDevice->SetFVF(FVF_VERTEX_3D);

	//テクスチャの設定
	pDevice->SetTexture(0, CManager::GetTexture()->GetAddres(m_nIdxTexture[m_type]));

	//ポリゴンの描画
	pDevice->DrawPrimitive(D3DPT_TRIANGLESTRIP, 0, 2);

	//扇形描画で変更したステートを必ず元に戻す。
	if (bDrawFan)
	{
		pDevice->SetRenderState(D3DRS_ALPHABLENDENABLE, oldAlphaBlend);
		pDevice->SetRenderState(D3DRS_SRCBLEND, oldSrcBlend);
		pDevice->SetRenderState(D3DRS_DESTBLEND, oldDestBlend);
		pDevice->SetRenderState(D3DRS_ZENABLE, oldZEnable);
		pDevice->SetRenderState(D3DRS_ZWRITEENABLE, oldZWriteEnable);
		pDevice->SetRenderState(D3DRS_ZFUNC, oldZFunc);
	}
}

//=============================================================================
//サイズの変更
void CRange::SetSize(const D3DXVECTOR3 size)
{
	m_size = size;

	VERTEX_3D* pVtx;		//頂点情報へのポインタ

	 //頂点バッファをロック
	m_pVtxBuff->Lock(0, 0, (void**)&pVtx, 0);

	//頂点座標
	pVtx[0].pos = D3DXVECTOR3(-m_size.x, 0.0f, m_size.z);
	pVtx[1].pos = D3DXVECTOR3(m_size.x, m_size.y, m_size.z);
	pVtx[2].pos = D3DXVECTOR3(-m_size.x, m_size.y, -m_size.z);
	pVtx[3].pos = D3DXVECTOR3(m_size.x, 0.0f, -m_size.z);

	//頂点バッファのアンロック
	m_pVtxBuff->Unlock();
}

//=============================================================================
//点がターゲット前方の扇形内にあるかを判定する。
bool CRange::CollisionFan(const D3DXVECTOR3& point, float yaw) const
{
	//前方を -sin(yaw), -cos(yaw) とする。
	const float forwardX = -sinf(yaw);
	const float forwardZ = -cosf(yaw);

	const float fanOriginX = m_pos.x - forwardX * m_size.z;
	const float fanOriginZ = m_pos.z - forwardZ * m_size.z;
	const float fanLength = m_size.z * 2.0f;

	//扇形の中心からプレイヤーまでのXZ方向ベクトルを求める。
	const float dirX = point.x - fanOriginX;
	const float dirZ = point.z - fanOriginZ;
	const float distanceSq = dirX * dirX + dirZ * dirZ;



	if (distanceSq > fanLength * fanLength)
	{
		return false;
	}

	//中心点では方向を定義できないため、範囲内として扱う。
	if (distanceSq < 0.000001f)
	{
		return true;
	}

	//内積でターゲットの前方とプレイヤー方向の角度を比べる。
	const float distance = sqrtf(distanceSq);
	const float dot = forwardX * dirX + forwardZ * dirZ;
	// サイズ変更後も扇の角度は90度に固定する。
	const float cosHalfAngle = cosf(D3DXToRadian(TARGET_FAN_ANGLE_DEGREES * 0.5f));

	//内積が境界値を下回れば扇の角度外とする。
	return dot >= distance * cosHalfAngle;
}

#if 0
//=============================================================================
// 壁との当たり判定処理
bool CRange::CollisionWall(void)
{
	// 全オブジェクトの中から TYPE_WALL の CObjectX を探して判定する
	for (int nCntObj = 0; nCntObj < CManager::GetNumObject(); nCntObj++)
	{
		CObject* pObj = CManager::GetObject(nCntObj);
		if (pObj == NULL) continue;

		CObjectX* pObjX = dynamic_cast<CObjectX*>(pObj);
		if (pObjX != NULL && pObjX->GetType() == CObjectX::TYPE_WALL)
		{
			// ObjectXのAABBおよび配置情報を取得
			D3DXVECTOR3 vtxMin = pObjX->GetMin();
			D3DXVECTOR3 vtxMax = pObjX->GetMax();
			D3DXVECTOR3 objCenter = pObjX->GetCenter();
			D3DXVECTOR3 objRot = pObjX->GetRotation();

			// CRange の判定半径
			float rangeRadius = m_size.x;

			// 壁の中心からの相対座標
			float relativeX = m_pos.x - objCenter.x;
			float relativeZ = m_pos.z - objCenter.z;

			// 壁の回転の逆向きに座標を回転（ローカル座標系へ変換）
			float localRangeX = relativeX * cosf(-objRot.y) - relativeZ * sinf(-objRot.y);
			float localRangeZ = relativeX * sinf(-objRot.y) + relativeZ * cosf(-objRot.y);

			// AABBの幅の半分
			float halfWidthX = (vtxMax.x - vtxMin.x) * 0.5f;
			float halfWidthZ = (vtxMax.z - vtxMin.z) * 0.5f;

			// 四角形上で最も近い点を計算
			float closestX = max(-halfWidthX, min(localRangeX, halfWidthX));
			float closestZ = max(-halfWidthZ, min(localRangeZ, halfWidthZ));

			// 最近傍点からの距離の二乗
			float diffX = localRangeX - closestX;
			float diffZ = localRangeZ - closestZ;
			float distanceSq = (diffX * diffX) + (diffZ * diffZ);

			// 接触判定
			if (distanceSq <= (rangeRadius * rangeRadius))
			{
				return true; // 壁に衝突
			}
		}
	}
	return false;
}
#endif
