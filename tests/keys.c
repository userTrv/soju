// Буквенные клавиши под текущей раскладкой мака. Windows на MAPVK_VK_TO_CHAR для A–Z всегда
// отвечает латиницей, какой бы ни была раскладка; Unreal Engine узнаёт по этому ответу WASD.
// Окно создаётся скрытым: без него драйвер winemac не читает раскладку.
#include <stdio.h>
#include <windows.h>

int main(void) {
    HWND w = CreateWindowExW(0, L"STATIC", L"", WS_POPUP, 0, 0, 1, 1, 0, 0, 0, 0);
    MSG m;
    while (PeekMessageW(&m, 0, 0, 0, PM_REMOVE)) DispatchMessageW(&m);
    int latin = 1;
    for (UINT vk = 'A'; vk <= 'Z'; vk++) latin &= MapVirtualKeyW(vk, MAPVK_VK_TO_CHAR) == vk;
    // скан-коды W A S D: от раскладки зависят только буквы, место клавиш — нет
    const UINT scan[4] = {0x11, 0x1e, 0x1f, 0x20};
    // буква на клавише «;» показывает, под какой раскладкой шёл тест: 003b — английская, 0416 — русская
    printf("semicolon=%04x latin=%d wasd=", MapVirtualKeyW(MapVirtualKeyW(0x27, MAPVK_VSC_TO_VK), MAPVK_VK_TO_CHAR), latin);
    for (int i = 0; i < 4; i++) printf("%c", MapVirtualKeyW(scan[i], MAPVK_VSC_TO_VK));
    printf(" chars=");
    for (int i = 0; i < 4; i++) printf("%s%04x", i ? "," : "", MapVirtualKeyW("WASD"[i], MAPVK_VK_TO_CHAR));
    printf("\n");
    DestroyWindow(w);
    return !latin;
}
