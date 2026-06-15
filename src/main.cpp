
#include <Arduino.h>
#include "common.h"
#include <IoTesp8266Framework.h>

#include <Wire.h>

#include "ADS1115Monitor.h"
#include "AHT10Monitor.h"
#include "BMP280Monitor.h"
#include "Informer.h"

struct meteorMetrics {
    String time;          ///< Time of the measurement  (format: YYYY-mm-dd HH:ii:ss).
    int16_t battery=0;      ///< Battery voltage (requires callibration)
    int16_t solarpanel=0;   ///< Solar Panel voltage (requires callibration)
    int16_t ldr=0;          ///< Light Dependent Resistor (LDR) readings
    int16_t uv=0;           ///< UV Sensor (it has 0-1V analog output)

    float temperature1=NAN;  ///< Temperature in degrees Celsius from BMP280 sensor.
    float pressure=NAN;      ///< Barometric pressure in Pascal

    float temperature2=NAN;  ///< Temperature in degrees Celsius from AHT10 sensor.
    float humidity=NAN;      ///< Humidity in percentage.

    void toJson(JsonDocument& doc) const {
        doc["time"] = time;
        doc["battery"] = battery;
        doc["solarpanel"] = solarpanel;
        doc["ldr"] = ldr;
        doc["uv"] = uv;
        doc["temp"] = temperature1;
        doc["pressure"] = pressure/100; //< represent in hectoPascal (hPa)
        doc["temp2"] = temperature2;
        doc["humidity"] = humidity;
    }
    bool isValid() const {
      if(battery==0) return false;
      if(isnan(temperature1) or isnan(pressure)) return false;
      if(isnan(temperature2) or isnan(humidity)) return false;
      return true;
    }
    void update(adsMetrics metrics) {
      if(metrics.isValid()){
        time       = metrics.time;
        battery    = metrics.adc0;
        solarpanel = metrics.adc1;
        ldr        = metrics.adc2;
        uv         = metrics.volts3;
      }
    }
    void update(bmp280Metrics metrics) {
      if(metrics.isValid()){
        temperature1 = metrics.temperature;
        pressure     = metrics.pressure;
      }
    }
    void update(aht10Metrics metrics) {
      if(metrics.isValid()){
        temperature2 = metrics.temperature;
        humidity     = metrics.humidity;
      }
    }
};


//ConsoleLogger      logger;
TelnetLogger         logger;
HTTPServerManager    httpServerManager(&logger);
WiFiManager          wifiManager(httpServerManager, &logger);
OTA                  otaManager(httpServerManager, &logger);
MqttManager          mqttManager(&logger);
ConfigurationManager configManager("config", httpServerManager, &logger);

ADS1115Monitor       adsMonitor(httpServerManager, &logger);
AHT10Monitor         aht10Monitor(httpServerManager, &logger);
BMP280Monitor        bmp280Monitor(httpServerManager, &logger);
Informer<meteorMetrics> informer(httpServerManager, &logger);

long startedTime = millis();
bool goDeepSleep = true;

