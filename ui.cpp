#define _CRT_SECURE_NO_WARNINGS
#include <graphics.h>
#include <conio.h>
#include <stdio.h>
#include <string.h>
#include <windows.h>
#include <shellapi.h>
#include "ui.h"
#include "museum.h"
#include "booking.h"
#include "file.h" /* 提供 loadData/saveData 等持久化函数 */

#pragma comment(lib, "Shell32.lib")

static const wchar_t* FONT_NAME = L"Microsoft YaHei";
static const COLORREF COLOR_BG = RGB(247, 244, 237);
static const COLORREF COLOR_INK = RGB(37, 31, 27);
static const COLORREF COLOR_MUTED = RGB(105, 96, 88);
static const COLORREF COLOR_RED = RGB(151, 42, 39);
static const COLORREF COLOR_GREEN = RGB(48, 101, 86);
static const COLORREF COLOR_GOLD = RGB(187, 139, 54);
static const COLORREF COLOR_LINE = RGB(224, 214, 198);

/* 全局指针（由 runMuseumSystem 设置）以便在各子函数中调用 saveData 并更新内存 */
static struct User* gUsers = NULL;
static int* gUserCount = NULL;
static struct Museum* gMuseums = NULL;
static int* gMuseumCount = NULL;
static struct Booking* gBookings = NULL;
static int* gBookingCount = NULL;
static char gCurrentUser[64] = ""; /* 登录用户名，空表示未登录 */

/* UTF-8 -> wide helper */
static void utf8_to_wchar(const char* src, wchar_t* dst, int dstSize)
{
    if (!src || !dst) { if (dst) dst[0] = L'\0'; return; }
    MultiByteToWideChar(CP_UTF8, 0, src, -1, dst, dstSize);
}

// Clear the main content area below header to avoid overlapping UI elements
static void clearContentArea()
{
    setfillcolor(COLOR_BG);
    // content area roughly from y=116 to y=552
    solidrectangle(46, 116, 754, 552);
}

static void drawHeader(const wchar_t title[], const wchar_t subtitle[])
{
    setbkcolor(COLOR_BG);
    cleardevice();
    setbkmode(TRANSPARENT);

    settextcolor(COLOR_INK);
    settextstyle(34, 0, FONT_NAME);
    outtextxy(46, 30, title);

    settextcolor(COLOR_RED);
    settextstyle(17, 0, FONT_NAME);
    outtextxy(50, 82, subtitle);

    setlinecolor(COLOR_LINE);
    line(46, 112, 754, 112);
}



static void drawButton(int x, int y, int w, int h, const wchar_t text[], COLORREF color)
{
    setfillcolor(color);
    setlinecolor(color);
    solidroundrect(x, y, x + w, y + h, 10, 10);
    settextcolor(WHITE);
    settextstyle(21, 0, FONT_NAME);
    outtextxy(x + 22, y + 13, text);
}

static void drawCard(int x, int y, int w, int h)
{
    setfillcolor(WHITE);
    setlinecolor(COLOR_LINE);
    solidroundrect(x, y, x + w, y + h, 8, 8);
}

static void drawMetric(int x, int y, const wchar_t label[], int value, COLORREF color)
{
    wchar_t buffer[64];
    drawCard(x, y, 180, 92);
    settextcolor(COLOR_MUTED);
    settextstyle(16, 0, FONT_NAME);
    outtextxy(x + 18, y + 18, label);
    settextcolor(color);
    settextstyle(30, 0, FONT_NAME);
    swprintf(buffer, 64, L"%d", value);
    outtextxy(x + 18, y + 45, buffer);
}

static void pauseBack()
{
    settextcolor(COLOR_MUTED);
    settextstyle(17, 0, FONT_NAME);
    outtextxy(50, 552, L"按任意键返回");
    _getch();
}

static void openAppPage()
{
    ShellExecuteW(NULL, L"open", L"web\\index.html", NULL, NULL, SW_SHOWNORMAL);
}

/* 读取 admins.txt（管理员认证）——保留原有逻辑 */
static int readAdminFile(const char username[], const char password[])
{
    FILE* fp = fopen("admins.txt", "r");
    char line[128];

    if (!fp)
    {
        fp = fopen("admins.txt", "w");
        if (!fp) return 0;
        fprintf(fp, "admin|admin123\n");
        fclose(fp);
        return strcmp(username, "admin") == 0 && strcmp(password, "admin123") == 0;
    }

    while (fgets(line, sizeof(line), fp))
    {
        char* sep;
        char* end;
        if (line[0] == '#' || line[0] == '\n') continue;
        end = strpbrk(line, "\r\n");
        if (end) *end = '\0';
        sep = strchr(line, '|');
        if (!sep) continue;
        *sep = '\0';
        if (strcmp(username, line) == 0 && strcmp(password, sep + 1) == 0)
        {
            fclose(fp);
            return 1;
        }
    }

    fclose(fp);
    return 0;
}

