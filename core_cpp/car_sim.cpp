#include <winsock2.h>
#include <windows.h>
#include <cmath>
#include <string>

#pragma comment(lib, "ws2_32.lib")

#define PORT 5005
#define PI 3.14159265f

// Trạng thái chiếc xe 2D
float carX = 400.0f;
float carY = 300.0f;
float carAngle = -90.0f; // Hướng lên trên
float carSpeed = 0.0f;
std::string currentCmd = "DUNG_YEN";

SOCKET udpSocket;

// Khởi tạo UDP ở chế độ Non-blocking (không làm treo khung hình game)
void InitUDP() {
    WSADATA wsaData;
    WSAStartup(MAKEWORD(2, 2), &wsaData);
    udpSocket = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);

    u_long mode = 1;
    ioctlsocket(udpSocket, FIONBIO, &mode); // Bật chế độ không chờ

    sockaddr_in serverAddr{};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_addr.s_addr = INADDR_ANY;
    serverAddr.sin_port = htons(PORT);
    bind(udpSocket, (sockaddr*)&serverAddr, sizeof(serverAddr));
}

// Đọc lệnh mới nhất từ Python gửi sang
void PollUDP() {
    char buffer[256];
    sockaddr_in clientAddr{};
    int clientLen = sizeof(clientAddr);

    // Đọc hết hàng đợi gói tin để lấy lệnh mới nhất (tránh độ trễ)
    while (true) {
        int bytes = recvfrom(udpSocket, buffer, sizeof(buffer) - 1, 0, (sockaddr*)&clientAddr, &clientLen);
        if (bytes > 0) {
            buffer[bytes] = '\0';
            currentCmd = std::string(buffer);
        } else {
            break;
        }
    }
}

// Cập nhật vật lý di chuyển của xe
void UpdatePhysics() {
    if (currentCmd == "TIEN_LEN") {
        carSpeed += 0.35f;
        if (carSpeed > 7.0f) carSpeed = 7.0f;
    } else if (currentCmd == "LUI_LAI") {
        carSpeed -= 0.35f;
        if (carSpeed < -4.0f) carSpeed = -4.0f;
    } else {
        // Ma sát làm xe tự giảm tốc mượt mà khi ngẩng đầu về vị trí cân bằng
        carSpeed *= 0.94f;
        if (std::abs(carSpeed) < 0.05f) carSpeed = 0.0f;
    }

    // Bẻ lái (chỉ bẻ lái được khi xe đang có vận tốc hoặc đứng yên xoay tại chỗ)
    if (currentCmd == "RE_TRAI") carAngle -= 3.5f;
    if (currentCmd == "RE_PHAI") carAngle += 3.5f;

    float rad = carAngle * PI / 180.0f;
    carX += std::cos(rad) * carSpeed;
    carY += std::sin(rad) * carSpeed;

    // Đi xuyên tường sang mép đối diện (màn hình 800x600)
    if (carX < 0) carX = 800;
    if (carX > 800) carX = 0;
    if (carY < 0) carY = 600;
    if (carY > 600) carY = 0;
}

