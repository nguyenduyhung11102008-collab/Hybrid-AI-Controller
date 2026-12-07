import cv2
import mediapipe as mp
import socket
import threading
import math
import time
import speech_recognition as sr

# 1. Cấu hình UDP gửi sang C++
UDP_IP = "127.0.0.1"
UDP_PORT = 5005
sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)

# Biến chia sẻ trạng thái giữa các luồng
voice_override = ""
is_running = True
headlight_on = False
blink_start_time = 0

# Hàm tính khoảng cách 2 điểm
def calc_dist(p1, p2):
    return math.hypot(p1.x - p2.x, p1.y - p2.y)

# Hàm tính chỉ số mở mắt EAR (Eye Aspect Ratio)
def get_ear(landmarks, indices):
    p1, p2, p3, p4, p5, p6 = [landmarks[i] for i in indices]
    v1 = calc_dist(p2, p6)
    v2 = calc_dist(p3, p5)
    h = calc_dist(p1, p4)
    return (v1 + v2) / (2.0 * h) if h > 0 else 0.3

# 2. Luồng chạy ngầm nhận diện giọng nói
def voice_listener():
    global voice_override, is_running
    recognizer = sr.Recognizer()
    recognizer.energy_threshold = 400
    recognizer.pause_threshold = 0.5

    with sr.Microphone() as source:
        print("=== [MICRO] Dang loc tieng on nen... ===")
        recognizer.adjust_for_ambient_noise(source, duration=1)
        print("=== [MICRO] San sang nghe: 'Tang toc', 'Dung', 'Huy' ===")

        while is_running:
            try:
                audio = recognizer.listen(source, timeout=1, phrase_time_limit=2)
                text = recognizer.recognize_google(audio, language="vi-VN").lower()
                print(f"[Giong noi]: {text}")

                if any(word in text for word in ["dừng", "rừng", "đừng", "phanh", "stop"]):
                    voice_override = "PHANH_GAP"
                elif any(word in text for word in ["tăng tốc", "nhanh", "turbo"]):
                    voice_override = "TANG_TOC"
                elif any(word in text for word in ["hủy", "bình thường", "chạy tiếp"]):
                    voice_override = ""

            except Exception:
                pass

threading.Thread(target=voice_listener, daemon=True).start()

# 3. Luồng chính xử lý Camera (Đầu + Mắt)
mp_face_mesh = mp.solutions.face_mesh
face_mesh = mp_face_mesh.FaceMesh(max_num_faces=1, refine_landmarks=True)
cap = cv2.VideoCapture(0)

# Chỉ số các điểm mốc quanh mắt trái và mắt phải trong MediaPipe
LEFT_EYE = [362, 385, 387, 263, 373, 380]
RIGHT_EYE = [33, 160, 158, 133, 153, 144]

while cap.isOpened():
    success, image = cap.read()
    if not success:
        continue

    image = cv2.flip(image, 1)
    rgb_image = cv2.cvtColor(image, cv2.COLOR_BGR2RGB)
    results = face_mesh.process(rgb_image)

    head_cmd = "DUNG_YEN"

    if results.multi_face_landmarks:
        lm = results.multi_face_landmarks[0].landmark
        
        # --- XỬ LÝ HƯỚNG ĐẦU ---
        nose = lm[1]
        if nose.x < 0.42: head_cmd = "RE_TRAI"
        elif nose.x > 0.58: head_cmd = "RE_PHAI"
        elif nose.y < 0.42: head_cmd = "TIEN_LEN"
        elif nose.y > 0.58: head_cmd = "LUI_LAI"

        # --- XỬ LÝ NHÁY MẮT (EAR) ---
        avg_ear = (get_ear(lm, LEFT_EYE) + get_ear(lm, RIGHT_EYE)) / 2.0
        if avg_ear < 0.21:  # Đang nhắm mắt
            if blink_start_time == 0:
                blink_start_time = time.time()
            elif time.time() - blink_start_time > 0.35:  # Nhắm chủ đích > 0.35s
                headlight_on = not headlight_on
                blink_start_time = time.time() + 1.0  # Chống nhảy liên tục
        else:
            blink_start_time = 0

        h, w, _ = image.shape
        cv2.circle(image, (int(nose.x * w), int(nose.y * h)), 8, (0, 255, 0), -1)

    # Hợp nhất tín hiệu (Giọng nói ưu tiên cao nhất)
    if voice_override == "PHANH_GAP":
        move_cmd = "PHANH_GAP"
    elif voice_override == "TANG_TOC" and head_cmd in ["TIEN_LEN", "DUNG_YEN"]:
        move_cmd = "TANG_TOC"
    else:
        move_cmd = head_cmd

    # Đóng gói cả lệnh lái và trạng thái đèn: Vd "TIEN_LEN|1"
    packet = f"{move_cmd}|{1 if headlight_on else 0}"
    sock.sendto(packet.encode('utf-8'), (UDP_IP, UDP_PORT))

    # Hiển thị thông số lên màn hình
    cv2.putText(image, f"LAI: {move_cmd}", (20, 40), cv2.FONT_HERSHEY_SIMPLEX, 0.85, (0, 255, 255), 2)
    cv2.putText(image, f"DEN PHA (Nhay mat): {'BAT' if headlight_on else 'TAT'}", (20, 75), cv2.FONT_HERSHEY_SIMPLEX, 0.75, (0, 255, 150), 2)
    cv2.putText(image, f"VOICE: {voice_override if voice_override else 'KHONG'}", (20, 110), cv2.FONT_HERSHEY_SIMPLEX, 0.75, (255, 180, 0), 2)

    cv2.imshow('Hybrid Multimodal Controller', image)
    if cv2.waitKey(5) & 0xFF == ord('q'):
        is_running = False
        break

cap.release()
cv2.destroyAllWindows()