/* forward declarations */
static int readAsciiInput(const wchar_t title[], const wchar_t label[], char out[], int maxLen, int password);
static void showBookingResult(int success, const wchar_t message[]);

/* 注册用户：同时更新内存并持久化（saveData） */
static void registerUser()
{
    char username[32];
    char password[32];

    if (!readAsciiInput(L"用户注册", L"用户名", username, sizeof(username), 0)) return;
    if (!readAsciiInput(L"用户注册", L"密码", password, sizeof(password), 1)) return;

    /* 检查内存中是否已有该用户 */
    if (gUsers && gUserCount)
    {
        for (int i = 0; i < *gUserCount; i++)
        {
            if (strcmp(gUsers[i].username, username) == 0)
            {
                showBookingResult(0, L"用户名已存在。");
                return;
            }
        }
    }

    /* 追加到文件 */
    FILE* fp = fopen("users.txt", "a");
    if (!fp)
    {
        showBookingResult(0, L"无法打开用户文件。");
        return;
    }
    fprintf(fp, "%s|%s\n", username, password);
    fclose(fp);

    /* 追加到内存数组并保存全部数据 */
    if (gUsers && gUserCount && *gUserCount < MAX_USERS)
    {
        strncpy(gUsers[*gUserCount].username, username, sizeof(gUsers[*gUserCount].username) - 1);
        gUsers[*gUserCount].username[sizeof(gUsers[*gUserCount].username) - 1] = '\0';
        strncpy(gUsers[*gUserCount].password, password, sizeof(gUsers[*gUserCount].password) - 1);
        gUsers[*gUserCount].password[sizeof(gUsers[*gUserCount].password) - 1] = '\0';
        (*gUserCount)++;

        /* 持久化所有数据（用户/展馆/预约） */
        if (gMuseums && gMuseumCount && gBookings && gBookingCount)
            saveData(gUsers, *gUserCount, gMuseums, *gMuseumCount, gBookings, *gBookingCount);
        else
            saveData(gUsers, *gUserCount, NULL, 0, NULL, 0);
    }

    showBookingResult(1, L"注册成功。");
}

/* 登录：登录成功则设置 gCurrentUser */
static int loginUser()
{
    while (1)
    {
        drawHeader(L"用户登录", L"按 R 注册，回车登录，Esc 取消");
        clearContentArea();
        settextcolor(COLOR_MUTED);
        settextstyle(16, 0, FONT_NAME);
        outtextxy(82, 150, L"没有账号请按 R 注册。");
        int opt = _getch();
        if (opt == 27) return 0;
        if (opt == 'r' || opt == 'R')
        {
            registerUser();
            continue;
        }

        char username[32];
        char password[32];

        if (!readAsciiInput(L"用户登录", L"用户名", username, sizeof(username), 0)) return 0;
        if (!readAsciiInput(L"用户登录", L"密码", password, sizeof(password), 1)) return 0;

        FILE* fp = fopen("users.txt", "r");
        char line[128];

        if (!fp)
        {
            fp = fopen("users.txt", "w");
            if (!fp) return 0;
            fprintf(fp, "guest|guest\n");
            fclose(fp);
            if (strcmp(username, "guest") == 0 && strcmp(password, "guest") == 0)
            {
                strncpy(gCurrentUser, username, sizeof(gCurrentUser) - 1);
                gCurrentUser[sizeof(gCurrentUser) - 1] = '\0';
                return 1;
            }
            drawHeader(L"登录失败", L"用户名或密码错误");
            settextcolor(COLOR_RED);
            settextstyle(24, 0, FONT_NAME);
            outtextxy(90, 230, L"验证失败，请重试。");
            pauseBack();
            return 0;
        }

        int found = 0;
        while (fgets(line, sizeof(line), fp))
        {
            char* sep;
            char* end;
            if (line[0] == '#' || line[0] == '\n') continue;
            end = strpbrk(line, "\r\n");
            if (end) *end = '\0';
            sep = strchr(line, '|');
            if (!sep) continue;
            *sep = '\0';
            if (strcmp(username, line) == 0 && strcmp(password, sep + 1) == 0)
            {
                found = 1;
                break;
            }
        }

        fclose(fp);

        if (found)
        {
            strncpy(gCurrentUser, username, sizeof(gCurrentUser) - 1);
            gCurrentUser[sizeof(gCurrentUser) - 1] = '\0';
            return 1;
        }

        drawHeader(L"登录失败", L"用户名或密码错误");
        settextcolor(COLOR_RED);
        settextstyle(24, 0, FONT_NAME);
        outtextxy(90, 230, L"验证失败，请重试。");
        pauseBack();
        return 0;
    }
}

