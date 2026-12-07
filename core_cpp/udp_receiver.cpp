#include <winsock2.h>
#include <windows.h>
#include <cmath>
#include <string>

#pragma comment(lib, "ws2_32.lib")

#define PORT 5005
#define PI 3.14159265f

float carX = 400.0f, carY = 300.0f;
float carAngle = -90.0f, carSpeed = 0.0f;
std::string currentCmd = "DUNG_YEN";
bool headlightOn = false;

SOCKET udpSocket;

void InitUDP() {
    WSADATA wsaData;
    WSAStartup(MAKEWORD(2, 2), &wsaData);
    udpSocket = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    u_long mode = 1;
    ioctlsocket(udpSocket, FIONBIO, &mode);

    sockaddr_in serverAddr{};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_addr.s_addr = INADDR_ANY;
    serverAddr.sin_port = htons(PORT);
    bind(udpSocket, (sockaddr*)&serverAddr, sizeof(serverAddr));
}

void PollUDP() {
    char buffer[256];
    sockaddr_in clientAddr{};
    int clientLen = sizeof(clientAddr);

    while (true) {
        int bytes = recvfrom(udpSocket, buffer, sizeof(buffer) - 1, 0, (sockaddr*)&clientAddr, &clientLen);
        if (bytes > 0) {
            buffer[bytes] = '\0';
            std::string raw(buffer);
            size_t sep = raw.find('|');
            if (sep != std::string::npos) {
                currentCmd = raw.substr(0, sep);
                headlightOn = (raw.substr(sep + 1) == "1");
            }
        } else {
            break;
        }
    }
}

void UpdatePhysics() {
    if (currentCmd == "PHANH_GAP") {
        carSpeed = 0.0f;
    } else if (currentCmd == "TANG_TOC") {
        carSpeed += 0.6f;
        if (carSpeed > 13.0f) carSpeed = 13.0f;
    } else if (currentCmd == "TIEN_LEN") {
        carSpeed += 0.35f;
        if (carSpeed > 7.0f) carSpeed = 7.0f;
    } else if (currentCmd == "LUI_LAI") {
        carSpeed -= 0.35f;
        if (carSpeed < -4.0f) carSpeed = -4.0f;
    } else {
        carSpeed *= 0.94f;
        if (std::abs(carSpeed) < 0.05f) carSpeed = 0.0f;
    }

    if (currentCmd == "RE_TRAI") carAngle -= 3.5f;
    if (currentCmd == "RE_PHAI") carAngle += 3.5f;

    float rad = carAngle * PI / 180.0f;
    carX += std::cos(rad) * carSpeed;
    carY += std::sin(rad) * carSpeed;

    if (carX < 0) carX = 800; if (carX > 800) carX = 0;
    if (carY < 0) carY = 600; if (carY > 600) carY = 0;
}

