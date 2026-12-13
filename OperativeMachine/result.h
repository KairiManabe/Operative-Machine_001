//=============================================================================
// 
// リザルト[result.h]
// Author : 眞鍋快陸
// 
//=============================================================================
#ifndef _RESULT_H_					//このマクロが定義されてなかったら
#define _RESULT_H_					//2重インクルード防止のマクロを定義

//インクルードファイル---------------------------------------------------------
#include "scene.h"
#include "main.h"
#include "protocol_ranking.h"
#include <vector>

//マクロ定義-------------------------------------------------------------------
#define MAX_RANKING		(5)		//ランキング順位数

//前方宣言---------------------------------------------------------------------
class CTextureUI;		//UI
class CScore;			//スコア

//タイトルクラス---------------------------------------------------------------
class CResult : public CScene
{
public:
	CResult();
	~CResult();

	void Init(void);
	void Uninit(void);
	void Update(void);
	void Draw(void);

	static bool LaunchExternalExe(void);
	static void StopServer(void);
	static bool IsRunning(void);
private:
	static CTextureUI* m_pTextureUI[5];
	static CScore* m_pScore[MAX_RANKING];
	bool m_bOK;				//正常にサーバーに接続できていたら
	int m_nNewScore;		//新しいスコアを保持
	int m_nNewRankIn;		//新しいスコアがランクインしたランク
	COMMAND_TYPE m_Command;
	int m_nRankingScore[MAX_RANKING];	//取得したランキング

	static HANDLE m_hProcess;		//サーバーのプロセスハンドル
};

#endif