static int readAsciiInput(const wchar_t title[], const wchar_t label[], char out[], int maxLen, int password)
{
    int len = 0;
    out[0] = '\0';
    wchar_t wbuf[256];
    wbuf[0] = L'\0';

    while (1)
    {
        wchar_t display[256];
        drawHeader(title, L"按回车确认，Esc 取消");
        settextcolor(COLOR_INK);
        settextstyle(22, 0, FONT_NAME);
        outtextxy(82, 190, label);

        drawCard(82, 232, 520, 58);
        if (password)
        {
            for (int i = 0; i < len && i < 250; i++) display[i] = L'*';
            display[len] = L'\0';
        }
        else
        {
            wcsncpy(display, wbuf, 255);
            display[255] = L'\0';
        }
        outtextxy(104, 248, display);

        settextcolor(COLOR_MUTED);
        settextstyle(16, 0, FONT_NAME);
        outtextxy(84, 320, L"退格删除，Esc 取消");

        int key = _getwch();
        if (key == 13)
        {
            int cb = WideCharToMultiByte(CP_UTF8, 0, wbuf, -1, out, maxLen, NULL, NULL);
            if (cb == 0) out[0] = '\0';
            return len > 0;
        }
        if (key == 27)
        {
            out[0] = '\0';
            return 0;
        }
        if (key == 8)
        {
            if (len > 0)
            {
                len--;
                wbuf[len] = L'\0';
            }
            continue;
        }

        if (key >= 32 && len < maxLen - 1 && len < 255)
        {
            wbuf[len++] = (wchar_t)key;
            wbuf[len] = L'\0';
        }
    }
}

static int loginAdmin()
{
    char username[32];
    char password[32];

    if (!readAsciiInput(L"管理员登录", L"用户名", username, sizeof(username), 0)) return 0;
    if (!readAsciiInput(L"管理员登录", L"密码", password, sizeof(password), 1)) return 0;

    if (readAdminFile(username, password)) return 1;

    drawHeader(L"登录失败", L"用户名或密码错误");
    settextcolor(COLOR_RED);
    settextstyle(24, 0, FONT_NAME);
    outtextxy(90, 230, L"管理员验证失败，请重试。");
    pauseBack();
    return 0;
}

static void showHome(struct Museum museums[], int museumCount, const struct Booking bookings[], int bookingCount)
{
    drawHeader(L"博物馆预约系统", L"EasyX 界面（中文）示例");
    clearContentArea();

    drawMetric(58, 150, L"展馆数", museumCount, COLOR_RED);
    drawMetric(258, 150, L"剩余票数", getTotalRemainTickets(museums, museumCount), COLOR_GREEN);
    drawMetric(458, 150, L"有效预约", countActiveBookings(bookings, bookingCount), COLOR_GOLD);

    settextcolor(COLOR_INK);
    settextstyle(22, 0, FONT_NAME);
    outtextxy(64, 286, L"主 菜 单");

    drawButton(82, 330, 210, 50, L"1 展馆浏览", COLOR_RED);
    drawButton(310, 330, 210, 50, L"2 演示预约", COLOR_GREEN);
    drawButton(538, 330, 210, 50, L"3 我的预约", COLOR_GOLD);
    drawButton(82, 405, 210, 50, L"4 打开网页", RGB(85, 86, 96));
    drawButton(310, 405, 210, 50, L"5 管理面板", RGB(90, 45, 111));
    drawButton(538, 405, 210, 50, L"0 退出", RGB(76, 76, 76));

    settextcolor(COLOR_MUTED);
    settextstyle(16, 0, FONT_NAME);
    outtextxy(82, 500, L"管理员可以管理展馆、票务与预约状态。");
    outtextxy(82, 520, L"按 R 注册（新用户）");
}

static void showMuseumList(const struct Museum museums[], int museumCount)
{
    drawHeader(L"展馆列表", L"查看展馆、票务与详情");
    clearContentArea();

    for (int i = 0; i < museumCount && i < 5; i++)
    {
        int y = 138 + i * 82;
        wchar_t line1[200];
        wchar_t line2[240];
        int percent = museums[i].totalTickets > 0 ? museums[i].tickets * 100 / museums[i].totalTickets : 0;

        drawCard(50, y, 704, 66);
        wchar_t nameW[128], themeW[128], hallW[128], dateW[128];
        utf8_to_wchar(museums[i].name, nameW, 128);
        utf8_to_wchar(museums[i].theme, themeW, 128);
        utf8_to_wchar(museums[i].hall, hallW, 128);
        utf8_to_wchar(museums[i].date, dateW, 128);
        swprintf(line1, 200, L"%d. %ls  |  %ls", museums[i].id, nameW, themeW);
        swprintf(line2, 240, L"%ls  %ls  余票: %d/%d  热度: %d",
                 hallW, dateW, museums[i].tickets, museums[i].totalTickets, museums[i].popularity);

        settextcolor(COLOR_INK);
        settextstyle(19, 0, FONT_NAME);
        outtextxy(72, y + 9, line1);
        settextcolor(COLOR_MUTED);
        settextstyle(16, 0, FONT_NAME);
        outtextxy(72, y + 37, line2);

        setfillcolor(percent > 30 ? COLOR_GREEN : COLOR_RED);
        solidroundrect(642, y + 18, 720, y + 46, 8, 8);
        settextcolor(WHITE);
        settextstyle(15, 0, FONT_NAME);
        outtextxy(656, y + 24, percent > 30 ? L"良好" : L"不足");
    }

    settextcolor(COLOR_RED);
    settextstyle(17, 0, FONT_NAME);
    outtextxy(50, 530, L"按 1-5 查看详情，其他键返回");
}

