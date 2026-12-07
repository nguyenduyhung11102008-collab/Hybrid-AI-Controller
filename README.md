# Hybrid-AI-Controller
A hybrid multimodal control system for drones and model vehicles, utilizing head gestures, eye movements, and voice commands!  This project is designed for those with an interest in embedded software and AI.
# 🚀 Hybrid Multimodal AI Controller (Head, Eye & Voice)

![Python](https://shields.io)
![C++](https://shields.io)
![ESP32](https://shields.io)
![License](https://shields.io)

> **Hệ thống điều khiển thiết bị phần cứng (Xe mô hình / Drone) và phần mềm giả lập theo thời gian thực bằng sự kết hợp đa phương thức: Cử chỉ đầu, Nháy mắt và Giọng nói.**

---

## 📖 Giới thiệu dự án

Dự án giải quyết bài toán tương tác người - máy không chạm (Touchless HCI) với độ trễ cực thấp bằng cách kết hợp thế mạnh của **Python** trong việc xử lý trí tuệ nhân tạo (AI/Computer Vision) và **C++** trong việc tối ưu hóa tốc độ truyền tải, lọc nhiễu tín hiệu cũng như điều khiển phần cứng nhúng.

### ✨ Tính năng nổi bật
* **Theo dõi chuyển động đầu (Head Pose Estimation):** Điều hướng tiến, lùi, rẽ trái, rẽ phải mượt mà dựa trên góc nghiêng đầu (Pitch, Yaw, Roll).
* **Nhận diện nháy mắt (Eye Aspect Ratio - EAR):** Kích hoạt các chức năng phụ trợ (bật đèn, còi hoặc phanh khẩn cấp) thông qua cử chỉ nháy mắt có chủ đích.
* **Điều khiển bằng khẩu lệnh (Voice Commands):** Nhận diện từ khóa ngoại tuyến tốc độ cao (Ví dụ: *"Tăng tốc"*, *"Dừng lại"*, *"Chế độ tự động"*).
* **Cơ chế an toàn (Fail-safe):** Tự động ngắt động cơ phần cứng nếu mất kết nối tín hiệu quá `500ms`.

---

## 🏗️ Kiến trúc hệ thống (System Architecture)

Hệ thống được thiết kế theo mô hình 3 tầng độc lập, giao tiếp với nhau qua giao thức UDP Socket tốc độ cao:
```mermaid
flowchart TD
    A["Webcam & Micro"] -->|Dữ liệu thô| B
    subgraph T1 ["Tầng 1: AI & Xử lý tín hiệu (Python)"]
        B["MediaPipe Face Mesh"] -->|Góc đầu & Mắt| D["Bộ hợp nhất dữ liệu"]
        C["Vosk / Faster-Whisper"] -->|Khẩu lệnh| D
    end
    D -->|Gói tin Byte qua UDP| E
    subgraph T2 ["Tầng 2: Điều phối & Lọc nhiễu (C++ PC)"]
        E["Bộ lọc Kalman / Low-pass"] -->|Làm mượt tín hiệu| F["Đóng gói bản tin nhị phân"]
    end
    F -->|Wi-Fi / Bluetooth Serial| G
    subgraph T3 ["Tầng 3: Phần cứng nhúng (C++ ESP32)"]
        G["Giải mã & Checksum"] --> H["Xuất xung PWM - L298N"]
        G -.->|Mất tín hiệu > 0.5s| I["Kích hoạt Fail-safe"]
    end
```


## 📂 Cấu trúc thư mục

```text
Hybrid-AI-Controller/
├── ai_python/          # Source code xử lý thị giác máy tính & nhận diện giọng nói
├── core_cpp/           # Source code C++ lọc nhiễu tín hiệu, giao tiếp UDP & giả lập 2D
├── firmware_esp32/     # Code nhúng C++ nạp cho vi điều khiển ESP32 điều khiển động cơ
├── .gitignore          # Cấu hình bỏ qua các file rác, môi trường ảo
└── README.md           # Tài liệu hướng dẫn dự án
```

---

## ⚙️ Hướng dẫn cài đặt & Chạy thử (Getting Started)

## ⚙️ Hướng dẫn cài đặt & Chạy thử (Getting Started)

### 1. Yêu cầu hệ thống
* **Hệ điều hành:** Windows 10/11.
* **Phần mềm:** Python 3.11, Trình biên dịch C++ (`MinGW / g++`).
* **Phần cứng:** Webcam và Micro tích hợp hoặc rời.

### 2. Cài đặt tầng AI (Python)
Mở Terminal tại thư mục `ai_python` và cài đặt toàn bộ thư viện qua 1 lệnh:

```bash
cd ai_python
pip install -r requirements.txt
```

### 3. Biên dịch tầng điều phối & Giả lập 2D (C++)
Mở một tab Terminal thứ hai tại thư mục `core_cpp` và biên dịch file giả lập xe:

```bash
cd core_cpp
g++ car_sim.cpp -o car_sim.exe -lws2_32 -lgdi32
```

### 4. Khởi chạy hệ thống
1. **Bật xe giả lập C++:** Chạy `.\car_sim.exe` (tại Terminal `core_cpp`).
2. **Bật bộ nhận diện AI:** Chạy `python head_tracker.py` (tại Terminal `ai_python`).

### 🎮 Bảng điều khiển đa phương thức
* **Nghiêng / Cúi / Ngẩng đầu:** Tiến, lùi, rẽ trái, rẽ phải.
* **Nhắm mắt (> 0.35 giây):** Bật / Tắt đèn pha chiếu sáng.
* **Khẩu lệnh giọng nói:**
  * *"Tăng tốc"* / *"Turbo"*: Kích hoạt tốc độ cao (xe đổi màu đỏ cam).
  * *"Dừng lại"* / *"Stop"*: Phanh khẩn cấp ngay lập tức.
  * *"Bình thường"* / *"Hủy"*: Trả quyền điều khiển về cử chỉ đầu.

---

## 🗺️ Lộ trình phát triển (Roadmap)

- [x] Khởi tạo cấu trúc dự án & Thiết kế kiến trúc 3 tầng.
- [ ] **Giai đoạn 1:** Hoàn thiện module bắt góc nghiêng đầu và nháy mắt bằng MediaPipe (`ai_python`).
- [ ] **Giai đoạn 2:** Xây dựng bộ lọc làm mượt tín hiệu và game giả lập xe 2D bằng C++ (`core_cpp`).
- [ ] **Giai đoạn 3:** Tích hợp luồng nhận diện giọng nói đa phương thức.
- [ ] **Giai đoạn 4:** Hoàn thiện firmware ESP32 và thử nghiệm thực tế trên xe mô hình (`firmware_esp32`).

---

## 👥 Nhóm phát triển (Contributors)

* **Leader  1:** [Nguyễn Duy Hưng](https://github.com/nguyenduyhung11102008-collab) 
* **Thành viên 2:** [Tris Nguyeen](https://github.com/trisnguyeen2008)

---

## 📄 Giấy phép (License)
Dự án được phân phối dưới giấy phép **MIT License**.
