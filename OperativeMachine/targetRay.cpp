//=============================================================================
//
// ターゲットのレイ判定[targetRay.cpp]
//
// Author : 眞鍋快陸
//
//=============================================================================

//インクルードファイル---------------------------------------------------------
#include "targetRay.h"

#include <stddef.h>		//size_tを使うため
#include <float.h>		//FLT_MAXを使うため
#include <math.h>		//数学関数を使うため

#include "manager.h"
#include "scene.h"
#include "game.h"
#include "tutorial.h"
#include "wall.h"
#include "objectX.h"

//マクロ定義-------------------------------------------------------------------
#define TARGET_RAY_COLLISION_MODEL_W	(35.0f)	//ターゲットの水平方向の判定幅

//静的データ宣言---------------------------------------------------------------
//モデル壁・床の変換情報をキャッシュする。
//同じ壁・床に対して複数ターゲットが何度もレイ判定を行うため、
//位置・回転・境界箱が変わっていない間は回転行列を作り直さない。
//レイ判定そのものの計算式と判定範囲は従来どおり。
#define OBJECTX_RAY_CACHE_SIZE (2048)

struct OBJECTX_RAY_CACHE
{
	CObjectX* pObject;
	D3DXVECTOR3 pos;
	D3DXVECTOR3 rot;
	D3DXVECTOR3 minBounds;
	D3DXVECTOR3 maxBounds;
	D3DXVECTOR3 worldMin;
	D3DXVECTOR3 worldMax;
	D3DXMATRIX inverseRotation;
};

static OBJECTX_RAY_CACHE g_ObjectXRayCache[OBJECTX_RAY_CACHE_SIZE] = {};


//=============================================================================
//モデルのワールド境界箱を作成する
//ローカル境界箱の8頂点から、回転・移動後のワールド境界箱を作る。
//この境界箱はレイ判定の事前除外にだけ使用し、最終判定は従来どおり行う。
static void BuildObjectXWorldBounds(OBJECTX_RAY_CACHE* pCache, const D3DXMATRIX& rotation)
{
	pCache->worldMin = D3DXVECTOR3(FLT_MAX, FLT_MAX, FLT_MAX);
	pCache->worldMax = D3DXVECTOR3(-FLT_MAX, -FLT_MAX, -FLT_MAX);
	for (int x = 0; x < 2; ++x)
	{
		for (int y = 0; y < 2; ++y)
		{
			for (int z = 0; z < 2; ++z)
			{
				const D3DXVECTOR3 local(
					x ? pCache->maxBounds.x : pCache->minBounds.x,
					y ? pCache->maxBounds.y : pCache->minBounds.y,
					z ? pCache->maxBounds.z : pCache->minBounds.z);
				D3DXVECTOR3 world;
				D3DXVec3TransformCoord(&world, &local, &rotation);
				world += pCache->pos;
				if (world.x < pCache->worldMin.x)
				{
					pCache->worldMin.x = world.x;
				}
				if (world.y < pCache->worldMin.y)
				{
					pCache->worldMin.y = world.y;
				}
				if (world.z < pCache->worldMin.z)
				{
					pCache->worldMin.z = world.z;
				}
				if (world.x > pCache->worldMax.x)
				{
					pCache->worldMax.x = world.x;
				}
				if (world.y > pCache->worldMax.y)
				{
					pCache->worldMax.y = world.y;
				}
				if (world.z > pCache->worldMax.z)
				{
					pCache->worldMax.z = world.z;
				}
			}
		}
	}
}

//=============================================================================
//線分とワールド境界箱の交差判定
//ワールド境界箱との交差を先に調べ、不要な座標変換を省略する。
static bool RayOverlapsWorldBounds(const D3DXVECTOR3& rayStart, const D3DXVECTOR3& rayEnd,
	const D3DXVECTOR3& minimum, const D3DXVECTOR3& maximum)
{
	const D3DXVECTOR3 direction = rayEnd - rayStart;
	const float start[3] = { rayStart.x, rayStart.y, rayStart.z };
	const float delta[3] = { direction.x, direction.y, direction.z };
	const float minValue[3] = { minimum.x, minimum.y, minimum.z };
	const float maxValue[3] = { maximum.x, maximum.y, maximum.z };
	float enter = 0.0f;
	float leave = 1.0f;
	for (int axis = 0; axis < 3; ++axis)
	{
		if (fabsf(delta[axis]) < 0.0001f)
		{
			if (start[axis] < minValue[axis] || start[axis] > maxValue[axis])
			{
				return false;
			}
			continue;
		}
		float first = (minValue[axis] - start[axis]) / delta[axis];
		float second = (maxValue[axis] - start[axis]) / delta[axis];
		if (first > second)
		{
			const float swap = first;
			first = second;
			second = swap;
		}
		if (first > enter)
		{
			enter = first;
		}
		if (second < leave)
		{
			leave = second;
		}
		if (enter > leave)
		{
			return false;
		}
	}
	return true;
}

//=============================================================================
//ベクトルの値が同じかを調べる
static bool IsSameVector3(const D3DXVECTOR3& a, const D3DXVECTOR3& b)
{
	return a.x == b.x && a.y == b.y && a.z == b.z;
}

