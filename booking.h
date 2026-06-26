#ifndef BOOKING_H
#define BOOKING_H

#include "common.h"

int initBookings(struct Booking bookings[], int maxCount);
int createBooking(struct Booking bookings[], int* bookingCount, int maxCount, const struct Museum museums[], int museumCount, int museumId, const char visitorName[], const char phone[], int quantity, const char visitDate[], const char timeSlot[]);
int cancelBooking(struct Booking bookings[], int bookingCount, const char code[], int* canceledMuseumId, int* canceledQuantity);
int countActiveBookings(const struct Booking bookings[], int bookingCount);
int countBookingPeople(const struct Booking bookings[], int bookingCount);
int findBookingIndexByCode(const struct Booking bookings[], int bookingCount, const char code[]);
void printBookings(const struct Booking bookings[], int bookingCount);

#endif
