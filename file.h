#ifndef FILE_H
#define FILE_H

#include "common.h"

/* 数据加载 / 保存 */
int  loadData(struct User* users, int* userCount,
              struct Museum* museums, int* museumCount,
              struct Booking* bookings, int* bookingCount);

int  saveData(struct User* users, int userCount,
              struct Museum* museums, int museumCount,
              struct Booking* bookings, int bookingCount);

/* 备份与恢复 */
int  createBackup(void);
int  restoreBackup(void);

/* 管理员认证 */
int  loginAdmin(void);
int  logoutAdmin(int* adminLoggedIn);
int  changeAdminPassword(void);
int  addAdminAccount(void);

/* 展馆管理 */
int  addMuseum(struct Museum* museums, int* museumCount);
int  editMuseum(struct Museum* museums, int museumCount);
int  deleteMuseum(struct Museum* museums, int* museumCount,
                  struct Booking* bookings, int* bookingCount);
int  searchMuseum(struct Museum* museums, int museumCount);

/* 用户查看 */
void listAllUsers(struct User* users, int userCount);
void searchUser(struct User* users, int userCount);

/* 预约查看 */
void listAllBookings(struct Booking* bookings, int bookingCount,
                     struct Museum* museums, int museumCount);
void searchBookings(struct Booking* bookings, int bookingCount,
                    struct Museum* museums, int museumCount);
void bookingStatistics(struct Booking* bookings, int bookingCount,
                       struct Museum* museums, int museumCount);

#endif
