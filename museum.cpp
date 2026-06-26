#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <string.h>
#include "museum.h"

int initMuseums(struct Museum museums[], int maxCount)
{
    struct Museum seed[] = {
        { 1, "Palace Relics", "Hall A - 1F", "History", "2026-06-08", "09:00-17:00", "Selected palace relics, paintings and daily-life objects.", 120, 86, 96 },
        { 2, "Dinosaur Fossils", "Hall B - 2F", "Nature", "2026-06-10", "09:30-16:30", "Large fossil skeletons and interactive science exhibits.", 100, 64, 88 },
        { 3, "Space Technology", "Hall C - 3F", "Science", "2026-06-12", "10:00-17:00", "Rocket models, satellite applications and aerospace history.", 140, 102, 91 },
        { 4, "Silk Road Echoes", "Hall D - 4F", "Culture", "2026-06-15", "09:00-17:00", "Trade, music, dance and cultural exchange along the Silk Road.", 90, 47, 84 }
    };
    int seedCount = sizeof(seed) / sizeof(seed[0]);
    int count = seedCount < maxCount ? seedCount : maxCount;

    for (int i = 0; i < count; i++)
    {
        museums[i] = seed[i];
    }

    return count;
}

int findMuseumIndexById(const struct Museum museums[], int museumCount, int id)
{
    for (int i = 0; i < museumCount; i++)
    {
        if (museums[i].id == id)
        {
            return i;
        }
    }

    return -1;
}

int searchMuseumsByKeyword(const struct Museum museums[], int museumCount, const char keyword[], int resultIndexes[], int maxResult)
{
    int count = 0;

    if (keyword == NULL || keyword[0] == '\0')
    {
        return 0;
    }

    for (int i = 0; i < museumCount && count < maxResult; i++)
    {
        if (strstr(museums[i].name, keyword) != NULL ||
            strstr(museums[i].theme, keyword) != NULL ||
            strstr(museums[i].introduction, keyword) != NULL)
        {
            resultIndexes[count] = i;
            count++;
        }
    }

    return count;
}

int getTotalRemainTickets(const struct Museum museums[], int museumCount)
{
    int total = 0;

    for (int i = 0; i < museumCount; i++)
    {
        total += museums[i].tickets;
    }

    return total;
}

void decreaseMuseumTickets(struct Museum museums[], int museumCount, int museumId, int quantity)
{
    int index = findMuseumIndexById(museums, museumCount, museumId);

    if (index >= 0 && quantity > 0 && museums[index].tickets >= quantity)
    {
        museums[index].tickets -= quantity;
    }
}

void increaseMuseumTickets(struct Museum museums[], int museumCount, int museumId, int quantity)
{
    int index = findMuseumIndexById(museums, museumCount, museumId);

    if (index >= 0 && quantity > 0)
    {
        museums[index].tickets += quantity;
        if (museums[index].tickets > museums[index].totalTickets)
        {
            museums[index].tickets = museums[index].totalTickets;
        }
    }
}

void printMuseums(const struct Museum museums[], int museumCount)
{
    printf("===== Museum List =====\n");

    for (int i = 0; i < museumCount; i++)
    {
        printf("ID: %d\n", museums[i].id);
        printf("Name: %s\n", museums[i].name);
        printf("Hall: %s\n", museums[i].hall);
        printf("Date: %s\n", museums[i].date);
        printf("Tickets: %d/%d\n", museums[i].tickets, museums[i].totalTickets);
        printf("-------------------\n");
    }
}

void printMuseumDetail(const struct Museum museums[], int museumCount, int id)
{
    int index = findMuseumIndexById(museums, museumCount, id);

    if (index < 0)
    {
        printf("Museum not found.\n");
        return;
    }

    printf("\n===== Museum Detail =====\n");
    printf("ID: %d\n", museums[index].id);
    printf("Name: %s\n", museums[index].name);
    printf("Theme: %s\n", museums[index].theme);
    printf("Hall: %s\n", museums[index].hall);
    printf("Date: %s\n", museums[index].date);
    printf("Open Time: %s\n", museums[index].openTime);
    printf("Tickets: %d/%d\n", museums[index].tickets, museums[index].totalTickets);
    printf("Introduction: %s\n", museums[index].introduction);
}