void setup(void) {
 
  adsMonitor.addReportMetricsHook([&](adsMetrics& metrics){
    if(metrics.isValid()){
      mqttManager.publish("battery", String(metrics.adc0).c_str());
      mqttManager.publish("solarpanel", String(metrics.adc1).c_str());
      mqttManager.publish("ldr",   String(metrics.adc2).c_str());
      mqttManager.publish("uv",  String(metrics.volts3, 2).c_str());
    }
  });  
  aht10Monitor.addReportMetricsHook([&](aht10Metrics& metrics){
    if(metrics.isValid()){
      mqttManager.publish("temperatureΑΗΤ10", String(metrics.temperature, 2).c_str());
      mqttManager.publish("humidity", String(metrics.humidity, 2).c_str());    
    }
  }); 
  bmp280Monitor.addReportMetricsHook([&](bmp280Metrics& metrics){
    if(metrics.isValid()){
      mqttManager.publish("temperatureBMP280", String(metrics.temperature, 2).c_str());
      mqttManager.publish("pressure", String(metrics.pressure/100, 2).c_str());  // in hecto Pascla
    }
  }); 

  logger.begin();        ///< Essential as `Serial.begin(115200);`
  logger.enableSystemLoggingToFS(true);
  logger.logSizeThreshold(50*1024);
  //logger.checkAndRotate();
  logger.logSystem("Start"); 
  

  
  if (!configManager.loadConfig()) {
    logger.log("Failed to load configuration.\n");
    configManager.resetConfig();
  }
  wifiManager.setSSID(configManager.getValue("wifi.ssid", ""));
  wifiManager.setPassword(configManager.getValue("wifi.password", ""));
  wifiManager.setHostname(configManager.getValue("wifi.hostname", ""));
  wifiManager.setTimeServer(configManager.getValue("time.server", "pool.ntp.org"));
  wifiManager.setTimeZone(configManager.getValue("time.zone", ""));
  
  wifiManager.setAPSSID(configManager.getValue("wifiAP.ssid", "Meteo_Stancija_Alpha_IoT"));
  wifiManager.setAPPassword(configManager.getValue("wifiAP.password", ""));

  mqttManager.setTopicPrefix("Meteo Stancija", configManager.getValue("device.name", ""));
  mqttManager.setServer(configManager.getValue("mqtt.broker", ""));
  mqttManager.setPort(configManager.getValue("mqtt.port", 1883));
  mqttManager.setClientId(configManager.getValue("mqtt.clientId", "Test_1"));
  mqttManager.setUsername(configManager.getValue("mqtt.username", ""));
  mqttManager.setPassword(configManager.getValue("mqtt.password", ""));

  configManager.begin();  // i.e., registerEndpoints()
  wifiManager.begin();    // i.e.: try to connect to defined (in config.json) AP, if successfull then set current datetime, registerEndpoints()
  otaManager.begin();     // i.e., registerEndpoints()
  httpServerManager.begin();
  mqttManager.begin();

  
  Wire.begin(SDA_PIN, SCL_PIN);

  int periodicity = configManager.getValue("device.periodicity", 10000);
  informer.begin(configManager.getValue("http.entryPointUrl", ""), configManager.getValue("device.name", ""), periodicity);
  adsMonitor.begin();   adsMonitor.setPeriodicity(periodicity);
  aht10Monitor.begin(); aht10Monitor.setPeriodicity(periodicity);
  bmp280Monitor.begin();bmp280Monitor.setPeriodicity(periodicity);

  String reason = ESP.getResetReason();
  
  logger.logf("Reset reason: %s\n", reason); //< reason can have values: External System, Software Watchdog, 
  if ( reason == "Power On" || reason == "External System" ) {
    goDeepSleep = false;
  }
  if(informer.checkFlag()){
    goDeepSleep = false;
  };

  startedTime = millis();
}
 

void loop(void) {
  logger.loop();
  wifiManager.loop();
  httpServerManager.loop();
  mqttManager.loop();

  adsMonitor.loop();
  aht10Monitor.loop();
  bmp280Monitor.loop();

  meteorMetrics metrics;
  metrics.update(adsMonitor.getLastMetrics());
  metrics.update(aht10Monitor.getLastMetrics());
  metrics.update(bmp280Monitor.getLastMetrics());

  informer.loop(metrics);

  long currentTime = millis();

  if (!goDeepSleep && (currentTime - startedTime) > 5*60*1000) {
    goDeepSleep = true;
  }

  //if((currentTime - startedTime) < 30*1000) {
  //  goDeepSleep = false;
  //}


  if(goDeepSleep){
    int wakeAfterSec = 60;
    if(metrics.battery) {
      if(metrics.battery>25000) { //24000 is some threshold
        //wakeAfterSec = 10;
      }
      if(metrics.battery<7500) { 
        wakeAfterSec = 2 * 60;
      }
      if(metrics.battery<7000) { 
        wakeAfterSec = 5 * 60;
      }
      if(metrics.battery<6500){
        wakeAfterSec = 10 * 60;
      }
    }
    logger.logf("Going deep spleep for %d seconds\n", wakeAfterSec);
    delay(500);
    /** 
     * To put the ESP8266 in deep sleep mode, use ESP.deepSleep(uS) and pass as 
     * argument sleep time in microseconds. GPIO 16 must be connected to reset 
     * (RST) pin so the ESP8266 is able to wake up.
     * */
    ESP.deepSleep(wakeAfterSec * 1000000); //< for example 30e6 is 30 seconds
  }
}