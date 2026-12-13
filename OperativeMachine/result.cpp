//=============================================================================
// 
// リザルト[result.cpp]
// Author : 眞鍋快陸
// 
//=============================================================================
#if 1

//インクルードファイル---------------------------------------------------------
#include "manager.h"
#include "result.h"
#include "tcp_client.h"
#include "textureUI.h"
#include "color.h"
#include "debugproc.h"
#include "input.h"
#include "renderer.h"
#include "fade.h"
#include "sound.h"
#include "score.h"
#include "game.h"

//マクロ定義-------------------------------------------------------------------
#define SIZE_MINI		(D3DXVECTOR3(100.0f, 0.0f, 100.0f))
#define SIZE_NORMAL		(D3DXVECTOR3(300.0f, 0.0f, 300.0f))
#define IP				("127.0.0.1")
#define TIME_RANK_BASE (1000000000)

//静的メンバ変数宣言-----------------------------------------------------------
CTextureUI* CResult::m_pTextureUI[5] = {};
CScore* CResult::m_pScore[MAX_RANKING] = {};
HANDLE  CResult::m_hProcess = nullptr;

//=============================================================================
//コンストラクタ
CResult::CResult() :CScene(CScene::MODE_RESULT)
{
	m_bOK = false;
	m_nNewScore = 0;
	m_nNewRankIn = 0;
	m_Command = COMMAND_TYPE_NONE;
	memset(&m_nRankingScore[0], 0, sizeof(m_nRankingScore));
}

//=============================================================================
//デストラクタ
CResult::~CResult()
{
}

//=============================================================================
//初期化
void CResult::Init(void)
{
	CClient* pClient = NULL;

	//ポート番号
	int nPort = 22333;
	char cIPnum[15] = { IP };

	//②Winsockの初期化関数を実行する--------------------------------
	printf("[Winsockの初期化を実行]\n");
	WSADATA wasaData;

	//WSAStartup関数:winsockの初期化処理
	int nErr = WSAStartup(MAKEWORD(2, 2), &wasaData);

	if (nErr != 0)
	{
		//初期化に失敗した場合(※エラーメッセージを表示して終了)
		printf("\n***初期化に失敗しました。***");
	}
	else
	{
		if (pClient == NULL)
		{
			pClient = new CClient;
		}
		while (1)
		{
			if (pClient != NULL)
			{
				if (pClient->Init(cIPnum, nPort) == false)
				{
					pClient->Uninit();
					continue;
				}
				else
				{
					m_bOK = true;
					break;
				}
			}
		}
	}

	if (m_bOK == true)
	{
		m_Command = COMMAND_TYPE_SET_RANKING;
		m_nNewScore = CGame::GetClearTime();

		const int nTimeRankValue = TIME_RANK_BASE - m_nNewScore;
		int nNetworkScore = htonl(nTimeRankValue);

		unsigned char aCommand[sizeof(unsigned char) + sizeof(nNetworkScore)] = {};
		aCommand[0] = (unsigned char)m_Command;
		memcpy(&aCommand[1], &nNetworkScore, sizeof(nNetworkScore));

		//送信================================
		pClient->Send((char*)&aCommand, sizeof(aCommand));

		char aRank[10] = {};

		//受信================================
		//受信用のバイト配列
		aRank[0] = pClient->Recv(&aRank[0], sizeof(aRank));

		m_nNewRankIn = (int)aRank[0];

		if (m_nNewRankIn != 0 && m_nNewRankIn <= 5)
		{
			CSound::PlaySound_(CSound::SOUND_LABEL_RANKIN);
		}
		else
		{
			CSound::PlaySound_(CSound::SOUND_LABEL_UNRANK);
		}

		m_Command = COMMAND_TYPE_GET_RANKING;

		unsigned char cCom = {};

		cCom = (unsigned char)m_Command;

		//送信================================
		pClient->Send((char*)&cCom, sizeof(int));

		int nRankingData[MAX_RANKING] = {};
		char aRankingData[MAX_RANKING][sizeof(int)] = {};

		//受信================================
		//受信用のバイト配列
		aRankingData[0][0] = pClient->Recv(&aRankingData[0][0], sizeof(aRankingData));

		memcpy(&nRankingData[0], &aRankingData[0][0], sizeof(aRankingData));

		for (int nCntRank = 0; nCntRank < MAX_RANKING; nCntRank++)
		{
			const int nTimeRankValue = ntohl(nRankingData[nCntRank]);
			if (nTimeRankValue >= TIME_RANK_BASE - 180 && nTimeRankValue < TIME_RANK_BASE)
			{
				m_nRankingScore[nCntRank] = TIME_RANK_BASE - nTimeRankValue;
			}
			else
			{
				m_nRankingScore[nCntRank] = -1;
			}

			if (m_pScore[nCntRank] == NULL)
			{
				if (m_nNewRankIn == nCntRank + 1)
				{
					m_pScore[nCntRank] = CScore::Create(D3DXVECTOR3(1280.0f, 85.0f + (120.0f * nCntRank), 0.0f), D3DXVECTOR3(100.0f, 100.0f, 0.0f), COLOR_RED, -95, 5);
				}
				else
				{
					m_pScore[nCntRank] = CScore::Create(D3DXVECTOR3(420.0f, 85.0f + (120.0f * nCntRank), 0.0f), D3DXVECTOR3(100.0f, 100.0f, 0.0f), COLOR_NONE, -95, 5);
				}

				if (m_pScore[nCntRank] != NULL)
				{
					m_pScore[nCntRank]->SetTime(m_nRankingScore[nCntRank]);
				}
			}
		}

		if (pClient != NULL)
		{
			//終了(切断)
			pClient->Uninit();

			delete pClient;
			pClient = NULL;
		}
	}

	//ランキングUI
	CTextureUI::Create("data\\TEXTURE\\UI\\ranking_rank.png", D3DXVECTOR3(100.0f, 80.0f, 0.0f), D3DXVECTOR3(260.0f, 580.0f, 0.0f), COLOR_NONE);
}