// Vẽ xe và đường đua (dùng Double Buffering chống nháy hình)
void Render(HWND hwnd, HDC hdc) {
    RECT rect;
    GetClientRect(hwnd, &rect);
    int w = rect.right, h = rect.bottom;

    HDC memDC = CreateCompatibleDC(hdc);
    HBITMAP memBM = CreateCompatibleBitmap(hdc, w, h);
    SelectObject(memDC, memBM);

    // 1. Vẽ nền mặt đường tối màu
    HBRUSH bgBrush = CreateSolidBrush(RGB(30, 33, 40));
    FillRect(memDC, &rect, bgBrush);
    DeleteObject(bgBrush);

    // 2. Vẽ lưới tọa độ để dễ cảm nhận tốc độ xe
    HPEN gridPen = CreatePen(PS_SOLID, 1, RGB(50, 55, 65));
    SelectObject(memDC, gridPen);
    for (int x = 0; x < w; x += 50) { MoveToEx(memDC, x, 0, NULL); LineTo(memDC, x, h); }
    for (int y = 0; y < h; y += 50) { MoveToEx(memDC, 0, y, NULL); LineTo(memDC, w, y); }
    DeleteObject(gridPen);

    // 3. Tính toán 4 góc thân xe xoay theo góc carAngle
    float rad = carAngle * PI / 180.0f;
    float cosA = std::cos(rad), sinA = std::sin(rad);
    float len = 24.0f, wid = 13.0f; // Nửa chiều dài & rộng xe

    POINT pts[4] = {
        { (LONG)(carX + len * cosA - wid * sinA), (LONG)(carY + len * sinA + wid * cosA) }, // Đầu phải
        { (LONG)(carX + len * cosA + wid * sinA), (LONG)(carY + len * sinA - wid * cosA) }, // Đầu trái
        { (LONG)(carX - len * cosA + wid * sinA), (LONG)(carY - len * sinA - wid * cosA) }, // Đuôi trái
        { (LONG)(carX - len * cosA - wid * sinA), (LONG)(carY - len * sinA + wid * cosA) }  // Đuôi phải
    };

    // Vẽ thân xe màu xanh cyan
    HBRUSH carBrush = CreateSolidBrush(RGB(0, 200, 255));
    HPEN carPen = CreatePen(PS_SOLID, 2, RGB(255, 255, 255));
    SelectObject(memDC, carBrush);
    SelectObject(memDC, carPen);
    Polygon(memDC, pts, 4);
    DeleteObject(carBrush);
    DeleteObject(carPen);

    // Vẽ đèn pha phía trước màu vàng để phân biệt đầu xe
    HBRUSH headLight = CreateSolidBrush(RGB(255, 230, 0));
    SelectObject(memDC, headLight);
    Ellipse(memDC, pts[0].x - 4, pts[0].y - 4, pts[0].x + 4, pts[0].y + 4);
    Ellipse(memDC, pts[1].x - 4, pts[1].y - 4, pts[1].x + 4, pts[1].y + 4);
    DeleteObject(headLight);

    // 4. Hiển thị thông số HUD lên góc màn hình
    SetBkMode(memDC, TRANSPARENT);
    SetTextColor(memDC, RGB(0, 255, 150));
    std::string hud = "LENH AI: " + currentCmd + "  |  TOC DO: " + std::to_string((int)(carSpeed * 20)) + " km/h";
    TextOutA(memDC, 20, 20, hud.c_str(), hud.length());

    BitBlt(hdc, 0, 0, w, h, memDC, 0, 0, SRCCOPY);
    DeleteObject(memBM);
    DeleteDC(memDC);
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    if (uMsg == WM_DESTROY) {
        PostQuitMessage(0);
        return 0;
    }
    if (uMsg == WM_TIMER) {
        PollUDP();
        UpdatePhysics();
        InvalidateRect(hwnd, NULL, FALSE);
        return 0;
    }
    if (uMsg == WM_PAINT) {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        Render(hwnd, hdc);
        EndPaint(hwnd, &ps);
        return 0;
    }
    return DefWindowProc(hwnd, uMsg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    InitUDP();

    const char CLASS_NAME[] = "CarSimWindow";
    WNDCLASSA wc{};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = CLASS_NAME;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    RegisterClassA(&wc);

    HWND hwnd = CreateWindowExA(0, CLASS_NAME, "C++ 2D Car Simulator - Hybrid AI Controller",
                                WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU,
                                CW_USEDEFAULT, CW_USEDEFAULT, 816, 639,
                                NULL, NULL, hInstance, NULL);

    ShowWindow(hwnd, nCmdShow);
    SetTimer(hwnd, 1, 16, NULL); // Chạy mượt ở mức ~60 FPS (16ms/khung hình)

    MSG msg{};
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    closesocket(udpSocket);
    WSACleanup();
    return 0;
}
