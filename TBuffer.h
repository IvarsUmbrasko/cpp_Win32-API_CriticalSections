#pragma once
#include <windows.h>

#define BUF_SIZE 100

struct TBufItem { int tu; int tk; };

class TBuffer
{
private:
	TBufItem buf[BUF_SIZE]; 
	int head;
	CRITICAL_SECTION cs;
	int maxPercentage = 50;

public:
	TBuffer();
	~TBuffer();
	void setPercentage(int percent);
	int getPercentage();
	void Draw(HDC hdc, RECT rect);
	void Put(TBufItem AItem);
	void Clear();
};
 
