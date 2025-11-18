#define BLYNK_TEMPLATE_ID "TMPL6xCis6csq"
#define BLYNK_TEMPLATE_NAME "Smart Home"
#define BLYNK_AUTH_TOKEN "Ox5718PTjN3NbypOaeQkvEuuQYn2qoxQ"

#include <WiFi.h>
#include <WiFiClient.h>
#include <BlynkSimpleEsp32.h>
#include <DHT.h>
#include <WebServer.h>
#include <Preferences.h>
#include <DNSServer.h>

// --- Konstanta Pin ---
#define DHTPIN 15
#define DHTTYPE DHT22
DHT dht(DHTPIN, DHTTYPE);

#define RelayPin1 13
#define RelayPin2 12
#define RelayPin3 14
#define RelayPin4 27
#define FanRelayPin 2

// --- Virtual Pin Blynk ---
#define VPIN_RELAY1 V3
#define VPIN_RELAY2 V4
#define VPIN_RELAY3 V5
#define VPIN_RELAY4 V0
#define VPIN_TEMP V1
#define VPIN_HUM V2
#define VPIN_IP V6
#define VPIN_FAN_MODE V7
#define VPIN_FAN_MANUAL V8

// --- Objek ---
BlynkTimer timer;
WebServer server(80);
DNSServer dnsServer;
Preferences preferences;

// --- Variabel ---
const byte DNS_PORT = 53;
const char* apSSID = "ELIFE_Setup";
bool apMode = false;
bool wifiReady = false;
bool autoMode = true;
bool manualFanState = false;

void setup() {
  Serial.begin(115200);
  dht.begin();

  // Setup pin
  pinMode(RelayPin1, OUTPUT);
  pinMode(RelayPin2, OUTPUT);
  pinMode(RelayPin3, OUTPUT);
  pinMode(RelayPin4, OUTPUT);
  pinMode(FanRelayPin, OUTPUT);

  digitalWrite(RelayPin1, HIGH);
  digitalWrite(RelayPin2, HIGH);
  digitalWrite(RelayPin3, HIGH);
  digitalWrite(RelayPin4, HIGH);
  digitalWrite(FanRelayPin, HIGH);

  // Ambil data WiFi dari memori
  preferences.begin("wifi", false);
  String ssid = preferences.getString("ssid", "");
  String pass = preferences.getString("pass", "");
  preferences.end();

  // Jika sudah ada data WiFi, hubungkan
  if (ssid != "") {
    WiFi.begin(ssid.c_str(), pass.c_str());
    Serial.print("Menghubungkan ke WiFi: "); Serial.println(ssid);

    unsigned long start = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - start < 10000) {
      delay(500);
      Serial.print(".");
    }

    if (WiFi.status() == WL_CONNECTED) {
      wifiReady = true;
      Serial.println("\nWiFi Terhubung!");
      Serial.print("IP Address: "); Serial.println(WiFi.localIP());

      Blynk.begin(BLYNK_AUTH_TOKEN, ssid.c_str(), pass.c_str());

      timer.setInterval(2000L, sendSensorData);
      timer.setInterval(5000L, sendIpToBlynk);
    } else {
      startAPMode();
    }
  } else {
    startAPMode();
  }

  setupWebRoutes();
  server.begin();
}

// --- Fungsi Access Point ---
void startAPMode() {
  Serial.println("Masuk mode Access Point...");
  WiFi.softAP(apSSID);
  IPAddress myIP = WiFi.softAPIP();
  Serial.print("AP IP: "); Serial.println(myIP);
  dnsServer.start(DNS_PORT, "*", myIP);
  apMode = true;
}

// --- Web Server Routes ---
void setupWebRoutes() {
  server.on("/", HTTP_GET, []() {
    server.send(200, "text/html", getMainPage());
  });

  server.on("/settings", HTTP_GET, []() {
    server.send(200, "text/html", getMainPage());
  });

  server.on("/save", HTTP_POST, []() {
    String ssid = server.arg("ssid");
    String pass = server.arg("pass");

    preferences.begin("wifi", false);
    preferences.putString("ssid", ssid);
    preferences.putString("pass", pass);
    preferences.end();

    server.send(200, "text/html", "<h2 style='font-family:Arial;'>WiFi Disimpan<br>Restart...</h2>");
    delay(3000);
    ESP.restart();
  });

  server.on("/reset", HTTP_POST, []() {
    server.send(200, "text/html", "<h2 style='font-family:Arial;'>WiFi Direset<br>Restart...</h2>");
    preferences.begin("wifi", false);
    preferences.clear();
    preferences.end();

    Blynk.config(BLYNK_AUTH_TOKEN);
    Blynk.connect();
    unsigned long timeout = millis();
    while (!Blynk.connected() && millis() - timeout < 5000) {
      Blynk.run();
    }

    if (Blynk.connected()) {
      Blynk.virtualWrite(VPIN_IP, "192.168.4.1");
      Blynk.run();
      delay(4000);
    }

    ESP.restart();
  });
}