static void showMuseumDetail(const struct Museum museums[], int museumCount, int id)
{
    int index = findMuseumIndexById(museums, museumCount, id);
    wchar_t buffer[260];

    if (index < 0) return;

    drawHeader(L"展馆详情", L"时间、地点、票务与介绍");
    clearContentArea();
    drawCard(58, 142, 686, 360);

    settextstyle(28, 0, FONT_NAME);
    settextcolor(COLOR_RED);
    wchar_t nameW[260]; utf8_to_wchar(museums[index].name, nameW, 260);
    swprintf(buffer, 260, L"%ls", nameW);
    outtextxy(82, 168, buffer);

    settextstyle(20, 0, FONT_NAME);
    settextcolor(COLOR_INK);
    wchar_t themeW[260], hallW[260], dateW[260], openW[260], introW[260];
    utf8_to_wchar(museums[index].theme, themeW, 260);
    utf8_to_wchar(museums[index].hall, hallW, 260);
    utf8_to_wchar(museums[index].date, dateW, 260);
    utf8_to_wchar(museums[index].openTime, openW, 260);
    utf8_to_wchar(museums[index].introduction, introW, 260);
    swprintf(buffer, 260, L"主题: %ls", themeW); outtextxy(88, 225, buffer);
    swprintf(buffer, 260, L"展厅: %ls", hallW); outtextxy(88, 265, buffer);
    swprintf(buffer, 260, L"日期: %ls", dateW); outtextxy(88, 305, buffer);
    swprintf(buffer, 260, L"开放时间: %ls", openW); outtextxy(88, 345, buffer);
    swprintf(buffer, 260, L"票数: %d / %d", museums[index].tickets, museums[index].totalTickets); outtextxy(88, 385, buffer);
    swprintf(buffer, 260, L"简介: %ls", introW); outtextxy(88, 435, buffer);

    pauseBack();
}

static void handleMuseumList(const struct Museum museums[], int museumCount)
{
    showMuseumList(museums, museumCount);
    char key = _getch();
    if (key >= '1' && key <= '5') showMuseumDetail(museums, museumCount, key - '0');
}

static void showBookingResult(int success, const wchar_t message[])
{
    drawHeader(success ? L"操作成功" : L"操作失败", L"系统会校验展馆与票务可用性");
    clearContentArea();
    settextstyle(24, 0, FONT_NAME);
    settextcolor(success ? COLOR_GREEN : COLOR_RED);
    outtextxy(80, 230, message);
    pauseBack();
}

/* 演示预约（必须登录），将当前登录用户名写为 visitorName，从而 records 可以按用户名过滤 */
static void handleCreateBooking(struct Museum museums[], int museumCount, struct Booking bookings[], int* bookingCount)
{
    drawHeader(L"演示预约", L"选择展馆进行演示预约（2 人）");
    clearContentArea();

    if (!loginUser())
    {
        showBookingResult(0, L"请先登录再预约。");
        return;
    }

    settextstyle(20, 0, FONT_NAME);
    settextcolor(COLOR_INK);
    outtextxy(70, 145, L"请选择展馆 ID：");

    for (int i = 0; i < museumCount && i < 5; i++)
    {
        wchar_t buffer[180];
        wchar_t nameW[180]; utf8_to_wchar(museums[i].name, nameW, 180);
        swprintf(buffer, 180, L"%d. %ls  余票: %d", museums[i].id, nameW, museums[i].tickets);
        outtextxy(92, 192 + i * 42, buffer);
    }

    settextcolor(COLOR_MUTED);
    outtextxy(70, 430, L"按 1-5 预约 2 人，其他键返回");

    char key = _getch();
    if (key < '1' || key > '5') return;

    int museumId = key - '0';
    int ok = createBooking(bookings, bookingCount, MAX_BOOKINGS, museums, museumCount, museumId,
                           gCurrentUser[0] ? gCurrentUser : "Guest", "13800138000", 2, "2026-06-08", "09:00-10:30");

    if (ok)
    {
        decreaseMuseumTickets(museums, museumCount, museumId, 2);
        /* 立即持久化所有数据（用户/展馆/预约） */
        if (gUsers && gUserCount && gMuseums && gMuseumCount && gBookings && gBookingCount)
        {
            saveData(gUsers, *gUserCount, gMuseums, *gMuseumCount, gBookings, *gBookingCount);
        }
        showBookingResult(1, L"预约成功，已扣减票数并保存。");
    }
    else
    {
        showBookingResult(0, L"展馆不存在或余票不足或记录已满。");
    }
}