//=============================================================================
//モデル壁の変換情報をキャッシュから取得する
//キャッシュが満杯の場合は、呼び出し側で一時データを使う。
static bool GetObjectXRayCache(CObjectX* pObject, OBJECTX_RAY_CACHE** ppCache)
{
	if (pObject == NULL || ppCache == NULL)
	{
		return false;
	}

	const size_t hash = (reinterpret_cast<size_t>(pObject) >> 4) & (OBJECTX_RAY_CACHE_SIZE - 1);
	int emptyIndex = -1;

	for (int offset = 0; offset < OBJECTX_RAY_CACHE_SIZE; ++offset)
	{
		const int index = static_cast<int>((hash + offset) & (OBJECTX_RAY_CACHE_SIZE - 1));
		OBJECTX_RAY_CACHE* pCache = &g_ObjectXRayCache[index];

		if (pCache->pObject == pObject)
		{
			const D3DXVECTOR3 pos = pObject->GetPosition();
			const D3DXVECTOR3 rot = pObject->GetRotation();
			const D3DXVECTOR3 minBounds = pObject->GetMinBounds();
			const D3DXVECTOR3 maxBounds = pObject->GetMaxBounds();

			//オブジェクトが動いた・回転した・境界箱が変わった場合だけ更新する。
			if (!IsSameVector3(pCache->pos, pos) ||
				!IsSameVector3(pCache->rot, rot) ||
				!IsSameVector3(pCache->minBounds, minBounds) ||
				!IsSameVector3(pCache->maxBounds, maxBounds))
			{
				D3DXMATRIX rotation;
				D3DXMatrixRotationYawPitchRoll(&rotation, rot.y, rot.x, rot.z);
				D3DXMatrixTranspose(&pCache->inverseRotation, &rotation);
				pCache->pos = pos;
				pCache->rot = rot;
				pCache->minBounds = minBounds;
				pCache->maxBounds = maxBounds;
				BuildObjectXWorldBounds(pCache, rotation);
			}

			*ppCache = pCache;
			return true;
		}

		if (pCache->pObject == NULL)
		{
			emptyIndex = index;
			break;
		}
	}

	if (emptyIndex < 0)
	{
		return false;
	}

	OBJECTX_RAY_CACHE* pCache = &g_ObjectXRayCache[emptyIndex];
	pCache->pObject = pObject;
	pCache->pos = pObject->GetPosition();
	pCache->rot = pObject->GetRotation();
	pCache->minBounds = pObject->GetMinBounds();
	pCache->maxBounds = pObject->GetMaxBounds();

	D3DXMATRIX rotation;
	D3DXMatrixRotationYawPitchRoll(&rotation, pCache->rot.y, pCache->rot.x, pCache->rot.z);
	D3DXMatrixTranspose(&pCache->inverseRotation, &rotation);
	BuildObjectXWorldBounds(pCache, rotation);

	*ppCache = pCache;
	return true;
}

//=============================================================================
//キャッシュ済みのモデル境界箱とレイの交差判定
//同じオブジェクトへの複数方向の判定で、変換情報を共有する。
static bool RayIntersectsObjectXBoundsCached(OBJECTX_RAY_CACHE* pCache,
	const D3DXVECTOR3& rayStart, const D3DXVECTOR3& rayEnd, float* pOutDistance)
{
	if (pCache == NULL || pCache->pObject == NULL)
	{
		return false;
	}

	//ワールド境界箱で先に除外する。交差しない場合は座標変換を省略する。
	if (!RayOverlapsWorldBounds(rayStart, rayEnd, pCache->worldMin, pCache->worldMax))
	{
		return false;
	}

	//回転行列は直交行列なので、逆行列の代わりに転置行列を使う。
	const D3DXVECTOR3 relativeStart = rayStart - pCache->pos;
	const D3DXVECTOR3 relativeEnd = rayEnd - pCache->pos;
	D3DXVECTOR3 localStart, localEnd;
	D3DXVec3TransformCoord(&localStart, &relativeStart, &pCache->inverseRotation);
	D3DXVec3TransformCoord(&localEnd, &relativeEnd, &pCache->inverseRotation);

	const D3DXVECTOR3 localDirection = localEnd - localStart;
	const float start[3] = { localStart.x, localStart.y, localStart.z };
	const float direction[3] = { localDirection.x, localDirection.y, localDirection.z };
	const float minimum[3] = { pCache->minBounds.x, pCache->minBounds.y, pCache->minBounds.z };
	const float maximum[3] = { pCache->maxBounds.x, pCache->maxBounds.y, pCache->maxBounds.z };
	float enter = 0.0f;
	float leave = 1.0f;

	for (int axis = 0; axis < 3; ++axis)
	{
		if (fabsf(direction[axis]) < 0.0001f)
		{
			if (start[axis] < minimum[axis] || start[axis] > maximum[axis])
			{
				return false;
			}
			continue;
		}

		float first = (minimum[axis] - start[axis]) / direction[axis];
		float second = (maximum[axis] - start[axis]) / direction[axis];
		if (first > second)
		{
			const float swap = first;
			first = second;
			second = swap;
		}
		if (first > enter)
		{
			enter = first;
		}
		if (second < leave)
		{
			leave = second;
		}
		if (enter > leave)
		{
			return false;
		}
	}

	if (pOutDistance != NULL)
	{
		const D3DXVECTOR3 worldDirection = rayEnd - rayStart;
		*pOutDistance = D3DXVec3Length(&worldDirection) * enter;
	}
	return true;
}