// --- Halaman HTML Konfigurasi ---
String getMainPage() {
  return R"rawliteral(
    <html lang="en">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>E-Life Wifi</title>
    <style>
        @import url('https://fonts.googleapis.com/css2?family=Lexend:wght@100..900&family=Rubik:ital,wght@0,300..900;1,300..900&display=swap');
        * {
            font-family: "Lexend", sans-serif;
        }

        body {
            display: flex;
            align-items: center;
            justify-content: center;
            background-color: rgb(4, 128, 128);
        }

        .bungkus {
            background: rgba(255, 255, 255, 0.7);
            border-radius: 50px;
            flex-direction: column;
            height: 540px;
        }

        .bungkus .reset {
            width: 400px;
        }
        .kirim {
            display: flex;
            justify-content: center;
            flex-direction: column;
            width: 400px;
            padding: 30px 60px 0; 
            gap: 10px;
        }

        .kirim h2 {
            text-align: center;
            font-size: 35px;
            font-weight: 700;
        }

        .kirim input {
            width: 100%;
            height: 60px;
            padding: 20px;
            font-size: 17px;
            border: none;
            outline: none;
            transition: .4s;
            box-shadow: 0px 5px 10px 1px rgba(0,0,0, 0.1);
            border-radius: 30px
        }

        .kirim input:focus {
            transform: scale(1.02, 1);
        }

        .bungkus .toggle-icon {
            position: relative;
            right: 39px;
            font-size: 20px;
            top: 50%;
            cursor: pointer;
            user-select: none;
            color: rgb(97, 97, 97);
        }

        .password {
            width: 414px;
            display: flex;
            flex-direction: row;
            align-items: center;

        }

        .kirim button {
            width: 100%;
            height: 60px;
            font-size: 20px;
            font-weight: 500;
            border-radius: 30px;
            margin-top: 10px;
            border: none;
            color: white;
            background-color: rgb(24, 24, 24);
            cursor: pointer;
            transition: .3s;
        }

        .kirim button:hover {
            background-color: black;
            color: white;
            transform: scale(1.02, 1);
        }

        .reset {
            display: flex;
            justify-content: center;
            flex-direction: column;
            width: 100%;
            padding: 0 60px 0; 
            bottom: 0;
        }
        .reset button {
            width: 100%;
            height: 60px;
            font-size: 20px;
            border-radius: 30px;
            border: none;
            color: white;
            background-color: rgb(24, 24, 24);
            cursor: pointer;
            outline: none;
            transition: .3s;
        }

        .reset button:hover {
            background-color: black;
            transform: scale(1.01, 1);
            color: white;
        }

        @media screen and (max-width: 700px) {
            .bungkus {
            background: rgba(255, 255, 255, 0.7);
            width: 250px;
            border-radius: 50px;
            flex-direction: column;
            height: 420px;
            padding-right: 25px;
        }

        .bungkus .reset {
            width: 180px;
        }
        .kirim {
            display: flex;
            justify-content: center;
            flex-direction: column;
            width: 180px;
            padding: 30px 50px 0; 
            gap: 10px;
        }

        .kirim h2 {
            text-align: center;
            font-size: 20px;
            font-weight: 700;
        }

        .kirim input {
            width: 100%;
            height: 50px;
            padding: 20px;
            font-size: 14px;
            border: none;
            outline: none;
            transition: .4s;
            box-shadow: 0px 5px 10px 1px rgba(0,0,0, 0.1);
            border-radius: 20px
        }

        .kirim input:focus {
            transform: scale(1.02, 1);
        }

        .password .toggle-icon {
            position: relative;
            right: 37px;
            font-size: 17px;
            cursor: pointer;
            user-select: none;
            color: rgb(97, 97, 97);
        }

        .password {
            width: 195px;
            display: flex;
            flex-direction: row;
        }

        .kirim button {
            width: 100%;
            height: 40px;
            font-size: 15px;
            font-weight: 500;
            border-radius: 30px;
            margin-top: 10px;
            border: none;
            color: white;
            background-color: rgb(24, 24, 24);
            cursor: pointer;
            transition: .3s;
        }

        .kirim button:hover {
            background-color: black;
            color: white;
            transform: scale(1.02, 1);
        }

        .reset {
            display: flex;
            justify-content: center;
            flex-direction: column;
            width: 270px;
            padding: 0 50px 0; 
            bottom: 0;
        }
        .reset button {
            width: 100%;
            height: 40px;
            font-size: 15px;
            border-radius: 30px;
            border: none;
            color: white;
            background-color: rgb(24, 24, 24);
            cursor: pointer;
            outline: none;
            transition: .3s;
        }

        .reset button:hover {
            background-color: black;
            transform: scale(1.01, 1);
            color: white;
        }

        }
    </style>
</head>
<body>
    <div class="bungkus">
        <form method="POST" action="/save" class="kirim">
            <h2>Setup WIFI
                <br>
                E-LIFE
            </h2>
            <input type="text" name="ssid" placeholder="Nama WIFI" required>
            <div class="password">
                <input type="password" name="pass" placeholder="Password" id="passwordInput" required>
                <span id="togglePassword" class="toggle-icon">◼︎</span>
            </div>
            <button type="submit">Simpan</button>
        </form>
        <form method="POST" action="/reset" class="reset">
            <button type="submit" class="reset-btn">Reset WIFI</button>
        </form>
    </div>
    <script>
        const passInput = document.getElementById("passwordInput");
        const showPass = document.getElementById("togglePassword");

        showPass.addEventListener("click", () => {
            const isPass = passInput.type === "password";
            passInput.type = isPass ? "text" : "password";
            showPass.textContent = isPass ? "◻︎" : "◼︎";
        })
    </script>
</body>
</html>
  )rawliteral";
}