//=============================================================================
//終了
void CResult::Uninit(void)
{
	// すべて破棄
	CObject::ReleaseAll();

	//静的ポインタ配列のクリア
	for (int nCntRank = 0; nCntRank < MAX_RANKING; nCntRank++)
	{
		m_pScore[nCntRank] = NULL;
	}

	for (int nCntUI = 0; nCntUI < 5; nCntUI++)
	{
		m_pTextureUI[nCntUI] = NULL;
	}

	//シーン遷移時にスコアをリセット
	

	CSound::StopSound();
}

//=============================================================================
//更新
void CResult::Update(void)
{
	CDebugproc* pDebug = CManager::GetDebugproc();
	CInputKeyboard* pInputKey = CManager::GetInputKeyboard();
	CInputJoypad* pInputJoy = CManager::GetInputJoypad();
	CFade* pFade = CManager::GetFade();

	for (int nCntRank = 0; nCntRank < MAX_RANKING; nCntRank++)
	{
		if (m_nNewRankIn == nCntRank + 1)
		{
			D3DXVECTOR3 pos = m_pScore[nCntRank]->GetPosition();

			if (pos.x >= 420.0f && pos.x != 420.0f)
			{
				m_pScore[nCntRank]->SetPosition(D3DXVECTOR3(pos.x - 3.0f, pos.y, pos.z));
			}
			else
			{
				pos.x = 420.0f;
				m_pScore[nCntRank]->SetPosition(D3DXVECTOR3(pos.x, pos.y, pos.z));
			}
		}
	}

	if (pInputKey->GetTrigger(DIK_RETURN) == true || pInputJoy->GetPress(JOYKEY_A))
	{

		pFade->SetFade(MODE_TITLE);
	}

	pDebug->PrintDebugProc("\n+++スコア:%d+++", m_nNewScore);
	pDebug->PrintDebugProc("\n+++ランクインした順位:%d+++", m_nNewRankIn);
	for (int nCntRank = 0; nCntRank < 5; nCntRank++)
	{
		pDebug->PrintDebugProc("\n[%d位]:%d+++", nCntRank + 1, m_nRankingScore[nCntRank]);
	}
}

//=============================================================================
//描画
void CResult::Draw(void)
{

}

//=============================================================================
//Server.exe実行用(未使用読み込みが遅い)
bool CResult::LaunchExternalExe(void)
{
	if (IsRunning())
	{
		return false; // すでに起動中
	}

	std::wstring exePath = L"data/Server.exe";
	std::vector<wchar_t> cmdBuffer(exePath.begin(), exePath.end());
	cmdBuffer.push_back(L'\0');

	STARTUPINFOW si{};
	si.cb = sizeof(si);
	PROCESS_INFORMATION pi{};

	BOOL result = ::CreateProcessW(
		nullptr,
		cmdBuffer.data(),
		nullptr,
		nullptr,
		FALSE,
		0,
		nullptr,
		nullptr,
		&si,
		&pi
	);

	if (result) {
		m_hProcess = pi.hProcess;	//プロセスハンドルを保持
		::CloseHandle(pi.hThread);  //スレッドハンドルはいらないから閉じる
		return true;
	}

	return false;
}

//=============================================================================
//exe終了関数
void CResult::StopServer(void)
 {
	if (m_hProcess != nullptr) 
{
		//プロセスが起動中であれば強制終了 (終了: 0)
		::TerminateProcess(m_hProcess, 0);

		//ハンドルを閉じて破棄
		::CloseHandle(m_hProcess);
		m_hProcess = nullptr;
	}
}

//=============================================================================
//exeの起動状態の確認
bool CResult::IsRunning(void) 
 {
	if (m_hProcess == nullptr) return false;

	// プロセスがまだ実行中かチェック
	DWORD exitCode = 0;
	if (::GetExitCodeProcess(m_hProcess, &exitCode)) 
{
		return (exitCode == STILL_ACTIVE);
	}
	return false;
}
#endif