//=============================================================================
//モデル壁の境界箱とレイの交差判定
static bool RayIntersectsObjectXBoundsInternal(CObjectX* pWall, const D3DXVECTOR3& rayStart,
	const D3DXVECTOR3& rayEnd, float* pOutDistance)
{
	if (pWall == NULL)
	{
		return false;
	}

	OBJECTX_RAY_CACHE temporaryCache;
	OBJECTX_RAY_CACHE* pCache = NULL;
	if (!GetObjectXRayCache(pWall, &pCache))
	{
		//キャッシュ容量を超えた場合も、従来と同じ計算で判定する。
		temporaryCache.pObject = pWall;
		temporaryCache.pos = pWall->GetPosition();
		temporaryCache.rot = pWall->GetRotation();
		temporaryCache.minBounds = pWall->GetMinBounds();
		temporaryCache.maxBounds = pWall->GetMaxBounds();
		D3DXMATRIX rotation;
		D3DXMatrixRotationYawPitchRoll(&rotation, temporaryCache.rot.y, temporaryCache.rot.x, temporaryCache.rot.z);
		D3DXMatrixTranspose(&temporaryCache.inverseRotation, &rotation);
		BuildObjectXWorldBounds(&temporaryCache, rotation);
		pCache = &temporaryCache;
	}

	return RayIntersectsObjectXBoundsCached(pCache, rayStart, rayEnd, pOutDistance);
}

//=============================================================================
//ターゲットの移動先とモデル壁が重なるかを調べる
//ターゲットの水平方向は外接円で扱い、壁の角へのめり込みも防ぐ。
static bool TargetOverlapsObjectXBounds(OBJECTX_RAY_CACHE* pCache,
	const D3DXVECTOR3& targetPos, const D3DXVECTOR3& targetRot,
	const D3DXVECTOR3& targetMin, const D3DXVECTOR3& targetMax)
{
	if (pCache == NULL || pCache->pObject == NULL)
	{
		return false;
	}

	const D3DXVECTOR3 localCenter(
		(targetMin.x + targetMax.x) * 0.5f,
		(targetMin.y + targetMax.y) * 0.5f,
		(targetMin.z + targetMax.z) * 0.5f);

	const float halfX = (targetMax.x - targetMin.x) * 0.5f;
	const float halfY = (targetMax.y - targetMin.y) * 0.5f;
	const float halfZ = (targetMax.z - targetMin.z) * 0.5f;
	const float cosine = cosf(targetRot.y);
	const float sine = sinf(targetRot.y);

	const D3DXVECTOR3 worldCenter(
		targetPos.x + localCenter.x * cosine + localCenter.z * sine,
		targetPos.y + localCenter.y,
		targetPos.z - localCenter.x * sine + localCenter.z * cosine);

	const float horizontalRadius = sqrtf(halfX * halfX + halfZ * halfZ);
	const float worldHalfY = halfY;

	//ワールド境界箱で先に除外し、不要な座標変換を減らす。
	if (worldCenter.x + horizontalRadius <= pCache->worldMin.x ||
		worldCenter.x - horizontalRadius >= pCache->worldMax.x ||
		worldCenter.y + worldHalfY <= pCache->worldMin.y ||
		worldCenter.y - worldHalfY >= pCache->worldMax.y ||
		worldCenter.z + horizontalRadius <= pCache->worldMin.z ||
		worldCenter.z - horizontalRadius >= pCache->worldMax.z)
	{
		return false;
	}

	const D3DXVECTOR3 relativeCenter = worldCenter - pCache->pos;
	D3DXVECTOR3 localTargetCenter;
	D3DXVec3TransformCoord(
		&localTargetCenter, &relativeCenter, &pCache->inverseRotation);

	const D3DXVECTOR3 localHalf(horizontalRadius, halfY, horizontalRadius);
	return !(localTargetCenter.x + localHalf.x <= pCache->minBounds.x ||
		localTargetCenter.x - localHalf.x >= pCache->maxBounds.x ||
		localTargetCenter.y + localHalf.y <= pCache->minBounds.y ||
		localTargetCenter.y - localHalf.y >= pCache->maxBounds.y ||
		localTargetCenter.z + localHalf.z <= pCache->minBounds.z ||
		localTargetCenter.z - localHalf.z >= pCache->maxBounds.z);
}

