# Presentador Inalámbrico con ESP32

Proyecto escolar para controlar presentaciones de PowerPoint de forma inalámbrica desde un teléfono móvil, utilizando únicamente un smartphone, un microcontrolador ESP32 configurado en modo Punto de Acceso (AP) y una PC.

## Arquitectura y Flujo de la Señal

El sistema funciona de manera totalmente local sin depender de una red Wi-Fi externa:

1. Punto de Acceso (ESP32): El ESP32 crea su propia red Wi-Fi (modo AP) a la cual se conectan tanto el teléfono como la computadora.
2. Teléfono -> ESP32: Desde el dashboard creado en la app Virtuino, se envían las órdenes al servidor del ESP32 mediante la dirección IP 192.168.4.2 en el puerto 80.
3. ESP32 -> PC: El microcontrolador recibe la instrucción y la reenvía a la computadora mediante el protocolo UDP a través del puerto 5005.
4. Control en PC (Python): Un script en Python escucha el puerto 5005 y simula las pulsaciones de teclado correspondientes para avanzar o retroceder las diapositivas en PowerPoint.

## Hardware y Requisitos

### Hardware
* Placa ESP32 (compatible con *ESP32 Dev Module* o *ESP32 Wrover Module*).
* Cable USB de datos.
* Teléfono móvil (Android/iOS) con la aplicación Virtuino instalada.
* Computadora con PowerPoint y Python 3 instalado.

### Librerías de Arduino (ESP32)
* WiFi.h (incluida en el paquete de placas ESP32)
* WiFiUdp.h (incluida en el paquete de placas ESP32)
* VirtuinoCM

### Dependencias de Python
El script en la PC utiliza los módulos estándar socket y time, además de la librería pyautogui para el control del teclado:

`bash
pip install pyautogui