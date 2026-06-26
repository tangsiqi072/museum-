#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "booking.h"
#include "museum.h"

static void buildBookingCode(char code[], int bookingIndex)
{
    long long now = (long long)time(NULL);
    sprintf(code, "MS%lld%03d", now % 1000000, bookingIndex + 1);
}

int initBookings(struct Booking bookings[], int maxCount)
{
    for (int i = 0; i < maxCount; i++)
    {
        bookings[i].code[0] = '\0';
        bookings[i].visitorName[0] = '\0';
        bookings[i].phone[0] = '\0';
        bookings[i].museumId = 0;
        bookings[i].quantity = 0;
        bookings[i].visitDate[0] = '\0';
        bookings[i].timeSlot[0] = '\0';
        strcpy(bookings[i].status, "Empty");
    }

    return 0;
}

int createBooking(struct Booking bookings[], int* bookingCount, int maxCount, const struct Museum museums[], int museumCount, int museumId, const char visitorName[], const char phone[], int quantity, const char visitDate[], const char timeSlot[])
{
    int museumIndex = findMuseumIndexById(museums, museumCount, museumId);

    if (*bookingCount >= maxCount)
    {
        return 0;
    }

    if (museumIndex < 0 || quantity <= 0 || quantity > museums[museumIndex].tickets)
    {
        return 0;
    }

    struct Booking* item = &bookings[*bookingCount];
    buildBookingCode(item->code, *bookingCount);
    strcpy(item->visitorName, visitorName);
    strcpy(item->phone, phone);
    item->museumId = museumId;
    item->quantity = quantity;
    strcpy(item->visitDate, visitDate);
    strcpy(item->timeSlot, timeSlot);
    strcpy(item->status, "Valid");

    (*bookingCount)++;
    return 1;
}

int cancelBooking(struct Booking bookings[], int bookingCount, const char code[], int* canceledMuseumId, int* canceledQuantity)
{
    int index = findBookingIndexByCode(bookings, bookingCount, code);

    if (index < 0 || strcmp(bookings[index].status, "Canceled") == 0)
    {
        return 0;
    }

    strcpy(bookings[index].status, "Canceled");
    *canceledMuseumId = bookings[index].museumId;
    *canceledQuantity = bookings[index].quantity;
    return 1;
}

int countActiveBookings(const struct Booking bookings[], int bookingCount)
{
    int total = 0;

    for (int i = 0; i < bookingCount; i++)
    {
        if (strcmp(bookings[i].status, "Valid") == 0)
        {
            total++;
        }
    }

    return total;
}

int countBookingPeople(const struct Booking bookings[], int bookingCount)
{
    int total = 0;

    for (int i = 0; i < bookingCount; i++)
    {
        if (strcmp(bookings[i].status, "Valid") == 0)
        {
            total += bookings[i].quantity;
        }
    }

    return total;
}

int findBookingIndexByCode(const struct Booking bookings[], int bookingCount, const char code[])
{
    for (int i = 0; i < bookingCount; i++)
    {
        if (strcmp(bookings[i].code, code) == 0)
        {
            return i;
        }
    }

    return -1;
}

void printBookings(const struct Booking bookings[], int bookingCount)
{
    printf("===== Booking Records =====\n");

    if (bookingCount == 0)
    {
        printf("No booking record.\n");
        return;
    }

    for (int i = 0; i < bookingCount; i++)
    {
        printf("Code: %s\n", bookings[i].code);
        printf("Name: %s\n", bookings[i].visitorName);
        printf("Phone: %s\n", bookings[i].phone);
        printf("Museum ID: %d\n", bookings[i].museumId);
        printf("People: %d\n", bookings[i].quantity);
        printf("Date: %s %s\n", bookings[i].visitDate, bookings[i].timeSlot);
        printf("Status: %s\n", bookings[i].status);
        printf("-------------------\n");
    }
}
