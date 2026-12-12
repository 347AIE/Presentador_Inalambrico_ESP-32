# Receptor UDP del presentador ESP32
# Requisitos: pip install pyautogui
# La PC debe estar conectada a la red WiFi "Presentador" del ESP32.
#
# El script avisa al ESP32 cada 2 s ("HOLA") desde el mismo puerto 5005.
# El ESP32 guarda la IP de la PC y le manda los comandos directamente.
# Como la PC "habló primero", el firewall de Windows deja pasar la respuesta.

import socket
import time
import pyautogui

PUERTO = 5005
ESP32 = ("192.168.4.1", 4210)
INTERVALO_HOLA = 2.0

# Las flechas sirven tanto en la presentación como en el menú de diapositivas
ACCIONES = {
    "EXIT":  "esc",     # Salir de la presentación
    "MENU":  "g",       # Menú: ver todas las diapositivas
    "OK":    "enter",   # OK: abrir la diapositiva seleccionada
    "RIGHT": "right",   # Adelante: siguiente / derecha en el menú
    "LEFT":  "left",    # Atrás: anterior / izquierda en el menú
    "UP":    "up",      # Arriba en el menú
    "DOWN":  "down",    # Abajo en el menú
}

sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
sock.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
sock.setsockopt(socket.SOL_SOCKET, socket.SO_BROADCAST, 1)
sock.bind(("0.0.0.0", PUERTO))   # escucha en todas las interfaces
sock.settimeout(0.2)
print(f"Escuchando UDP en el puerto {PUERTO}... (Ctrl+C para salir)")

ultimo_hola = 0.0
avisado_error = False

try:
    while True:
        # 1) Avisar al ESP32 de que estamos aquí
        if time.time() - ultimo_hola >= INTERVALO_HOLA:
            try:
                sock.sendto(b"HOLA", ESP32)
                avisado_error = False
            except OSError as e:
                if not avisado_error:
                    print(f"No llego al ESP32 ({e}). ¿Está la PC conectada a la WiFi 'Presentador'?")
                    avisado_error = True
            ultimo_hola = time.time()

        # 2) Recibir comandos
        try:
            datos, origen = sock.recvfrom(64)
        except socket.timeout:
            continue
        except ConnectionResetError:
            # Windows lanza esto si un envío anterior no tuvo destino; se ignora
            continue

        cmd = datos.decode(errors="ignore").strip().upper()
        print(f"{origen[0]} -> {cmd}")
        tecla = ACCIONES.get(cmd)
        if tecla:
            pyautogui.press(tecla)
            print(f"  ✅ Tecla presionada: {tecla}")
        else:
            print("  ⚠️ comando desconocido")

except KeyboardInterrupt:
    print("\nCerrado."
          )