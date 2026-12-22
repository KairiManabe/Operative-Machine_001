//=============================================================================
//
// ターゲットのレイ判定[targetRay.h]
//
// Author : 眞鍋快陸
//
//=============================================================================
#ifndef _TARGET_RAY_H_		//2重インクルード防止
#define _TARGET_RAY_H_

//インクルードファイル---------------------------------------------------------
#include "main.h"

//前方宣言---------------------------------------------------------------------
class CObjectX;

//ターゲットのレイ判定に必要な情報---------------------------------------------
//CTargetのprivateメンバーへ直接アクセスせず、呼び出し元から必要な値だけ受け取る。
struct TARGET_RAY_INFO
{
	bool bEnable;				//ターゲットが有効か
	D3DXVECTOR3 pos;			//ターゲットの位置
	D3DXVECTOR3 rot;			//ターゲットの向き
	D3DXVECTOR3 vtxMin;		//当たり判定の最小値
	D3DXVECTOR3 vtxMax;		//当たり判定の最大値
};

//ターゲットレイ判定クラス-----------------------------------------------------
class CTargetRay
{
public:
	//左右に壁があるかを調べる。
	static bool DetectWallSides(const TARGET_RAY_INFO& target, float maxDistance,
		float& leftDistance, float& rightDistance);

	//指定方向の壁までの距離を調べる。
	static float DetectWallRay(const TARGET_RAY_INFO& target,
		const D3DXVECTOR3& dir, float maxDistance,
		const D3DXVECTOR3* pCheckPosition = NULL);

	//プレイヤーとの間に壁があるかを調べるための共通レイ判定。
	static bool RayIntersectsObjectXBounds(CObjectX* pWall,
		const D3DXVECTOR3& rayStart, const D3DXVECTOR3& rayEnd,
		float* pOutDistance);
};

#endif
