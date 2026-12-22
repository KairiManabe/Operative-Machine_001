//=============================================================================
//
// Xオブジェクト[objectX.h]
// 
// Author : 眞鍋快陸
// 
//=============================================================================
#ifndef _OBJECTX_H_			//このマクロが定義されてなかったら
#define _OBJECTX_H_			//2重インクルード防止のマクロを定義

//インクルードファイル---------------------------------------------------------
#include "main.h"
#include "object.h"
#include "bullet.h"

//マクロ定義-------------------------------------------------------------------
#define MAX_WALL	(500)	//壁の最大数
#define MAX_FLOOR	(500)	//床の最大数
#define MAX_ITEM	(300)	//アイテムの最大数
#define MAX_CORE	(20)	//コアの最大数

//前方宣言---------------------------------------------------------------------
class CRange;		//敵の索敵範囲

//オブジェクトXクラス----------------------------------------------------------
class CObjectX :public CObject
{
public:
	CObjectX(int nPriority = 3);
	~CObjectX();

	typedef enum
	{
		TYPE_WALL = 0,	//壁
		TYPE_FLOOR,		//床
		TYPE_CEILING,	//天井
		TYPE_ITEM,		//収集アイテム
		TYPE_CORE,		//コア(破壊目標)
		TYPE_GOAL,		//ゴール多分使わない
		TYPE_VENT		//ベント専用床
	}TYPE;

	static CObjectX* Create(TYPE type, const std::string& fileName, D3DXVECTOR3 pos, D3DXVECTOR3 rot, D3DXVECTOR3 scale = D3DXVECTOR3(1.0f, 1.0f, 1.0f));

	HRESULT Init(D3DXVECTOR3 pos, D3DXVECTOR3 size);
	void Uninit(void);
	void Update(void);
	void Draw(void);
	void SetCameraTransparent(const bool bTransparent) { m_bCameraTransparent = bTransparent; }
	void SetPosition(const D3DXVECTOR3 pos);
	void SetColor(D3DXCOLOR col) { m_col = col; }

	D3DXVECTOR3 GetPosition(void) { return m_pos; }
	D3DXVECTOR3 GetRotation(void) { return m_rot; }
	D3DXVECTOR3 GetSize(void) { return m_size; }
	D3DXVECTOR3 GetMinBounds(void) const { return m_vtxMin; }
	D3DXVECTOR3 GetMaxBounds(void) const { return m_vtxMax; }
	D3DXVECTOR3 GetEnemyPos(void) { return m_enemyPos; }
	LPD3DXMESH GetMesh(void) const;			//登録済みモデルの共有メッシュを取得
	D3DXMATRIX GetWorldMatrix(void) const { return m_mtxWorld; }
	TYPE GetType(void) const { return m_type; }

	bool LandOnTop(const D3DXVECTOR3& posOld, D3DXVECTOR3* pPos, float fMoveY, float radius) const;
	bool IsPlayerOnVent(const D3DXVECTOR3& pos, float radius) const;
	bool HitBottom(const D3DXVECTOR3& posOld, D3DXVECTOR3* pPos, float fMoveY, float radius, float playerHeight) const;
	bool PushOutSide(const D3DXVECTOR3& posOld, D3DXVECTOR3* pPos, float radius, float playerHeight) const;			//足場の側面から押し戻す

	bool CollisionPlayer(void);
	bool CollisionEnemy(D3DXVECTOR3 pos, D3DXVECTOR3 size);
	bool CollisionCamera(void);
	bool CollisionBullet(CBullet* pBullet);

	static bool GetWallClim(void) { return m_bWallClim; }
private:
	int m_nIdxTexture[100];
	std::string m_pFileName;
	LPD3DXMESH m_pMesh;
	LPD3DXBUFFER m_pBuffMat;
	DWORD m_dwNumMat;
	D3DXMATRIX m_mtxWorld;

	//モデルの最小値、最大値
	D3DXVECTOR3 m_vtxMin, 
				m_vtxMax;

	D3DXVECTOR3 m_Center;		//オブジェクトの中心座標
	D3DXVECTOR3 m_pos;			//位置
	D3DXVECTOR3 m_move;			//位置
	D3DXVECTOR3 m_rot;
	D3DXVECTOR3 m_size;
	D3DXVECTOR3 m_scale;		//サイズ
	D3DXCOLOR m_col;			//色
	TYPE m_type;				//オブジェクトのタイプ
	D3DXVECTOR3 m_enemyPos;		//敵の押し出し用メモ

	bool m_bCameraTransparent;	//カメラとプレイヤーの間にある壁を透過する状態

	static bool m_bWallClim;	//壁登り状態
	static int m_wallnum;		//壁登り状態
	int m_nIdxModel;

	//アイテムの浮遊・回転アニメーション用
	D3DXVECTOR3 m_vItemBasePos;	//配置時の初期位置
	float m_fItemAnimTime;		//アニメーション時間
	float m_fItemBaseRotY;		//配置時の初期回転角度
};

#endif
