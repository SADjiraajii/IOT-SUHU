"""
Simulator perangkat (pengganti ESP32) - Tugas Materi 10
Install dulu:  pip install paho-mqtt
GANTI NIM di bawah dengan NIM kamu!
"""
import time, random
import paho.mqtt.client as mqtt

NIM = "NIM"            # <-- GANTI
BROKER = "localhost"
PORT = 1883

T_SUHU  = f"iot/{NIM}/sensor/suhu"
T_RELAY = f"iot/{NIM}/aktuator/relay"
T_PWM   = f"iot/{NIM}/aktuator/pwm"

def on_connect(client, userdata, flags, rc, properties=None):
    print("Terhubung ke broker, rc =", rc)
    client.subscribe([(T_RELAY, 0), (T_PWM, 0)])

def on_message(client, userdata, msg):
    payload = msg.payload.decode().strip()
    if msg.topic == T_RELAY:
        state = "ON" if payload.upper() == "ON" else "OFF"
        print(f"[RELAY GPIO 26] -> {state}")
    elif msg.topic == T_PWM:
        val = max(0, min(255, int(float(payload))))
        print(f"[LED PWM GPIO 2] -> {val}/255 ({val*100//255}%)")

try:
    client = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2)
except AttributeError:
    client = mqtt.Client()
client.on_connect = on_connect
client.on_message = on_message
client.connect(BROKER, PORT, 60)
client.loop_start()

suhu = 28.0
while True:
    suhu += random.uniform(-0.5, 0.5)          # simulasi DHT22
    suhu = max(20.0, min(45.0, suhu))
    client.publish(T_SUHU, f"{suhu:.1f}")
    print(f"Suhu terkirim: {suhu:.1f} C")
    time.sleep(3)                               # tiap 3 detik
