# Logger de Sensores ESP32 / ESP8266 a Supabase (Directo y Sin Servidor)

Este proyecto permite a un microcontrolador **ESP32** o **ESP8266** leer un sensor de temperatura y humedad físico (DHT11/DHT22) y enviar las lecturas **directamente a una base de datos PostgreSQL en Supabase** utilizando HTTPS REST API y formato JSON. 

El proyecto está diseñado con fines didácticos, demostrando cómo conectar dispositivos IoT a servicios en la nube modernos de manera directa, asíncrona y segura.

---

## 🚀 Arquitectura del Proyecto

```
[ Sensor DHT ] 
      │ (Lectura Física)
      ▼
[ ESP32 / ESP8266 ] 
      │ (Petición HTTPS POST + JSON)
      ▼
[ Supabase (API REST) ] ➔ [ Base de Datos PostgreSQL ]
```

A diferencia de las arquitecturas tradicionales que requieren de un servidor intermedio (como Node.js o Python) para interactuar con la base de datos, este diseño aprovecha la API REST expuesta por Supabase sobre HTTPS. El microcontrolador se encarga de la serialización en JSON y del cifrado de la conexión.

---

## 🔌 Conexión de Hardware

Conecta el pin de datos (Data) de tu sensor DHT al microcontrolador de acuerdo con la placa que estés utilizando:

| Microcontrolador | Pin del Sensor | Pin en el Chip (GPIO) | Detalle en Placa |
| :--- | :--- | :--- | :--- |
| **ESP32** | Data | **GPIO 22** | Marcado como `D22` o `TX0`/`SCL` |
| **ESP8266** | Data | **GPIO 12** | Marcado como `D6` (en placas NodeMCU) |
| **Cualquiera** | VCC | **3.3V o 5V** | Depende del voltaje de tu sensor |
| **Cualquiera** | GND | **GND** | Tierra común |

*Nota: Si utilizas el sensor DHT suelto (no montado en una plaqueta PCB con circuito de soporte), es necesario soldar/conectar una resistencia pull-up de 4.7kΩ a 10kΩ entre las líneas VCC y Data.*

---

## 🛠️ Conceptos Clave Implementados en el Código

El código fuente contiene tres pilares fundamentales que sirven como conceptos de estudio para los estudiantes:

### 1. Compilación Condicional (Código Multiplataforma)
El código utiliza directivas de preprocesamiento de C++ (`#if defined`) para detectar qué placa se está utilizando durante la compilación. Esto permite compilar el mismo archivo `.ino` para ESP32 o ESP8266 sin necesidad de modificar librerías manualmente:
```cpp
#if defined(ESP8266)
  #include <ESP8266WiFi.h>
  #include <ESP8266HTTPClient.h>
  #define DHTPIN 12
#elif defined(ESP32)
  #include <WiFi.h>
  #include <HTTPClient.h>
  #define DHTPIN 22
#endif
```

### 2. Temporizadores no Bloqueantes (`millis()`)
En lugar de congelar el procesador con la función `delay(15000)`, el bucle principal evalúa la diferencia de tiempo utilizando la función `millis()`. Esto mantiene al microcontrolador libre y receptivo en todo momento para leer otros sensores, responder a interrupciones o controlar actuadores en tiempo real.

### 3. Conexiones HTTPS Seguras y Livianas
*   **`client.setInsecure()`**: Habilita el cifrado HTTPS de forma óptima para microcontroladores. Evita tener que cargar manualmente el certificado raíz (CA root certificate) de Supabase en la memoria flash, ahorrando memoria RAM crítica en el ESP8266 y previniendo caídas cuando los certificados del servidor se actualicen.
*   **Cabecera `Prefer: return=minimal`**: Le indica a la base de datos de Supabase que no envíe de vuelta los datos que acabamos de registrar en la respuesta HTTP. Esto reduce drásticamente el tamaño del paquete recibido por el chip, acelerando la transacción y ahorrando ancho de banda.

---

## 📂 Estructura de Archivos del Repositorio

*   `esp_supabase_logger.ino`: Archivo principal de Arduino con el bucle y la lógica de transmisión de datos.
*   `config.h`: Archivo de configuración central. Aquí debes ingresar los datos de tu red Wi-Fi y tus llaves de acceso a Supabase.
*   `supabase_setup.sql`: Código SQL para crear la tabla de sensores y activar las políticas de seguridad.

---

## ⚙️ Guía de Configuración Paso a Paso

### 1. Configurar Supabase (Base de Datos)
1. Inicia sesión en [Supabase](https://supabase.com) y entra a tu proyecto.
2. Abre la consola de **SQL Editor** en el menú lateral izquierdo.
3. Haz clic en **New query** (Nueva consulta), pega el código que está en `supabase_setup.sql` y presiona **Run**.
4. Esto creará la tabla `sensor_data` y habilitará **RLS (Row Level Security)**. Esta configuración de seguridad es muy importante: permite que tu microcontrolador inserte datos usando la clave pública, pero impide que cualquiera pueda leerlos o modificarlos desde fuera.

### 2. Configurar el Entorno en Arduino IDE
Asegúrate de instalar estas librerías desde el menú **Herramientas ➔ Administrar bibliotecas**:
*   **`ArduinoJson`** (por Benoit Blanchon): Para crear y formatear el archivo JSON que enviaremos a la nube.
*   **`DHT sensor library`** (por Adafruit): Para leer el sensor físico de temperatura y humedad.
*   **`Adafruit Unified Sensor`** (por Adafruit): Dependencia del sensor DHT.

### 3. Editar las Credenciales
Abre el archivo `config.h` en tu editor de código y actualiza:
*   `WIFI_SSID` y `WIFI_PASSWORD` con los datos de tu red local o hotspot del móvil.
*   `SUPABASE_ANON_KEY` con tu clave pública anónima (la encuentras en tu panel de Supabase: *Settings ➔ API ➔ Project API keys ➔ anon public*).

### 4. Compilar y Verificar
Carga el código a tu placa. Abre el **Monitor Serie** configurado a **115200 baudios**. Verás el progreso de la conexión. Si todo está correcto, cada vez que envíe datos, Supabase responderá con un código HTTP `201` (Creado exitosamente), y podrás ver los datos reflejados en tiempo real en el **Table Editor** de tu consola de Supabase.
