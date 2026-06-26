#include "common.h"
#include "common.h"
#include "file.h"
#include "museum.h"
#include "booking.h"
#include "ui.h"

// Provide inline stub implementations of loadData/saveData when the
// full file.cpp implementation is not part of the VS project.
#include "file_impl_inline.h"

int main()
{
    static struct User users[MAX_USERS];
    static struct Museum museums[MAX_MUSEUMS];
    static struct Booking bookings[MAX_BOOKINGS];
    int userCount = 0;
    int museumCount = 0;
    int bookingCount = 0;

    /* 从文件加载，如果不存在则以空数据启动 */
    loadData(users, &userCount, museums, &museumCount, bookings, &bookingCount);

    /* 注意：不要在加载后清空 bookings，否则会丢失已保存的预约记录 */
    /* initBookings(bookings, MAX_BOOKINGS); */

    /* 运行 UI，UI 会在关键操作后调用 saveData 保存 */
    runMuseumSystem(users, &userCount, museums, &museumCount, bookings, &bookingCount);

    /* 退出前再次保存以防万一 */
    saveData(users, userCount, museums, museumCount, bookings, bookingCount);

    return 0;
}
