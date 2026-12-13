//===================================================================
// 
// オンラインランキング用ヘッダ
// 
// Author : 眞鍋快陸
// 
//===================================================================
#ifndef _PROTOCOL_RANKING_H_
#define _PROTOCOL_RANKING_H_

//インクルードファイル-----------------------------------------------
#include "main.h"

//ランキング設定・取得-----------------------------------------------
typedef enum
{
	COMMAND_TYPE_NONE = 0,
	COMMAND_TYPE_SET_RANKING,
	COMMAND_TYPE_GET_RANKING,
	COMMAND_TYPE_MAX
}COMMAND_TYPE;

#endif