void Render(HWND hwnd, HDC hdc) {
    RECT rect;
    GetClientRect(hwnd, &rect);
    int w = rect.right, h = rect.bottom;

    HDC memDC = CreateCompatibleDC(hdc);
    HBITMAP memBM = CreateCompatibleBitmap(hdc, w, h);
    SelectObject(memDC, memBM);

    HBRUSH bgBrush = CreateSolidBrush(RGB(25, 28, 34));
    FillRect(memDC, &rect, bgBrush);
    DeleteObject(bgBrush);

    HPEN gridPen = CreatePen(PS_SOLID, 1, RGB(45, 50, 60));
    SelectObject(memDC, gridPen);
    for (int x = 0; x < w; x += 50) { MoveToEx(memDC, x, 0, NULL); LineTo(memDC, x, h); }
    for (int y = 0; y < h; y += 50) { MoveToEx(memDC, 0, y, NULL); LineTo(memDC, w, y); }
    DeleteObject(gridPen);

    float rad = carAngle * PI / 180.0f;
    float cosA = std::cos(rad), sinA = std::sin(rad);
    float len = 24.0f, wid = 13.0f;

    POINT pts[4] = {
        { (LONG)(carX + len * cosA - wid * sinA), (LONG)(carY + len * sinA + wid * cosA) },
        { (LONG)(carX + len * cosA + wid * sinA), (LONG)(carY + len * sinA - wid * cosA) },
        { (LONG)(carX - len * cosA + wid * sinA), (LONG)(carY - len * sinA - wid * cosA) },
        { (LONG)(carX - len * cosA - wid * sinA), (LONG)(carY - len * sinA + wid * cosA) }
    };

    // Vẽ chùm sáng đèn pha nếu đang bật (do nháy mắt)
    if (headlightOn) {
        POINT beam[3] = {
            { (LONG)(carX + len * cosA), (LONG)(carY + len * sinA) },
            { (LONG)(carX + 160 * cosA - 55 * sinA), (LONG)(carY + 160 * sinA + 55 * cosA) },
            { (LONG)(carX + 160 * cosA + 55 * sinA), (LONG)(carY + 160 * sinA - 55 * cosA) }
        };
        HBRUSH beamBrush = CreateSolidBrush(RGB(90, 90, 40));
        HPEN beamPen = CreatePen(PS_NULL, 0, 0);
        SelectObject(memDC, beamBrush);
        SelectObject(memDC, beamPen);
        Polygon(memDC, beam, 3);
        DeleteObject(beamBrush);
        DeleteObject(beamPen);
    }

    // Đổi màu xe sang đỏ cam nếu đang bật Turbo ("TANG_TOC")
    COLORREF bodyColor = (currentCmd == "TANG_TOC") ? RGB(255, 80, 50) : RGB(0, 200, 255);
    HBRUSH carBrush = CreateSolidBrush(bodyColor);
    HPEN carPen = CreatePen(PS_SOLID, 2, RGB(255, 255, 255));
    SelectObject(memDC, carBrush);
    SelectObject(memDC, carPen);
    Polygon(memDC, pts, 4);
    DeleteObject(carBrush);
    DeleteObject(carPen);

    SetBkMode(memDC, TRANSPARENT);
    SetTextColor(memDC, RGB(0, 255, 150));
    std::string hud = "LENH: " + currentCmd + " | TOC DO: " + std::to_string((int)(carSpeed * 20)) + " km/h | DEN PHA: " + (headlightOn ? "BAT" : "TAT");
    TextOutA(memDC, 20, 20, hud.c_str(), hud.length());

    BitBlt(hdc, 0, 0, w, h, memDC, 0, 0, SRCCOPY);
    DeleteObject(memBM);
    DeleteDC(memDC);
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    if (uMsg == WM_DESTROY) { PostQuitMessage(0); return 0; }
    if (uMsg == WM_TIMER) { PollUDP(); UpdatePhysics(); InvalidateRect(hwnd, NULL, FALSE); return 0; }
    if (uMsg == WM_PAINT) { PAINTSTRUCT ps; HDC hdc = BeginPaint(hwnd, &ps); Render(hwnd, hdc); EndPaint(hwnd, &ps); return 0; }
    return DefWindowProc(hwnd, uMsg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    InitUDP();
    const char CLASS_NAME[] = "CarSimWindow";
    WNDCLASSA wc{};
    wc.lpfnWndProc = WindowProc; wc.hInstance = hInstance; wc.lpszClassName = CLASS_NAME;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    RegisterClassA(&wc);

    HWND hwnd = CreateWindowExA(0, CLASS_NAME, "C++ 2D Car Simulator - Hybrid AI", WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU,
                                CW_USEDEFAULT, CW_USEDEFAULT, 816, 639, NULL, NULL, hInstance, NULL);
    ShowWindow(hwnd, nCmdShow);
    SetTimer(hwnd, 1, 16, NULL);

    MSG msg{};
    while (GetMessage(&msg, NULL, 0, 0)) { TranslateMessage(&msg); DispatchMessage(&msg); }
    closesocket(udpSocket); WSACleanup();
    return 0;
}

