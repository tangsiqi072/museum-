#ifndef COMMON_H
#define COMMON_H

#define MAX_USERS 100
#define MAX_MUSEUMS 20
#define MAX_BOOKINGS 200
#define MAX_TEXT 128

struct User
{
    char username[20];
    char password[20];
};

struct Museum
{
    int id;
    char name[50];
    char hall[30];
    char theme[30];
    char date[30];
    char openTime[30];
    char introduction[MAX_TEXT];
    int totalTickets;
    int tickets;
    int popularity;
};

struct Booking
{
    char code[24];
    char visitorName[30];
    char phone[20];
    int museumId;
    int quantity;
    char visitDate[30];
    char timeSlot[30];
    char status[20];
};

#endif