/* “我的预约”：只显示当前登录用户的预约记录 */
static void showBookingList(const struct Museum museums[], int museumCount, const struct Booking bookings[], int bookingCount)
{
    drawHeader(L"我的预约", L"仅显示当前登录账号的预约记录");
    clearContentArea();

    if (gCurrentUser[0] == '\0')
    {
        settextstyle(20, 0, FONT_NAME);
        settextcolor(COLOR_MUTED);
        outtextxy(220, 260, L"请先登录以查看个人预约记录");
        pauseBack();
        return;
    }

    int shown = 0;
    settextstyle(17, 0, FONT_NAME);

    for (int i = 0; i < bookingCount && shown < 6; i++)
    {
        if (strcmp(bookings[i].visitorName, gCurrentUser) != 0) continue;

        int y = 136 + shown * 68;
        int museumIndex = findMuseumIndexById(museums, museumCount, bookings[i].museumId);
        const char* museumName = museumIndex >= 0 ? museums[museumIndex].name : "未知展馆";
        wchar_t line1[240];
        wchar_t line2[240];

        drawCard(50, y, 704, 54);
        wchar_t codeW[64], vnameW[128], statusW[64], museumW[128], visitW[64], timeW[64];
        utf8_to_wchar(bookings[i].code, codeW, 64);
        utf8_to_wchar(bookings[i].visitorName, vnameW, 128);
        utf8_to_wchar(bookings[i].status, statusW, 64);
        utf8_to_wchar(museumName, museumW, 128);
        utf8_to_wchar(bookings[i].visitDate, visitW, 64);
        utf8_to_wchar(bookings[i].timeSlot, timeW, 64);
        swprintf(line1, 240, L"%ls  %ls  %d 人  %ls", codeW, vnameW, bookings[i].quantity, statusW);
        swprintf(line2, 240, L"%ls  %ls %ls", museumW, visitW, timeW);

        settextcolor(COLOR_INK);
        outtextxy(70, y + 7, line1);
        settextcolor(COLOR_MUTED);
        outtextxy(70, y + 31, line2);

        shown++;
    }

    if (shown == 0)
    {
        settextstyle(20, 0, FONT_NAME);
        settextcolor(COLOR_MUTED);
        outtextxy(240, 280, L"当前账号暂无预约记录。");
    }

    pauseBack();
}

/* 管理员统计（界面汉化） */
static void adminStats(const struct Museum museums[], int museumCount, const struct Booking bookings[], int bookingCount)
{
    drawHeader(L"管理员统计", L"展馆、票务与访问概览");
    clearContentArea();
    drawMetric(70, 155, L"展馆数", museumCount, COLOR_RED);
    drawMetric(290, 155, L"有效预约", countActiveBookings(bookings, bookingCount), COLOR_GREEN);
    drawMetric(510, 155, L"到访人次", countBookingPeople(bookings, bookingCount), COLOR_GOLD);
    drawMetric(70, 285, L"剩余票数", getTotalRemainTickets(museums, museumCount), RGB(90, 45, 111));
    pauseBack();
}

