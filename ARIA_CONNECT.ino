/*
====================================================
 ARIA CONTROLADOR WIFI SETUP - PRODUÇÃO
====================================================
- AP apenas para primeira configuração
- aria.local apenas no setup
- Após configurar:
    -> AP é desligado
    -> Setup encerrado
    -> ESP entra em modo produção
- OTA automático
- Runtime enxuto
====================================================
*/

#include <WiFi.h>
#include <ESPmDNS.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include <LittleFS.h>
#include <Preferences.h>
#include <HTTPClient.h>
#include <HTTPUpdate.h>

AsyncWebServer server(80);
Preferences preferences;

/* =========================================
   DEVICE INFO
========================================= */

const char* DEVICE_NAME =
"ARIA_CONTROLADOR";

const char* FIRMWARE_VERSION =
"1.0.0";

const char* SERIAL_NUMBER =
"ARIA-0001";

/* =========================================
   OTA
========================================= */

const char* OTA_VERSION_URL =
"http://151.242.149.146:3000/api/ota/latest";

/* =========================================
   AP CONFIG
========================================= */

const char* apSSID =
"ARIA_SETUP";

const char* apPASS =
"123456789";

IPAddress local_ip(
  192, 168, 10, 1);

IPAddress gateway(
  192, 168, 10, 1);

IPAddress subnet(
  255, 255, 255, 0);

/* =========================================
   GLOBALS
========================================= */

String savedSSID = "";
String savedPASS = "";

bool productionMode = false;

/* =========================================
   FUNCTIONS
========================================= */

void startSetupMode();
bool connectSavedWifi();
void startWebServer();

void saveWifi(
  String ssid,
  String pass);

/* =========================================
   OTA UPDATE
========================================= */

void checkRuntimeFirmware() {

  if (
    WiFi.status() != WL_CONNECTED) {

    Serial.println(
      "WiFi offline");

    return;
  }

  Serial.println("");
  Serial.println(
    "================================");

  Serial.println(
    "VERIFICANDO OTA");

  Serial.println(
    "================================");

  HTTPClient http;

  http.begin(
    OTA_VERSION_URL);

  int httpCode =
    http.GET();

  if (httpCode != 200) {

    Serial.println(
      "ERRO CONSULTA OTA");

    http.end();

    return;
  }

  String payload =
    http.getString();

  Serial.println(payload);

  int urlIndex =
    payload.indexOf(
      "\"firmware\":\"");

  if (urlIndex == -1) {

    Serial.println(
      "URL OTA INVALIDA");

    http.end();

    return;
  }

  String firmwareURL =
    payload.substring(
      urlIndex + 12,
      payload.indexOf(
        "\"",
        urlIndex + 12
      )
    );

  Serial.println("");
  Serial.println(
    "================================");

  Serial.println(
    "BAIXANDO RUNTIME");

  Serial.println(
    "================================");

  Serial.println(
    firmwareURL);

  WiFiClient client;

  t_httpUpdate_return ret =
    httpUpdate.update(
      client,
      firmwareURL
    );

  switch (ret) {

    case HTTP_UPDATE_FAILED:

      Serial.println("");
      Serial.println(
        "OTA FAILED");

      Serial.println(
        httpUpdate.getLastErrorString()
      );

    break;

    case HTTP_UPDATE_NO_UPDATES:

      Serial.println("");
      Serial.println(
        "SEM UPDATE");

    break;

    case HTTP_UPDATE_OK:

      Serial.println("");
      Serial.println(
        "RUNTIME INSTALADO");

    break;
  }

  http.end();
}

/* =========================================
   SETUP
========================================= */

