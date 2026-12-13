//===================================================================
// 
// クライアント
// 
// Author : 眞鍋快陸
// 
//===================================================================
#ifndef _TCP_CLINENT_H_
#define _TCP_CLINENT_H_

//インクルードファイル-----------------------------------------------
#include "main.h"

//クライアントクラス-------------------------------------------------
class CClient
{
public:
	CClient();
	~CClient();

	bool Init(const char* pIPnum, int nPortNum);
	bool Init(SOCKET sock);
	int Send(char* pSendData, int nSendDataSize);
	char Recv(char* pRecvData, int nRecvDataSize);
	void Uninit(void);

	bool GetConect(void){return m_bConect;}
private:
	SOCKET m_sock;
	bool m_bConect;
};

#endif