//=============================================================================
//ターゲットの大きさを含めたモデル壁のレイ判定
//中心線だけでは壁の端や細い壁をすり抜ける場合があるため、
//壁のローカル境界箱をターゲットの大きさ分だけ広げてレイ判定する。
static bool RayIntersectsObjectXBoundsForTarget(CObjectX* pWall,
	const D3DXVECTOR3& rayStart, const D3DXVECTOR3& rayEnd,
	const D3DXVECTOR3& padding, const TARGET_RAY_INFO& target,
	const D3DXVECTOR3* pCheckPosition, float* pOutDistance)
{
	if (pWall == NULL)
	{
		return false;
	}

	OBJECTX_RAY_CACHE temporaryCache;
	OBJECTX_RAY_CACHE* pCache = NULL;
	if (!GetObjectXRayCache(pWall, &pCache))
	{
		temporaryCache.pObject = pWall;
		temporaryCache.pos = pWall->GetPosition();
		temporaryCache.rot = pWall->GetRotation();
		temporaryCache.minBounds = pWall->GetMinBounds();
		temporaryCache.maxBounds = pWall->GetMaxBounds();
		D3DXMATRIX rotation;
		D3DXMatrixRotationYawPitchRoll(&rotation, temporaryCache.rot.y, temporaryCache.rot.x, temporaryCache.rot.z);
		D3DXMatrixTranspose(&temporaryCache.inverseRotation, &rotation);
		BuildObjectXWorldBounds(&temporaryCache, rotation);
		pCache = &temporaryCache;
	}

	//移動先が壁の中へ入る場合は、距離0の壁接触として扱う。
	if (pCheckPosition != NULL &&
		TargetOverlapsObjectXBounds(pCache, *pCheckPosition, target.rot, target.vtxMin, target.vtxMax))
	{
		if (pOutDistance != NULL)
		{
			*pOutDistance = 0.0f;
		}
		return true;
	}

	//ローカル境界箱を広げた分も含めて、ワールド境界箱で事前判定する。
	const float broadPadding = sqrtf(
		padding.x * padding.x + padding.y * padding.y + padding.z * padding.z);
	const D3DXVECTOR3 broadMin = pCache->worldMin - D3DXVECTOR3(broadPadding, broadPadding, broadPadding);
	const D3DXVECTOR3 broadMax = pCache->worldMax + D3DXVECTOR3(broadPadding, broadPadding, broadPadding);
	if (!RayOverlapsWorldBounds(rayStart, rayEnd, broadMin, broadMax))
	{
		return false;
	}

	const D3DXVECTOR3 relativeStart = rayStart - pCache->pos;
	const D3DXVECTOR3 relativeEnd = rayEnd - pCache->pos;
	D3DXVECTOR3 localStart, localEnd;
	D3DXVec3TransformCoord(&localStart, &relativeStart, &pCache->inverseRotation);
	D3DXVec3TransformCoord(&localEnd, &relativeEnd, &pCache->inverseRotation);

	const D3DXVECTOR3 localDirection = localEnd - localStart;
	const float start[3] = { localStart.x, localStart.y, localStart.z };
	const float direction[3] = { localDirection.x, localDirection.y, localDirection.z };
	const float minimum[3] = {
		pCache->minBounds.x - padding.x,
		pCache->minBounds.y - padding.y,
		pCache->minBounds.z - padding.z
	};
	const float maximum[3] = {
		pCache->maxBounds.x + padding.x,
		pCache->maxBounds.y + padding.y,
		pCache->maxBounds.z + padding.z
	};

	float enter = 0.0f;
	float leave = 1.0f;
	for (int axis = 0; axis < 3; ++axis)
	{
		if (fabsf(direction[axis]) < 0.0001f)
		{
			if (start[axis] < minimum[axis] || start[axis] > maximum[axis])
			{
				return false;
			}
			continue;
		}

		float first = (minimum[axis] - start[axis]) / direction[axis];
		float second = (maximum[axis] - start[axis]) / direction[axis];
		if (first > second)
		{
			const float swap = first;
			first = second;
			second = swap;
		}
		if (first > enter)
		{
			enter = first;
		}
		if (second < leave)
		{
			leave = second;
		}
		if (enter > leave)
		{
			return false;
		}
	}

	if (pOutDistance != NULL)
	{
		const D3DXVECTOR3 worldDirection = rayEnd - rayStart;
		*pOutDistance = D3DXVec3Length(&worldDirection) * enter;
	}
	return true;
}

//=============================================================================
//モデルの高さ範囲が重なるかを調べる
static bool ObjectXBoundsOverlapHeight(CObjectX* pObject, float minY, float maxY)
{
	if (pObject == NULL)
	{
		return false;
	}
	const float objectMinY = pObject->GetPosition().y + pObject->GetMinBounds().y;
	const float objectMaxY = pObject->GetPosition().y + pObject->GetMaxBounds().y;
	return maxY > objectMinY && minY < objectMaxY;
}

