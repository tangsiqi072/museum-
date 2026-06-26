#ifndef MUSEUM_H
#define MUSEUM_H

#include "common.h"

int initMuseums(struct Museum museums[], int maxCount);
int findMuseumIndexById(const struct Museum museums[], int museumCount, int id);
int searchMuseumsByKeyword(const struct Museum museums[], int museumCount, const char keyword[], int resultIndexes[], int maxResult);
int getTotalRemainTickets(const struct Museum museums[], int museumCount);
void decreaseMuseumTickets(struct Museum museums[], int museumCount, int museumId, int quantity);
void increaseMuseumTickets(struct Museum museums[], int museumCount, int museumId, int quantity);
void printMuseums(const struct Museum museums[], int museumCount);
void printMuseumDetail(const struct Museum museums[], int museumCount, int id);

#endif
