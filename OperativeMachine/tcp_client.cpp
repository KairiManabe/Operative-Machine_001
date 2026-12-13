//===================================================================
// 
// クライアント
// 
// Author : 眞鍋快陸
// 
//===================================================================

//インクルードファイル-----------------------------------------------
#include "tcp_client.h"

//===================================================================
//コンストラクタ
CClient::CClient()
{//クリア
	m_sock = INVALID_SOCKET;
	m_bConect = false;
}

//===================================================================
//デストラクタ
CClient::~CClient()
{
}

//===================================================================
//初期化(接続)
bool CClient::Init(const char* pIPnum, int nPortNum)
{
	//③ソケット作成---------------------------------------------
	printf("\n[通信用のソケットを作成]\n");

	//socket関数:ソケットを作成する[接続用のソケット作成]
	//※サーバーは接続受付用、クライアントは通信用で用途が少し違う
	m_sock = socket(AF_INET, SOCK_STREAM, 0);

	if (m_sock == INVALID_SOCKET)
	{
		//ソケットの作成に失敗エラーメッセージを表示して終了
		printf("\n***ソケットの作成に失敗しました。***");
		return false;
	}
	else
	{
		//sockaddr_in:接続先を指定する構造体
		struct sockaddr_in addr;
		addr.sin_family = AF_INET;

		//接続を先ポート番号を指定(22333[※すでにPCで使っている番号だと失敗する])
		addr.sin_port = htons(nPortNum);
		addr.sin_addr.S_un.S_addr = inet_addr(pIPnum);

		//⑤サーバーに接続する-----------------------------------
		//connect関数:サーバーに接続する
		//[connect(ソケットディスクリプタ,接続先,接続先サイズ);返り値が0なら接続成功]
		if (connect(m_sock, (struct  sockaddr*)&addr, sizeof(addr)) != 0)
		{
			return false;
		}
		else
		{//接続成功
			return true;
		}
	}
}

//===================================================================
//初期化(接続)
bool CClient::Init(SOCKET sock)
{
	//接続済みソケットをメンバ変数に設定
	m_sock = sock;
	return true;
}

//===================================================================
//データを送信
int CClient::Send(char* pSendData, int nSendDataSize)
{
	if (m_sock == INVALID_SOCKET)
	{
		return 0;
	}

	//送信処理
	int nSendByte = 0;

	//send関数;データを送信する
	//[send(ソケットディスクリプタ,送信データのアドレス,送信バイト数,フラグ);]
	nSendByte = send(m_sock, pSendData, nSendDataSize, 0);

	return nSendByte;
}

//===================================================================
//データを受信
char CClient::Recv(char* pRecvData, int nRecvDataSize)
{
	size_t recv_size = -1;
	int nRecvData = 0;
	int nTypeData = 0;

	//接続済みかチェック
	if (m_sock == INVALID_SOCKET)
	{
		return 0;
	}

	//受信処理
	int nRecvByte = recv(m_sock, &pRecvData[0], nRecvDataSize, 0);

	if (nRecvByte <= 0)
	{
		Uninit();

		m_bConect = true;
	}
	return *pRecvData;
}

//===================================================================
//終了(切断)
void CClient::Uninit(void)
{
	if (m_sock == INVALID_SOCKET)
	{
		return;
	}
	//⑦接続を切断する---------------------------------------
	//サーバーとの接続を閉じる
	//クライアントは通信用のソケットディスクリプタしか使わない
	closesocket(m_sock);

	m_sock = INVALID_SOCKET;
}