//=============================================================================
//キャッシュを使って高さを変えたレイ判定を行う
//高さのサンプル数と最短距離の求め方は従来の判定と同じ。
static bool RayIntersectsObjectXBoundsWithinHeightCached(OBJECTX_RAY_CACHE* pCache,
	const D3DXVECTOR3& rayStart, const D3DXVECTOR3& rayEnd,
	float minY, float maxY, float* pOutDistance)
{
	const float sampleY[5] =
	{
		minY,
		minY + (maxY - minY) * 0.25f,
		minY + (maxY - minY) * 0.5f,
		minY + (maxY - minY) * 0.75f,
		maxY
	};
	float nearest = -1.0f;
	for (int sample = 0; sample < 5; ++sample)
	{
		D3DXVECTOR3 sampleStart = rayStart;
		D3DXVECTOR3 sampleEnd = rayEnd;
		sampleStart.y = sampleY[sample];
		sampleEnd.y = sampleY[sample];
		float hitDistance = 0.0f;
		if (RayIntersectsObjectXBoundsCached(pCache, sampleStart, sampleEnd, &hitDistance) &&
			(nearest < 0.0f || hitDistance < nearest))
		{
			nearest = hitDistance;
		}
	}
	if (nearest < 0.0f)
	{
		return false;
	}
	if (pOutDistance != NULL)
	{
		*pOutDistance = nearest;
	}
	return true;
}


//=============================================================================
//ポリゴン壁情報（レイ判定に必要な分だけ）
struct POLYGON_WALL
{
	D3DXVECTOR3 pos;	//中心位置
	D3DXVECTOR3 rot;	//向き
	float fWidth;		//横幅(中心から片側の長さ。スクリプトのSIZE.xと同じ)
	float fHeight;		//高さ(中心から片側の長さ)
	D3DXMATRIX inverseRotation; //逆回転行列(複数ターゲット間で共有)
};

//=============================================================================
//シーンに配置されたポリゴン壁を取得する
static int GetPolygonWalls(POLYGON_WALL* pOut, int maxCount)
{
	CScene* pScene = CManager::GetScene();
	if (pScene == NULL)
	{
		return 0;
	}

	CWall** walls = NULL;
	int wallCount = 0;
	if (pScene->GetMode() == CScene::MODE_GAME)
	{
		walls = CGame::GetWall();			//ポリゴン壁の配列を返す関数
		wallCount = CGame::GetNumWall();	//その数を返す関数
	}
	//チュートリアルにもポリゴン壁があるなら、ここにMODE_TUTORIALの分も書く。

	// ポリゴン壁の回転行列はステージ中ほぼ変化しないため、壁ごとに保持する。
	// ターゲットが複数いても、同じ壁の行列を毎回作り直さない。
	static CWall* s_cachedSource[256] = {};
	static D3DXVECTOR3 s_cachedPos[256] = {};
	static D3DXVECTOR3 s_cachedRot[256] = {};
	static D3DXMATRIX s_cachedInverseRotation[256] = {};

	int outCount = 0;
	for (int index = 0; walls != NULL && index < wallCount && outCount < maxCount; ++index)
	{
		CWall* pSource = walls[index];
		if (pSource == NULL)
		{
			continue;
		}

		const D3DXVECTOR3 pos = pSource->GetPosition();
		const D3DXVECTOR3 rot = pSource->GetRotation();
		const int cacheIndex = outCount;
		if (s_cachedSource[cacheIndex] != pSource ||
			s_cachedPos[cacheIndex].x != pos.x || s_cachedPos[cacheIndex].y != pos.y || s_cachedPos[cacheIndex].z != pos.z ||
			s_cachedRot[cacheIndex].x != rot.x || s_cachedRot[cacheIndex].y != rot.y || s_cachedRot[cacheIndex].z != rot.z)
		{
			D3DXMATRIX rotation;
			D3DXMatrixRotationYawPitchRoll(&rotation, rot.y, rot.x, rot.z);
			D3DXMatrixTranspose(&s_cachedInverseRotation[cacheIndex], &rotation);
			s_cachedSource[cacheIndex] = pSource;
			s_cachedPos[cacheIndex] = pos;
			s_cachedRot[cacheIndex] = rot;
		}

		pOut[outCount].pos = pos;
		pOut[outCount].rot = rot;
		pOut[outCount].fWidth = pSource->GetSize().x;	//SIZE.xは中心から片側の長さ
		pOut[outCount].fHeight = pSource->GetSize().y;	//SIZE.yは中心から片側の高さ
		pOut[outCount].inverseRotation = s_cachedInverseRotation[cacheIndex];
		++outCount;
	}
	return outCount;
}

//=============================================================================
//ターゲットの移動先とポリゴン壁が重なるかを調べる
static bool TargetOverlapsPolygonWall(const POLYGON_WALL& wall,
	const D3DXVECTOR3& targetPos, const D3DXVECTOR3& targetRot,
	const D3DXVECTOR3& targetMin, const D3DXVECTOR3& targetMax)
{
	const D3DXVECTOR3 localCenter(
		(targetMin.x + targetMax.x) * 0.5f,
		(targetMin.y + targetMax.y) * 0.5f,
		(targetMin.z + targetMax.z) * 0.5f);
	const float halfX = (targetMax.x - targetMin.x) * 0.5f;
	const float halfY = (targetMax.y - targetMin.y) * 0.5f;
	const float halfZ = (targetMax.z - targetMin.z) * 0.5f;
	const float cosine = cosf(targetRot.y);
	const float sine = sinf(targetRot.y);

	const D3DXVECTOR3 worldCenter(
		targetPos.x + localCenter.x * cosine + localCenter.z * sine,
		targetPos.y + localCenter.y,
		targetPos.z - localCenter.x * sine + localCenter.z * cosine);
	const D3DXVECTOR3 relativeCenter = worldCenter - wall.pos;
	D3DXVECTOR3 localTargetCenter;
	D3DXVec3TransformCoord(&localTargetCenter, &relativeCenter, &wall.inverseRotation);

	const float horizontalRadius = sqrtf(halfX * halfX + halfZ * halfZ);
	if (fabsf(localTargetCenter.x) > wall.fWidth + horizontalRadius ||
		fabsf(localTargetCenter.z) > horizontalRadius ||
		fabsf(localTargetCenter.y) > wall.fHeight + halfY)
	{
		return false;
	}
	return true;
}