// --- Loop Utama ---
void loop() {
  if (apMode) dnsServer.processNextRequest();
  server.handleClient();
  if (wifiReady) {
    Blynk.run();
    timer.run();
  }
}

// --- Kirim Data Suhu & Kontrol Fan ---
void sendSensorData() {
  float h = dht.readHumidity();
  float t = dht.readTemperature();

  if (!isnan(h) && !isnan(t)) {
    Blynk.virtualWrite(VPIN_TEMP, t);
    Blynk.virtualWrite(VPIN_HUM, h);

    if (autoMode) {
      if (t >= 38.0) {
        digitalWrite(FanRelayPin, LOW);
        Blynk.virtualWrite(VPIN_FAN_MANUAL, 1);
      } else {
        digitalWrite(FanRelayPin, HIGH);
        Blynk.virtualWrite(VPIN_FAN_MANUAL, 0);
      }
    }
  }
}

// --- Kirim IP ke Blynk ---
void sendIpToBlynk() {
  if (WiFi.status() == WL_CONNECTED) {
    Blynk.virtualWrite(VPIN_IP, WiFi.localIP().toString());
  }
}

// --- Kontrol Relay dari Blynk ---
BLYNK_WRITE(VPIN_RELAY1) { digitalWrite(RelayPin1, param.asInt() == 1 ? LOW : HIGH); }
BLYNK_WRITE(VPIN_RELAY2) { digitalWrite(RelayPin2, param.asInt() == 1 ? LOW : HIGH); }
BLYNK_WRITE(VPIN_RELAY3) { digitalWrite(RelayPin3, param.asInt() == 1 ? LOW : HIGH); }
BLYNK_WRITE(VPIN_RELAY4) { digitalWrite(RelayPin4, param.asInt() == 1 ? LOW : HIGH); }

BLYNK_WRITE(VPIN_FAN_MODE) {
  autoMode = param.asInt() == 1;
}

BLYNK_WRITE(VPIN_FAN_MANUAL) {
  manualFanState = param.asInt() == 1;
  if (!autoMode) {
    digitalWrite(FanRelayPin, manualFanState ? LOW : HIGH);
  }
}
