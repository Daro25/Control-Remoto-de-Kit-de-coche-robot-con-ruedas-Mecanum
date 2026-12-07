# Control Remoto de Kit de Coche Robot con Ruedas Mecanum (LAFVIN)

Sistema de control inalámbrico por Bluetooth desarrollado para un kit de coche robot con ruedas Mecanum de la marca **LAFVIN**, integrado por una aplicación Android (`com.droa.kartbluetooth`) con soporte para **gamepad físico** y controles táctiles, y un firmware en **Arduino** (`carroArduino.ino`) diseñado para priorizar tracción, precisión en maniobras y respuesta inmediata en combate de sumo.

---

## Vista previa de la aplicación

| Modo Oscuro | Modo Claro |
| :---: | :---: |
| ![Modo Oscuro](screenshots/app_dark.jpeg) | ![Modo Claro](screenshots/app_light.jpeg) |

---

## Características principales

* **Control dual (Gamepad + Interfaz táctil):** Permite pilotar el kart mediante mando físico (`onGenericMotionEvent`, `onKeyDown` / `onKeyUp`) consumiendo eventos del sistema para evitar navegaciones accidentales, manteniendo un joystick táctil (`JoystickView`) y lectura de telemetría en tiempo real.
* **Marchas escalonadas (`0.4x`, `0.7x`, `1.0x`):** Modula el factor de fuerza (`force`) para alternar entre posicionamiento fino, giros medidos y empuje máximo sin perder adherencia ni generar derrapes bruscos.
* **Modo carrera / acción (`modo = 0` / `1`):** Controlable desde el botón `X` y botones superiores/gatillos (`L1`/`L2`/`R1`/`R2`) del gamepad, o desde la interfaz (`btnRun` / `wheelSelect`).
* **Protocolo serial de 4 tokens:** Envía tramas compactas con el formato `%x,y,modo,force#` (coordenadas y fuerza en punto flotante; modo en entero).
* **Control no bloqueante en Arduino:** Parsea la trama entrante, calcula el PWM escalado (rango base de `120` a `255` con apoyo de `math.h`) y aplica las máscaras de dirección sobre registros de desplazamiento `74HC595` sin bloquear el bucle principal.
* **Temas Light / Dark y diseño horizontal:** Incluye soporte para tema claro y oscuro (`themes.xml` y `values-night/themes.xml`), fuentes monoespaciadas para telemetría (`tvStatus`, `txtDatosEnv`) y fondos geométricos adaptados a orientación horizontal (`bg_geometric_light` / `bg_geometric_dark`).

---
## Uso con mando físico

Al conectar un mando físico al dispositivo Android, el control funciona de la siguiente manera:

* **Activar desplazamiento:** Presiona `X` o los ganchos superiores/gatillos para activar el desplazamiento.
* **Desplazarse o girar en el mismo lugar:** Mueve el **stick izquierdo** para dirigir el desplazamiento o girar sobre su propio eje.
* **Límite de velocidad (`1`, `2`, `3` en orden `Y`, `B`, `A`):** Los botones `Y`, `B` y `A` corresponden en ese orden a las velocidades `1`, `2` y `3`, aplicando únicamente un **límite de velocidad** máximo al movimiento.
* 
---
## Instrucciones de instalación y compilación

1. **Aplicación Android:**
   * Descomprime el archivo `KartBluetooth.zip` dentro de tu carpeta de proyectos de Android Studio (por ejemplo, `AndroidStudioProjects/`).
   * Abre el proyecto en Android Studio, espera a que finalice la sincronización de Gradle y compila/instala la aplicación (`com.droa.kartbluetooth`) en tu dispositivo Android.

2. **Firmware del robot (Arduino):**
   * Abre el archivo `carroArduino.ino` en el Arduino IDE.
   * Selecciona la placa y el puerto COM correspondientes a tu controlador, compila el código y súbelo al robot.

3. **Conexión y pruebas:**
   * Enciende el kit de coche robot LAFVIN, vincula y selecciona el módulo Bluetooth desde la aplicación y verifica la telemetría (`tvStatus` y `txtDatosEnv`) antes de realizar pruebas en pista.

---

## Arquitectura del sistema

```text
[Gamepad Físico / Pantalla Táctil]
                │
                ▼
  App Android (com.droa.kartbluetooth)
   ├─ JoystickView + Controles de marcha (1, 2, 3) y modo RUN
   ├─ Telemetría en tiempo real (X, Y, Fuerza, trama enviada)
   └─ Envío Bluetooth Serial: "%x,y,modo,force#"
                │
                ▼
     Firmware (carroArduino.ino)
   ├─ Lectura y parseo no bloqueante de trama
   ├─ Escalado de velocidad por marcha y cálculo PWM (120–255)
   └─ Salida hacia registros 74HC595 y control de motores Mecanum