void setup() {

  Serial.begin(115200);

  Serial.println("");
  Serial.println(
    "================================");

  Serial.println(
    "INICIANDO ARIA");

  Serial.println(
    "================================");

  /* LITTLEFS */

  if (!LittleFS.begin(true)) {

    Serial.println(
      "ERRO LITTLEFS");

    return;
  }

  Serial.println(
    "LITTLEFS OK");

  /* WIFI SALVO */

  preferences.begin(
    "wifi",
    false);

  savedSSID =
    preferences.getString(
      "ssid",
      ""
    );

  savedPASS =
    preferences.getString(
      "pass",
      ""
    );

  preferences.end();

  Serial.print(
    "WIFI SALVO: ");

  Serial.println(
    savedSSID);

  /* TENTA WIFI */

  if (savedSSID != "") {

    if (connectSavedWifi()) {

      productionMode = true;

      Serial.println(
        "MODO PRODUÇÃO");

      /* OTA */

      checkRuntimeFirmware();

    } else {

      Serial.println(
        "FALHA WIFI");

      startSetupMode();
    }

  } else {

    Serial.println(
      "PRIMEIRA CONFIG");

    startSetupMode();
  }

  startWebServer();
}

/* =========================================
   LOOP
========================================= */

void loop() {

  static unsigned long
    lastReconnect = 0;

  if (
    productionMode &&
    WiFi.status() != WL_CONNECTED) {

    if (
      millis() - lastReconnect >
      30000) {

      lastReconnect = millis();

      Serial.println(
        "Reconectando WiFi...");

      WiFi.begin(
        savedSSID.c_str(),
        savedPASS.c_str()
      );
    }
  }
}

/* =========================================
   SETUP MODE
========================================= */

void startSetupMode() {

  Serial.println(
    "INICIANDO SETUP");

  WiFi.disconnect(true);

  delay(1000);

  WiFi.mode(WIFI_AP_STA);

  WiFi.softAPConfig(
    local_ip,
    gateway,
    subnet
  );

  WiFi.softAP(
    apSSID,
    apPASS
  );

  delay(1000);

  if (MDNS.begin("aria")) {

    Serial.println(
      "MDNS OK");

    Serial.println(
      "http://aria.local");
  }

  Serial.println("");
  Serial.println(
    "================================");

  Serial.println(
    "ARIA SETUP ATIVO");

  Serial.println(
    "================================");

  Serial.print("SSID: ");

  Serial.println(apSSID);

  Serial.print("IP: ");

  Serial.println(
    WiFi.softAPIP());

  Serial.println(
    "Acesse: http://aria.local");
}

/* =========================================
   CONNECT WIFI
========================================= */

bool connectSavedWifi() {

  Serial.println(
    "Conectando WiFi...");

  WiFi.mode(WIFI_STA);

  WiFi.begin(
    savedSSID.c_str(),
    savedPASS.c_str()
  );

  int timeout = 0;

  while (
    WiFi.status() != WL_CONNECTED &&
    timeout < 30
  ) {

    delay(500);

    Serial.print(".");

    timeout++;
  }

  if (
    WiFi.status() == WL_CONNECTED) {

    Serial.println("");
    Serial.println(
      "================================");

    Serial.println(
      "WIFI CONECTADO");

    Serial.println(
      "================================");

    Serial.print("IP: ");

    Serial.println(
      WiFi.localIP());

    return true;
  }

  return false;
}

/* =========================================
   SAVE WIFI
========================================= */

void saveWifi(
  String ssid,
  String pass
) {

  preferences.begin(
    "wifi",
    false
  );

  preferences.putString(
    "ssid",
    ssid
  );

  preferences.putString(
    "pass",
    pass
  );

  preferences.end();

  Serial.println(
    "WiFi salvo");
}

/* =========================================
   WEB SERVER
========================================= */