//=============================================================================
//ポリゴン壁とレイの交差判定
//壁のローカルZ=0の平面と交わるかを調べる。高さ方向は従来どおり見ない。
static bool RayIntersectsPolygonWall(const POLYGON_WALL& wall, const D3DXVECTOR3& rayStart,
	const D3DXVECTOR3& rayEnd, float* pOutDistance, float horizontalPadding = 0.0f)
{
	//逆回転行列はGetPolygonWallsでキャッシュ済み。
	const D3DXMATRIX& inverseRotation = wall.inverseRotation;

	const D3DXVECTOR3 relativeStart = rayStart - wall.pos;
	const D3DXVECTOR3 relativeEnd = rayEnd - wall.pos;
	D3DXVECTOR3 localStart, localEnd;
	D3DXVec3TransformCoord(&localStart, &relativeStart, &inverseRotation);
	D3DXVec3TransformCoord(&localEnd, &relativeEnd, &inverseRotation);
	const D3DXVECTOR3 localDirection = localEnd - localStart;

	if (fabsf(localDirection.z) < 0.0001f)
	{//レイが壁と平行
		return false;
	}

	const float t = -localStart.z / localDirection.z;
	if (t < 0.0f || t > 1.0f)
	{//線分の範囲で平面と交わらない
		return false;
	}

	const float hitX = localStart.x + localDirection.x * t;
	if (fabsf(hitX) > wall.fWidth + horizontalPadding)
	{//壁の横幅の外
		return false;
	}

	if (pOutDistance != NULL)
	{
		const D3DXVECTOR3 worldDirection = rayEnd - rayStart;
		*pOutDistance = D3DXVec3Length(&worldDirection) * t;
	}
	return true;
}

//=============================================================================
//キャッシュ済みのモデル壁判定を、他のファイルから利用するための公開関数。
bool CTargetRay::RayIntersectsObjectXBounds(CObjectX* pWall,
	const D3DXVECTOR3& rayStart, const D3DXVECTOR3& rayEnd,
	float* pOutDistance)
{
	return RayIntersectsObjectXBoundsInternal(pWall, rayStart, rayEnd, pOutDistance);
}

