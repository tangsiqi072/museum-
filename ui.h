#ifndef UI_H
#define UI_H

#include "common.h"

/* 现在 runMuseumSystem 接收 users 数组与计数，便于 UI 在变更时持久化数据 */
void runMuseumSystem(struct User users[], int* userCount, struct Museum museums[], int* museumCount, struct Booking bookings[], int* bookingCount);

#endif