void startWebServer() {

  /* INDEX */

  server.on(
    "/",
    HTTP_GET,
    [](AsyncWebServerRequest* request) {

      if (productionMode) {

        request->send(
          403,
          "text/plain",
          "SETUP DESABILITADO"
        );

        return;
      }

      request->send(
        LittleFS,
        "/index.html",
        "text/html"
      );
    });

  /* CSS */

  server.on(
    "/style.css",
    HTTP_GET,
    [](AsyncWebServerRequest* request) {

      request->send(
        LittleFS,
        "/style.css",
        "text/css"
      );
    });

  /* JS */

  server.on(
    "/app.js",
    HTTP_GET,
    [](AsyncWebServerRequest* request) {

      request->send(
        LittleFS,
        "/app.js",
        "application/javascript"
      );
    });

  /* STATUS */

  server.on(
    "/status",
    HTTP_GET,
    [](AsyncWebServerRequest* request) {

      String json = "{";

      json += "\"device\":\"" +
      String(DEVICE_NAME) + "\",";

      json += "\"version\":\"" +
      String(FIRMWARE_VERSION) + "\",";

      json += "\"serial\":\"" +
      String(SERIAL_NUMBER) + "\",";

      json += "\"wifi\":\"" +
      WiFi.SSID() + "\",";

      json += "\"ip\":\"" +
      WiFi.localIP().toString() + "\",";

      json += "\"mac\":\"" +
      WiFi.macAddress() + "\",";

      json += "\"rssi\":\"" +
      String(WiFi.RSSI()) + "\",";

      json += "\"uptime\":\"" +
      String(millis()) + "\",";

      json += "\"mode\":\"";

      if (productionMode) {

        json += "production";

      } else {

        json += "setup";
      }

      json += "\",";

      json += "\"status\":\"";

      if (
        WiFi.status() ==
        WL_CONNECTED) {

        json += "online";

      } else {

        json += "offline";
      }

      json += "\"}";

      request->send(
        200,
        "application/json",
        json
      );
    });

  /* SCAN */

  server.on(
    "/scan",
    HTTP_GET,
    [](AsyncWebServerRequest* request) {

      if (productionMode) {

        request->send(
          403,
          "application/json",
          "{\"error\":\"setup_disabled\"}"
        );

        return;
      }

      int n =
        WiFi.scanNetworks();

      String json = "[";

      for (
        int i = 0;
        i < n;
        i++
      ) {

        json += "\"";
        json += WiFi.SSID(i);
        json += "\"";

        if (i < n - 1) {

          json += ",";
        }
      }

      json += "]";

      request->send(
        200,
        "application/json",
        json
      );

      WiFi.scanDelete();
    });

  /* CONNECT */

  server.on(
    "/connect",
    HTTP_POST,
    [](AsyncWebServerRequest* request) {

      if (
        request->hasParam(
          "ssid",
          true
        ) &&
        request->hasParam(
          "password",
          true
        )
      ) {

        String newSSID =
          request
            ->getParam(
              "ssid",
              true
            )
            ->value();

        String newPASS =
          request
            ->getParam(
              "password",
              true
            )
            ->value();

        WiFi.mode(
          WIFI_AP_STA);

        WiFi.begin(
          newSSID.c_str(),
          newPASS.c_str()
        );

        int timeout = 0;

        while (
          WiFi.status() !=
          WL_CONNECTED &&
          timeout < 30
        ) {

          delay(500);

          Serial.print(".");

          timeout++;
        }

        if (
          WiFi.status() ==
          WL_CONNECTED
        ) {

          saveWifi(
            newSSID,
            newPASS
          );

          savedSSID =
            newSSID;

          savedPASS =
            newPASS;

          productionMode =
            true;

          request->send(
            200,
            "application/json",
            "{\"status\":\"success\"}"
          );

          delay(5000);

          WiFi.softAPdisconnect(
            true);

          WiFi.mode(
            WIFI_STA);

          Serial.println("");
          Serial.println(
            "CONTROLADOR CONFIGURADO");

          /* OTA AUTOMÁTICO */

          checkRuntimeFirmware();

          return;
        }

        request->send(
          200,
          "application/json",
          "{\"status\":\"error\"}"
        );

      } else {

        request->send(
          400,
          "application/json",
          "{\"status\":\"invalid\"}"
        );
      }
    });

  /* 404 */

  server.onNotFound(
    [](AsyncWebServerRequest* request) {

      request->send(
        404,
        "text/plain",
        "404"
      );
    });

  server.begin();

  Serial.println("");
  Serial.println(
    "================================");

  Serial.println(
    "WEB SERVER OK");

  Serial.println(
    "================================");
}