//=============================================================================
//左右に壁があるかを調べる
bool CTargetRay::DetectWallSides(const TARGET_RAY_INFO& target, float maxDistance, float& leftDistance, float& rightDistance)
{
	// 初期値 -1.0f は、その方向に壁が見つからなかったことを示す。
	leftDistance = -1.0f;
	rightDistance = -1.0f;
	if (!target.bEnable || maxDistance <= 0.0f)
	{
		return false;
	}

	//ターゲットの当たり判定範囲の中心から、ターゲットの向きに応じた左右へレイを伸ばす。
	D3DXVECTOR3 rayStart(
		target.pos.x + (target.vtxMin.x + target.vtxMax.x) * 0.5f,
		target.pos.y + (target.vtxMin.y + target.vtxMax.y) * 0.5f,
		target.pos.z + (target.vtxMin.z + target.vtxMax.z) * 0.5f);

	const D3DXVECTOR3 leftDir(-cosf(target.rot.y), 0.0f, sinf(target.rot.y));
	const D3DXVECTOR3 rightDir(cosf(target.rot.y), 0.0f, -sinf(target.rot.y));
	const D3DXVECTOR3 leftEnd = rayStart + leftDir * maxDistance;
	const D3DXVECTOR3 rightEnd = rayStart + rightDir * maxDistance;

	//現在のシーンが管理するモデル壁の配列から調べる。
	CObjectX** walls = NULL;
	int wallCount = 0;
	CObjectX** floors = NULL;
	int floorCount = 0;
	CScene* pScene = CManager::GetScene();
	if (pScene == NULL)
	{
		return false;
	}
	if (pScene->GetMode() == CScene::MODE_GAME)
	{
		walls = CGame::GetModelWall();
		wallCount = CGame::GetNumModelWall();
		floors = CGame::GetModelFloor();
		floorCount = CGame::GetNumModelFloor();
	}
	else if (pScene->GetMode() == CScene::MODE_TUTORIAL)
	{
		walls = CTutorial::GetObjectXWall();
		while (walls != NULL && wallCount < MAX_WALL && walls[wallCount] != NULL)
		{
			++wallCount;
		}
	}

	//各モデル壁のローカル境界箱に左右のレイ線分を当て、最短距離を保存する。
	for (int index = 0; walls != NULL && index < wallCount; ++index)
	{
		CObjectX* pWall = walls[index];
		if (pWall == NULL || pWall->GetType() != CObjectX::TYPE_WALL)
		{
			continue;
		}

		//左右2方向で同じ壁の変換情報を共有し、キャッシュ検索を1回にする。
		OBJECTX_RAY_CACHE temporaryCache;
		OBJECTX_RAY_CACHE* pCache = NULL;
		if (!GetObjectXRayCache(pWall, &pCache))
		{
			temporaryCache.pObject = pWall;
			temporaryCache.pos = pWall->GetPosition();
			temporaryCache.rot = pWall->GetRotation();
			temporaryCache.minBounds = pWall->GetMinBounds();
			temporaryCache.maxBounds = pWall->GetMaxBounds();
			D3DXMATRIX rotation;
			D3DXMatrixRotationYawPitchRoll(&rotation, temporaryCache.rot.y, temporaryCache.rot.x, temporaryCache.rot.z);
			D3DXMatrixTranspose(&temporaryCache.inverseRotation, &rotation);
			BuildObjectXWorldBounds(&temporaryCache, rotation);
			pCache = &temporaryCache;
		}

		float hitDistance = 0.0f;
		if (RayIntersectsObjectXBoundsCached(pCache, rayStart, leftEnd, &hitDistance) &&
			(leftDistance < 0.0f || hitDistance < leftDistance))
		{
			leftDistance = hitDistance;
		}
		if (RayIntersectsObjectXBoundsCached(pCache, rayStart, rightEnd, &hitDistance) &&
			(rightDistance < 0.0f || hitDistance < rightDistance))
		{
			rightDistance = hitDistance;
		}
	}

	//ポリゴン壁も同じレイで調べる。
	for (int index = 0; floors != NULL && index < floorCount; ++index)
	{
		CObjectX* pFloor = floors[index];
		if (pFloor == NULL || pFloor->GetType() != CObjectX::TYPE_FLOOR ||
			!ObjectXBoundsOverlapHeight(pFloor, target.pos.y + target.vtxMin.y, target.pos.y + target.vtxMax.y + 2.0f))
		{
			continue;
		}

		//床の左右判定でも同じ変換キャッシュを共有する。
		OBJECTX_RAY_CACHE temporaryCache;
		OBJECTX_RAY_CACHE* pCache = NULL;
		if (!GetObjectXRayCache(pFloor, &pCache))
		{
			temporaryCache.pObject = pFloor;
			temporaryCache.pos = pFloor->GetPosition();
			temporaryCache.rot = pFloor->GetRotation();
			temporaryCache.minBounds = pFloor->GetMinBounds();
			temporaryCache.maxBounds = pFloor->GetMaxBounds();
			D3DXMATRIX rotation;
			D3DXMatrixRotationYawPitchRoll(&rotation, temporaryCache.rot.y, temporaryCache.rot.x, temporaryCache.rot.z);
			D3DXMatrixTranspose(&temporaryCache.inverseRotation, &rotation);
			BuildObjectXWorldBounds(&temporaryCache, rotation);
			pCache = &temporaryCache;
		}

		float hitDistance = 0.0f;
		if (RayIntersectsObjectXBoundsWithinHeightCached(pCache, rayStart, leftEnd,
			target.pos.y + target.vtxMin.y, target.pos.y + target.vtxMax.y + 2.0f, &hitDistance) &&
			(leftDistance < 0.0f || hitDistance < leftDistance))
		{
			leftDistance = hitDistance;
		}
		if (RayIntersectsObjectXBoundsWithinHeightCached(pCache, rayStart, rightEnd,
			target.pos.y + target.vtxMin.y, target.pos.y + target.vtxMax.y + 2.0f, &hitDistance) &&
			(rightDistance < 0.0f || hitDistance < rightDistance))
		{
			rightDistance = hitDistance;
		}
	}
	POLYGON_WALL polygonWalls[256];
	const int polygonCount = GetPolygonWalls(polygonWalls, 256);
	for (int index = 0; index < polygonCount; ++index)
	{
		float hitDistance = 0.0f;
		if (RayIntersectsPolygonWall(polygonWalls[index], rayStart, leftEnd, &hitDistance) &&
			(leftDistance < 0.0f || hitDistance < leftDistance))
		{
			leftDistance = hitDistance;
		}
		if (RayIntersectsPolygonWall(polygonWalls[index], rayStart, rightEnd, &hitDistance) &&
			(rightDistance < 0.0f || hitDistance < rightDistance))
		{
			rightDistance = hitDistance;
		}
	}

	return leftDistance >= 0.0f || rightDistance >= 0.0f;
}