/* 管理端：添加展馆，支持编辑关键字段，保存后立即持久化 */
static void adminAddMuseum(struct Museum museums[], int* museumCount)
{
    if (*museumCount >= MAX_MUSEUMS)
    {
        showBookingResult(0, L"展馆数量已达上限。");
        return;
    }
    clearContentArea();

    int nextId = 1;
    for (int i = 0; i < *museumCount; i++)
    {
        if (museums[i].id >= nextId) nextId = museums[i].id + 1;
    }

    struct Museum* item = &museums[*museumCount];
    item->id = nextId;
    sprintf(item->name, "新展馆 %d", nextId);
    strcpy(item->hall, "管理员展厅");
    strcpy(item->theme, "特别展");
    strcpy(item->date, "2026-06-20");
    strcpy(item->openTime, "09:00-17:00");
    strcpy(item->introduction, "管理员创建的新展馆。");
    item->totalTickets = 80;
    item->tickets = 80;
    item->popularity = 0;

    char buffer[256];
    if (readAsciiInput(L"编辑展馆", L"名称", buffer, sizeof(buffer), 0))
    {
        strncpy(item->name, buffer, sizeof(item->name) - 1);
        item->name[sizeof(item->name) - 1] = '\0';
    }

    if (readAsciiInput(L"编辑展馆", L"展厅/位置", buffer, sizeof(buffer), 0))
    {
        strncpy(item->hall, buffer, sizeof(item->hall) - 1);
        item->hall[sizeof(item->hall) - 1] = '\0';
    }

    if (readAsciiInput(L"编辑展馆", L"日期 (YYYY-MM-DD)", buffer, sizeof(buffer), 0))
    {
        strncpy(item->date, buffer, sizeof(item->date) - 1);
        item->date[sizeof(item->date) - 1] = '\0';
    }

    if (readAsciiInput(L"编辑展馆", L"总票数 (数字)", buffer, sizeof(buffer), 0))
    {
        int total = atoi(buffer);
        if (total > 0)
        {
            item->totalTickets = total;
            item->tickets = total;
        }
    }

    (*museumCount)++;

    /* 保存修改 */
    if (gUsers && gUserCount && gMuseums && gMuseumCount && gBookings && gBookingCount)
    {
        saveData(gUsers, *gUserCount, gMuseums, *gMuseumCount, gBookings, *gBookingCount);
    }

    showBookingResult(1, L"展馆已添加并保存。");
}

/* 管理端：编辑展馆（可编辑名称、展厅、主题、日期、开放时间、简介、总票数） */
static void adminEditMuseum(struct Museum museums[], int museumCount)
{
    if (museumCount <= 0)
    {
        showBookingResult(0, L"当前无展馆可编辑。");
        return;
    }
    drawHeader(L"管理员编辑展馆", L"选择要编辑的展馆（最多显示前5条）");
    clearContentArea();
    settextcolor(COLOR_INK);
    settextstyle(20, 0, FONT_NAME);

    for (int i = 0; i < museumCount && i < 5; i++)
    {
        wchar_t buffer[200];
        swprintf(buffer, 200, L"%d. %S  余票: %d/%d", museums[i].id, museums[i].name, museums[i].tickets, museums[i].totalTickets);
        outtextxy(92, 150 + i * 42, buffer);
    }

    settextcolor(COLOR_MUTED);
    outtextxy(80, 440, L"按 1-5 选择，其他键返回");
    char key = _getch();
    if (key < '1' || key > '5') return;

    int museumId = key - '0';
    int index = findMuseumIndexById(museums, museumCount, museumId);
    if (index < 0) return;

    char buf[512];

    // Name
    strcpy(buf, museums[index].name);
    if (readAsciiInput(L"编辑展馆", L"名称（回车保留原值）", buf, sizeof(buf), 0))
    {
        strncpy(museums[index].name, buf, sizeof(museums[index].name) - 1);
        museums[index].name[sizeof(museums[index].name) - 1] = '\0';
    }

    // Hall
    strcpy(buf, museums[index].hall);
    if (readAsciiInput(L"编辑展馆", L"展厅/位置（回车保留原值）", buf, sizeof(buf), 0))
    {
        strncpy(museums[index].hall, buf, sizeof(museums[index].hall) - 1);
        museums[index].hall[sizeof(museums[index].hall) - 1] = '\0';
    }

    // Theme
    strcpy(buf, museums[index].theme);
    if (readAsciiInput(L"编辑展馆", L"主题（回车保留原值）", buf, sizeof(buf), 0))
    {
        strncpy(museums[index].theme, buf, sizeof(museums[index].theme) - 1);
        museums[index].theme[sizeof(museums[index].theme) - 1] = '\0';
    }

    // Date
    strcpy(buf, museums[index].date);
    if (readAsciiInput(L"编辑展馆", L"日期（回车保留原值）", buf, sizeof(buf), 0))
    {
        strncpy(museums[index].date, buf, sizeof(museums[index].date) - 1);
        museums[index].date[sizeof(museums[index].date) - 1] = '\0';
    }

    // Open Time
    strcpy(buf, museums[index].openTime);
    if (readAsciiInput(L"编辑展馆", L"开放时间（回车保留原值）", buf, sizeof(buf), 0))
    {
        strncpy(museums[index].openTime, buf, sizeof(museums[index].openTime) - 1);
        museums[index].openTime[sizeof(museums[index].openTime) - 1] = '\0';
    }

    // Introduction
    strcpy(buf, museums[index].introduction);
    if (readAsciiInput(L"编辑展馆", L"简介（回车保留原值）", buf, sizeof(buf), 0))
    {
        strncpy(museums[index].introduction, buf, sizeof(museums[index].introduction) - 1);
        museums[index].introduction[sizeof(museums[index].introduction) - 1] = '\0';
    }

    // Total tickets
    sprintf(buf, "%d", museums[index].totalTickets);
    if (readAsciiInput(L"编辑展馆", L"总票数（回车保留原值）", buf, sizeof(buf), 0))
    {
        int total = atoi(buf);
        if (total > 0)
        {
            museums[index].totalTickets = total;
            if (museums[index].tickets > total) museums[index].tickets = total;
        }
    }

    if (gUsers && gUserCount && gMuseums && gMuseumCount && gBookings && gBookingCount)
    {
        saveData(gUsers, *gUserCount, gMuseums, *gMuseumCount, gBookings, *gBookingCount);
    }

    showBookingResult(1, L"展馆信息已更新并保存。");
}

