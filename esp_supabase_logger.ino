#include "config.h"

// ==========================================
// SELECCIÓN DE LIBRERÍAS SEGÚN EL MICROCONTROLADOR
// ==========================================
#if defined(ESP8266)
  #include <ESP8266WiFi.h>
  #include <ESP8266HTTPClient.h>
#elif defined(ESP32)
  #include <WiFi.h>
  #include <HTTPClient.h>
#else
  #error "Placa no soportada. Este código es solo para ESP32 o ESP8266."
#endif

#include <WiFiClientSecure.h>
#include <ArduinoJson.h>

// Variable para controlar el temporizador no bloqueante
unsigned long lastUploadTime = 0;

// Prototipos de funciones
void connectToWiFi();
void sendDataToSupabase(float temp, float hum);
float readTemperature();
float readHumidity();

void setup() {
  Serial.begin(115200);
  delay(1500); // Pequeña pausa para asegurar la inicialización del Monitor Serie
  Serial.println("\n===========================================");
  Serial.println("     ESP SUPABASE DATA LOGGER INICIADO     ");
  Serial.println("===========================================");
  
  // Conexión Wi-Fi inicial
  connectToWiFi();
}

void loop() {
  // Verificar la conexión Wi-Fi y reconectar si es necesario
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Conexión Wi-Fi perdida. Intentando reconectar...");
    connectToWiFi();
  }

  // Temporizador no bloqueante basado en millis() en lugar de delay()
  // Esto mantiene el loop() receptivo para otras tareas (por ejemplo, lecturas rápidas)
  unsigned long currentTime = millis();
  if (currentTime - lastUploadTime >= UPLOAD_INTERVAL_MS) {
    lastUploadTime = currentTime;

    // 1. Obtener lecturas de los sensores (en este caso simuladas)
    // NOTA: Aquí puedes reemplazar estas funciones con las lecturas reales de tus sensores,
    // por ejemplo: dht.readTemperature() y dht.readHumidity()
    float temp = readTemperature();
    float hum = readHumidity();

    Serial.println("\n-------------------------------------------");
    Serial.print("Nuevas lecturas -> Temp: ");
    Serial.print(temp);
    Serial.print(" °C | Hum: ");
    Serial.print(hum);
    Serial.println(" %");

    // 2. Enviar los datos recopilados a la base de datos de Supabase
    sendDataToSupabase(temp, hum);
  }
}

// ==========================================
// FUNCIÓN: CONEXIÓN WI-FI
// ==========================================
void connectToWiFi() {
  Serial.print("Conectando a la red: ");
  Serial.println(WIFI_SSID);

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  int attempts = 0;
  // Intentar conectar durante un máximo de 15 segundos
  while (WiFi.status() != WL_CONNECTED && attempts < 30) {
    delay(500);
    Serial.print(".");
    attempts++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\n¡Conexión Wi-Fi exitosa!");
    Serial.print("Dirección IP local: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("\nNo se pudo conectar al Wi-Fi. Se reintentará en el siguiente ciclo.");
  }
}

// ==========================================
// FUNCIÓN: ENVÍO DE DATOS A SUPABASE (HTTPS)
// ==========================================
void sendDataToSupabase(float temp, float hum) {
  WiFiClientSecure client;
  
  // setInsecure() es CRÍTICO para ESP8266 y muy útil para ESP32 en desarrollo.
  // Permite conectarse vía HTTPS (encriptado) sin necesidad de cargar los certificados CA.
  // Esto evita fallos del programa debido a la expiración de certificados y reduce el uso de RAM.
  client.setInsecure();

  HTTPClient http;

  // URL del Endpoint REST de Supabase
  String url = String(SUPABASE_URL) + "/rest/v1/" + String(SUPABASE_TABLE_NAME);

  Serial.println("Conectando con Supabase...");
  
  if (http.begin(client, url)) {
    // Agregar cabeceras obligatorias requeridas por Supabase
    http.addHeader("apikey", SUPABASE_ANON_KEY);
    http.addHeader("Authorization", "Bearer " + String(SUPABASE_ANON_KEY));
    http.addHeader("Content-Type", "application/json");
    
    // Prefer: return=minimal le indica al servidor que no nos devuelva el registro insertado
    // Ahorra RAM en el microcontrolador y velocidad de red
    http.addHeader("Prefer", "return=minimal");

    // Serialización del JSON adaptada a versiones de ArduinoJson 6 y 7
    #if ARDUINOJSON_VERSION_MAJOR >= 7
      JsonDocument doc;
    #else
      StaticJsonDocument<128> doc;
    #endif

    // Rellenamos el JSON
    doc["temperature"] = temp;
    doc["humidity"] = hum;

    // Convertir el objeto JSON en un String
    String requestBody;
    serializeJson(doc, requestBody);

    Serial.print("Enviando JSON: ");
    Serial.println(requestBody);

    // Enviar petición POST
    int httpResponseCode = http.POST(requestBody);

    // Analizar la respuesta del servidor
    if (httpResponseCode > 0) {
      Serial.print("Respuesta HTTP del servidor: ");
      Serial.println(httpResponseCode);
      
      // Supabase devuelve el código 201 (Created) tras una inserción exitosa
      if (httpResponseCode == 201) {
        Serial.println("¡Datos subidos con éxito!");
      } else {
        Serial.println("Error: Respuesta de Supabase no esperada.");
        String response = http.getString();
        Serial.print("Detalle de respuesta: ");
        Serial.println(response);
      }
    } else {
      Serial.print("Error en petición HTTPS: ");
      Serial.println(http.errorToString(httpResponseCode).c_str());
    }

    http.end(); // Liberar recursos de la conexión
  } else {
    Serial.println("No se pudo iniciar la conexión HTTPS.");
  }
}

// ==========================================
// FUNCIONES DE LECTURAS SIMULADAS
// (Para demostración con estudiantes antes de conectar sensores físicos)
// ==========================================
float readTemperature() {
  // Simular temperatura de habitación entre 18.0 °C y 28.0 °C
  return 18.0 + random(0, 100) / 10.0;
}

float readHumidity() {
  // Simular humedad ambiente entre 45.0% y 75.0%
  return 45.0 + random(0, 300) / 10.0;
}
