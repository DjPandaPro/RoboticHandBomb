import cv2
import mediapipe as mp
import serial
import time
import math

# =============================================
#         CONEXIÓN BLUETOOTH ESP32
# =============================================
bluetooth = serial.Serial('COM19', 115200)   # <-- CAMBIA 'COM11'
time.sleep(2)

mp_hands = mp.solutions.hands
hands = mp_hands.Hands(max_num_hands=1)
mp_draw = mp.solutions.drawing_utils

cap = cv2.VideoCapture(0)

def calc_angle(a, b, c):
    A = math.dist(b, c)
    B = math.dist(a, c)
    C = math.dist(a, b)
    try:
        angle = math.degrees(math.acos((C**2 + A**2 - B**2) / (2*C*A)))
        return max(0, min(180, int(angle)))
    except:
        return 0

def thumb_angle(lm):
    # Distancia entre tip del pulgar y base del índice (más estable)
    d = math.dist((lm[4].x, lm[4].y), (lm[5].x, lm[5].y))

    # Normaliza el rango detectado
    # Tú ajustas estos valores según tus pruebas
    d_min = 0.02   # pulgar cerrado
    d_max = 0.10   # pulgar abierto

    # Limitar para evitar errores
    d = max(d_min, min(d_max, d))

    # Mapear a 0–180°
    angle = int(180 * (d - d_min) / (d_max - d_min))
    angle = max(0, min(180, angle))

    return angle

while True:
    ret, frame = cap.read()
    frame = cv2.flip(frame, 1)
    rgb = cv2.cvtColor(frame, cv2.COLOR_BGR2RGB)
    result = hands.process(rgb)

    if result.multi_hand_landmarks:
        for hand in result.multi_hand_landmarks:
            mp_draw.draw_landmarks(frame, hand, mp_hands.HAND_CONNECTIONS)
            lm = hand.landmark

            pinky  = calc_angle((lm[17].x, lm[17].y), (lm[18].x, lm[18].y), (lm[20].x, lm[20].y))
            ring   = calc_angle((lm[13].x, lm[13].y), (lm[14].x, lm[14].y), (lm[16].x, lm[16].y))
            middle = calc_angle((lm[9].x, lm[9].y),  (lm[10].x, lm[10].y), (lm[12].x, lm[12].y))
            index  = calc_angle((lm[5].x, lm[5].y),  (lm[6].x, lm[6].y),   (lm[8].x, lm[8].y))
            thumb = thumb_angle(lm)


            # ===== Inversiones =====
            pinky  = 180 - pinky
            ring   = 180 - ring
            middle = 180 - middle
            index  = 180 - index

            # ===== Pulgar (0°–90°) =====
            thumb = int((thumb * 90) / 180)
            thumb = 90 - thumb

            # ===== Enviar por Bluetooth =====
            data = f"{pinky},{ring},{middle},{index},{thumb}\n"
            bluetooth.write(data.encode())
            print("Enviado BT:", data.strip())

    cv2.imshow("Hand Tracking", frame)
    if cv2.waitKey(1) & 0xFF == 27:
        break

cap.release()
cv2.destroyAllWindows()
bluetooth.close()