/* 管理端：删除展馆（软删除或硬删除），硬删除会取消相关预约 */
static void adminDeleteMuseum(struct Museum museums[], int* museumCount, struct Booking bookings[], int* bookingCount)
{
    if (*museumCount <= 0)
    {
        showBookingResult(0, L"当前无展馆可删除。");
        return;
    }
    drawHeader(L"管理员删除展馆", L"选择要删除的展馆（最多显示前5条）");
    clearContentArea();
    settextcolor(COLOR_INK);
    settextstyle(20, 0, FONT_NAME);

    for (int i = 0; i < *museumCount && i < 5; i++)
    {
        wchar_t buffer[200];
        swprintf(buffer, 200, L"%d. %S  余票: %d/%d", museums[i].id, museums[i].name, museums[i].tickets, museums[i].totalTickets);
        outtextxy(92, 150 + i * 42, buffer);
    }

    settextcolor(COLOR_MUTED);
    outtextxy(80, 440, L"按 1-5 选择，其他键返回");
    char key = _getch();
    if (key < '1' || key > '5') return;

    int museumId = key - '0';
    int index = findMuseumIndexById(museums, *museumCount, museumId);
    if (index < 0) return;

    drawHeader(L"删除方式", L"按 1 软删除（停用）  2 硬删除（彻底删除）  其他键 取消");
    char mode = _getch();
    if (mode == '1')
    {
        // soft delete: set tickets to 0 and mark date
        museums[index].tickets = 0;
        strncpy(museums[index].date, "(已停用)", sizeof(museums[index].date) - 1);
        museums[index].date[sizeof(museums[index].date) - 1] = '\0';
        if (gUsers && gUserCount && gMuseums && gMuseumCount && gBookings && gBookingCount)
        {
            saveData(gUsers, *gUserCount, gMuseums, *gMuseumCount, gBookings, *gBookingCount);
        }
        showBookingResult(1, L"展馆已停用并保存。");
        return;
    }
    else if (mode == '2')
    {
        // cancel related bookings
        for (int i = 0; i < *bookingCount; i++)
        {
            if (bookings[i].museumId == museumId && strcmp(bookings[i].status, "Valid") == 0)
            {
                strcpy(bookings[i].status, "Canceled");
            }
        }

        // remove museum by shifting
        for (int i = index; i < *museumCount - 1; i++) museums[i] = museums[i + 1];
        (*museumCount)--;

        if (gUsers && gUserCount && gMuseums && gMuseumCount && gBookings && gBookingCount)
        {
            saveData(gUsers, *gUserCount, gMuseums, *gMuseumCount, gBookings, *gBookingCount);
        }

        showBookingResult(1, L"展馆已删除，相关预约已取消。");
        return;
    }
    else
    {
        showBookingResult(0, L"已取消删除操作。");
        return;
    }
}

/* 管理端：增加票数并保存 */
static void adminAddTickets(struct Museum museums[], int museumCount)
{
    drawHeader(L"管理员添加票数", L"选择展馆并增加 20 张票");
    clearContentArea();

    settextcolor(COLOR_INK);
    settextstyle(20, 0, FONT_NAME);
    for (int i = 0; i < museumCount && i < 5; i++)
    {
        wchar_t buffer[180];
        swprintf(buffer, 180, L"%d. %S  余票: %d/%d", museums[i].id, museums[i].name, museums[i].tickets, museums[i].totalTickets);
        outtextxy(80, 155 + i * 42, buffer);
    }

    settextcolor(COLOR_MUTED);
    outtextxy(80, 440, L"按 1-5 增加票数，其他键返回");
    char key = _getch();
    if (key < '1' || key > '5') return;

    int index = findMuseumIndexById(museums, museumCount, key - '0');
    if (index < 0) return;

    museums[index].totalTickets += 20;
    museums[index].tickets += 20;

    if (gUsers && gUserCount && gMuseums && gMuseumCount && gBookings && gBookingCount)
    {
        saveData(gUsers, *gUserCount, gMuseums, *gMuseumCount, gBookings, *gBookingCount);
    }

    showBookingResult(1, L"已增加 20 张票并保存。");
}