//=============================================================================
//指定方向の壁までの距離を調べる
float CTargetRay::DetectWallRay(const TARGET_RAY_INFO& target, const D3DXVECTOR3& dir,
	float maxDistance, const D3DXVECTOR3* pCheckPosition)
{
	if (!target.bEnable || maxDistance <= 0.0f)
	{
		return -1.0f;
	}

	const D3DXVECTOR3 rayStart(
		target.pos.x + (target.vtxMin.x + target.vtxMax.x) * 0.5f,
		target.pos.y + (target.vtxMin.y + target.vtxMax.y) * 0.5f,
		target.pos.z + (target.vtxMin.z + target.vtxMax.z) * 0.5f);
	const D3DXVECTOR3 rayEnd = rayStart + dir * maxDistance;

	//現在のシーンが管理するモデル壁の配列から調べる。
	CObjectX** walls = NULL;
	int wallCount = 0;
	CObjectX** floors = NULL;
	int floorCount = 0;
	CScene* pScene = CManager::GetScene();
	if (pScene == NULL)
	{
		return -1.0f;
	}
	if (pScene->GetMode() == CScene::MODE_GAME)
	{
		walls = CGame::GetModelWall();
		wallCount = CGame::GetNumModelWall();
		floors = CGame::GetModelFloor();
		floorCount = CGame::GetNumModelFloor();
	}
	else if (pScene->GetMode() == CScene::MODE_TUTORIAL)
	{
		walls = CTutorial::GetObjectXWall();
		while (walls != NULL && wallCount < MAX_WALL && walls[wallCount] != NULL)
		{
			++wallCount;
		}
	}

	//ターゲットの当たり判定サイズを壁側に加えて、中心線だけの判定を補う。
	const D3DXVECTOR3 targetPadding(
		TARGET_RAY_COLLISION_MODEL_W,
		(target.vtxMax.y - target.vtxMin.y) * 0.5f,
		TARGET_RAY_COLLISION_MODEL_W);

	float nearest = -1.0f;
	for (int index = 0; walls != NULL && index < wallCount; ++index)
	{
		CObjectX* pWall = walls[index];
		if (pWall == NULL || pWall->GetType() != CObjectX::TYPE_WALL)
		{
			continue;
		}

		float hitDistance = 0.0f;
		if (RayIntersectsObjectXBoundsForTarget(pWall, rayStart, rayEnd, targetPadding,
			target, pCheckPosition, &hitDistance) &&
			(nearest < 0.0f || hitDistance < nearest))
		{
			nearest = hitDistance;
		}
	}
	//ポリゴン壁も同じレイで調べ、モデル壁より近ければ更新する。
	for (int index = 0; floors != NULL && index < floorCount; ++index)
	{
		CObjectX* pFloor = floors[index];
		const float targetMinY = target.pos.y + target.vtxMin.y;
		const float targetMaxY = target.pos.y + target.vtxMax.y + 2.0f;
		if (pFloor == NULL || pFloor->GetType() != CObjectX::TYPE_FLOOR ||
			!ObjectXBoundsOverlapHeight(pFloor, targetMinY, targetMaxY))
		{
			continue;
		}

		//同じ床に対する5本の高さ判定で、変換情報の取得を繰り返さない。
		OBJECTX_RAY_CACHE temporaryCache;
		OBJECTX_RAY_CACHE* pCache = NULL;
		if (!GetObjectXRayCache(pFloor, &pCache))
		{
			temporaryCache.pObject = pFloor;
			temporaryCache.pos = pFloor->GetPosition();
			temporaryCache.rot = pFloor->GetRotation();
			temporaryCache.minBounds = pFloor->GetMinBounds();
			temporaryCache.maxBounds = pFloor->GetMaxBounds();
			D3DXMATRIX rotation;
			D3DXMatrixRotationYawPitchRoll(&rotation, temporaryCache.rot.y, temporaryCache.rot.x, temporaryCache.rot.z);
			D3DXMatrixTranspose(&temporaryCache.inverseRotation, &rotation);
			BuildObjectXWorldBounds(&temporaryCache, rotation);
			pCache = &temporaryCache;
		}

		float hitDistance = 0.0f;
		bool bHitFloor = false;
		if (pCheckPosition != NULL &&
			TargetOverlapsObjectXBounds(pCache, *pCheckPosition, target.rot, target.vtxMin, target.vtxMax))
		{
			hitDistance = 0.0f;
			bHitFloor = true;
		}
		else
		{
			bHitFloor = RayIntersectsObjectXBoundsWithinHeightCached(pCache, rayStart, rayEnd,
				targetMinY, targetMaxY, &hitDistance);
		}

		if (bHitFloor && (nearest < 0.0f || hitDistance < nearest))
		{
			nearest = hitDistance;
		}
	}
	POLYGON_WALL polygonWalls[256];
	const int polygonCount = GetPolygonWalls(polygonWalls, 256);
	for (int index = 0; index < polygonCount; ++index)
	{
		float hitDistance = 0.0f;
		bool bHitPolygon = false;
		if (pCheckPosition != NULL &&
			TargetOverlapsPolygonWall(polygonWalls[index], *pCheckPosition,
				target.rot, target.vtxMin, target.vtxMax))
		{
			hitDistance = 0.0f;
			bHitPolygon = true;
		}
		else
		{
			bHitPolygon = RayIntersectsPolygonWall(polygonWalls[index], rayStart, rayEnd,
					&hitDistance, TARGET_RAY_COLLISION_MODEL_W);
		}

		if (bHitPolygon && (nearest < 0.0f || hitDistance < nearest))
		{
			nearest = hitDistance;
		}
	}

	return nearest;
}
