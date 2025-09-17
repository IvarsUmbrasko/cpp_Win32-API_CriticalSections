#include "TBuffer.h" 
#include <cstdio>

TBuffer::TBuffer() {
	InitializeCriticalSection(&cs);
}

TBuffer::~TBuffer() {
	DeleteCriticalSection(&cs);
}

void TBuffer::setPercentage(int percent) {
	maxPercentage = percent;
}

int TBuffer::getPercentage() {
	return maxPercentage;
}

void TBuffer::Put(TBufItem AItem) {
	EnterCriticalSection(&cs);
	buf[head] = AItem;
	head = (head + 1) % BUF_SIZE;
	LeaveCriticalSection(&cs);
}

void TBuffer::Clear() {
	EnterCriticalSection(&cs);
	for (int i = 0; i < BUF_SIZE; i++) {
		buf[i].tu = 0;
		buf[i].tk = 0;
	}
	head = 0;
	LeaveCriticalSection(&cs);
}

void TBuffer::Draw(HDC hdc, RECT rect) {
	EnterCriticalSection(&cs);
	int MaxN = BUF_SIZE - 1;
	int MaxT = maxPercentage;
	double width = rect.right - rect.left;
	double height = rect.bottom - rect.top;
	HPEN yellowPen = CreatePen(PS_SOLID, 3, RGB(255, 255, 0));
	HPEN redPen = CreatePen(PS_SOLID, 5, RGB(255, 0, 0));

	for (int i = 0; i < BUF_SIZE; i++) {
		int index = (head - i + BUF_SIZE) % BUF_SIZE;
		TBufItem item = buf[index];

		int x = width - (width / MaxN * i);
		int y_tu = height - (height / MaxT * item.tu);
		int y_tk = height - (height / MaxT * item.tk);

		SelectObject(hdc, yellowPen);
		if (i == 0) {
			MoveToEx(hdc, x, y_tu, NULL);
		}
		else {
			LineTo(hdc, x, y_tu);
		}

		SelectObject(hdc, redPen);
		if (i == 0) {
			MoveToEx(hdc, x, y_tk, NULL);
		}
		else {
			LineTo(hdc, x, y_tk);
		}
	}

	DeleteObject(yellowPen);
	DeleteObject(redPen);
	LeaveCriticalSection(&cs);
}