/* 管理端：取消预约并恢复票数，保存 */
static void adminCancelBooking(struct Museum museums[], int museumCount, struct Booking bookings[], int bookingCount)
{
    if (bookingCount == 0)
    {
        showBookingResult(0, L"没有可取消的预约。");
        return;
    }
    drawHeader(L"管理员取消预约", L"取消一条有效预约并恢复票数");
    clearContentArea();

    int shown = bookingCount < 6 ? bookingCount : 6;
    for (int i = 0; i < shown; i++)
    {
        wchar_t buffer[240];
        swprintf(buffer, 240, L"%d. %S  %S  %d 人  %S", i + 1, bookings[i].code, bookings[i].visitorName, bookings[i].quantity, bookings[i].status);
        settextcolor(COLOR_INK);
        settextstyle(18, 0, FONT_NAME);
        outtextxy(74, 150 + i * 46, buffer);
    }

    settextcolor(COLOR_MUTED);
    outtextxy(74, 458, L"按 1-6 取消，其他键返回");
    char key = _getch();
    if (key < '1' || key > '6') return;

    int index = key - '1';
    if (index >= bookingCount || strcmp(bookings[index].status, "Canceled") == 0)
    {
        showBookingResult(0, L"记录缺失或已取消。");
        return;
    }

    strcpy(bookings[index].status, "Canceled");
    increaseMuseumTickets(museums, museumCount, bookings[index].museumId, bookings[index].quantity);

    if (gUsers && gUserCount && gMuseums && gMuseumCount && gBookings && gBookingCount)
    {
        saveData(gUsers, *gUserCount, gMuseums, *gMuseumCount, gBookings, *gBookingCount);
    }

    showBookingResult(1, L"预约已取消并恢复票数，已保存。");
}

static void showAdminMenu(struct Museum museums[], int* museumCount, struct Booking bookings[], int* bookingCount)
{
    if (!loginAdmin()) return;

    while (1)
    {
        drawHeader(L"管理面板", L"管理展馆资源、票务与预约状态");
        drawMetric(62, 150, L"展馆数", *museumCount, COLOR_RED);
        drawMetric(262, 150, L"预约数", *bookingCount, COLOR_GREEN);
        drawMetric(462, 150, L"剩余票数", getTotalRemainTickets(museums, *museumCount), COLOR_GOLD);

        drawButton(88, 315, 230, 50, L"1 统计", COLOR_RED);
        drawButton(350, 315, 230, 50, L"2 添加展馆", COLOR_GREEN);
        drawButton(88, 390, 230, 50, L"3 编辑展馆", COLOR_GOLD);
        drawButton(350, 390, 230, 50, L"4 删除展馆", RGB(90, 45, 111));
        drawButton(88, 465, 230, 50, L"5 增加票数", RGB(85, 86, 96));
        drawButton(350, 465, 230, 50, L"6 取消预约", RGB(76, 76, 76));
        drawButton(220, 540, 230, 50, L"0 返回", RGB(60, 60, 60));

        char key = _getch();
        if (key == '1') adminStats(museums, *museumCount, bookings, *bookingCount);
        else if (key == '2') adminAddMuseum(museums, museumCount);
        else if (key == '3') adminEditMuseum(museums, *museumCount);
        else if (key == '4') adminDeleteMuseum(museums, museumCount, bookings, bookingCount);
        else if (key == '5') adminAddTickets(museums, *museumCount);
        else if (key == '6') adminCancelBooking(museums, *museumCount, bookings, *bookingCount);
        else if (key == '0') break;
    }
}

/* 入口：现在需要传入 users 数组与计数，ui 会在变更时调用 saveData 持久化 */
void runMuseumSystem(struct User users[], int* userCount, struct Museum museums[], int* museumCount, struct Booking bookings[], int* bookingCount)
{
    /* 保存内存指针以便子函数使用 */
    gUsers = users;
    gUserCount = userCount;
    gMuseums = museums;
    gMuseumCount = museumCount;
    gBookings = bookings;
    gBookingCount = bookingCount;
    gCurrentUser[0] = '\0';

    initgraph(800, 600);
    setbkmode(TRANSPARENT);

    while (1)
    {
        showHome(museums, *museumCount, bookings, *bookingCount);
        char key = _getch();

        if (key == '1') handleMuseumList(museums, *museumCount);
        else if (key == '2') handleCreateBooking(museums, *museumCount, bookings, bookingCount);
        else if (key == '3') showBookingList(museums, *museumCount, bookings, *bookingCount);
        else if (key == '4') openAppPage();
        else if (key == '5') showAdminMenu(museums, museumCount, bookings, bookingCount);
        else if (key == 'r' || key == 'R') registerUser();
        else if (key == '0') break;
    }

    closegraph();
}
