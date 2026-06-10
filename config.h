#ifndef CONFIG_H
#define CONFIG_H

// ==========================================
// CONFIGURACIÓN DE RED WI-FI
// ==========================================
// Ingresa el nombre y contraseña de tu punto Wi-Fi (ej: el hotspot de tu móvil)
#define WIFI_SSID "Pixel"
#define WIFI_PASSWORD "contraseniasupersegura"

// ==========================================
// CONFIGURACIÓN DE SUPABASE
// ==========================================
// URL base de la API REST de Supabase (Generada a partir de tu proyecto)
#define SUPABASE_URL ""

// Tu clave pública anónima de Supabase (anon public key)
// Búscala en la consola de Supabase:
// Settings (Icono de engranaje) -> API -> Project API keys -> anon (public)
#define SUPABASE_ANON_KEY "REEMPLAZAR_CON_TU_ANON_KEY"

// Nombre de la tabla donde se guardarán las lecturas
#define SUPABASE_TABLE_NAME "sensor_data"

// Intervalo de envío de datos en milisegundos (ej: 15000 ms = 15 segundos)
#define UPLOAD_INTERVAL_MS 15000 

#endif // CONFIG_H
