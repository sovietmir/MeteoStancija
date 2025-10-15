#include "BMP280Monitor.h"

BMP280Monitor::BMP280Monitor(HTTPServerManager& serverManager, Logger* logger) 
        : Sensor<bmp280Metrics>("BMP280", serverManager, logger),
        _BMP280()
          {}

void BMP280Monitor::begin(){
  unsigned status;  
  //status = bmp.begin(BMP280_ADDRESS_ALT, BMP280_CHIPID);
  status = _BMP280.begin(0x76);
  if (!status) {
    if (_logger != nullptr) {
      _logger->log("Could not find a valid BMP280 sensor, check wiring or try a different address!\n");
       _logger->log("SensorID was: "+  String(_BMP280.sensorID(),16)+"\n");
    }
  }
    /* Default settings from datasheet. */
  _BMP280.setSampling(Adafruit_BMP280::MODE_NORMAL,     /* Operating Mode. */
                  Adafruit_BMP280::SAMPLING_X2,     /* Temp. oversampling */
                  Adafruit_BMP280::SAMPLING_X16,    /* Pressure oversampling */
                  Adafruit_BMP280::FILTER_X16,      /* Filtering. */
                  Adafruit_BMP280::STANDBY_MS_500); /* Standby time. */
  
  Sensor::begin(); // call parent to register endpoints
}

bmp280Metrics BMP280Monitor::read() {
    bmp280Metrics toret;
    _logger->log("BMP280Monitor::read() \n");
    toret.time = Logger::timeToString();

    toret.temperature = _BMP280.readTemperature();
    toret.pressure = _BMP280.readPressure();
    return toret;
}

void BMP280Monitor::logMetrics(const bmp280Metrics& metrics){
    if (_logger != nullptr) {
      _logger->log("Sensor: "+_sensorName+". Time: "+  metrics.time+"\n");
      _logger->log("\tTemperature: "+  String(metrics.temperature, 2)+" +-0.3C\n");
      _logger->log("\tPressure   : "+  String(metrics.pressure, 2)+" Pa\n");
    }
}

