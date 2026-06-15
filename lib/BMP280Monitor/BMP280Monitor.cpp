#include "BMP280Monitor.h"

BMP280Monitor::BMP280Monitor(HTTPServerManager& serverManager, Logger* logger) 
        : Sensor<bmp280Metrics>("BMP280", serverManager, logger),
        _BMP280()
          {}

void BMP280Monitor::begin(){
  unsigned status;  
  //status = bmp.begin(BMP280_ADDRESS_ALT, BMP280_CHIPID);
  //status = _BMP280.begin(0x76);
  status = _BMP280.begin();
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
  this->_lastTime = -1000000;
}

const int NUM_READINGS = 5;
const unsigned long READ_DELAY_MS = 20;

bmp280Metrics BMP280Monitor::read() {
    bmp280Metrics toret;
    _logger->log("BMP280Monitor::read() \n");


    float temperatureSum = 0;
    float pressureSum = 0;
    int validCount = 0;
    
    for (int i = 0; i < NUM_READINGS; i++) {
      float temperature = _BMP280.readTemperature();
      float pressure = _BMP280.readPressure();
      // Validate readings
      bool temperatureValid = !isnan(temperature) && temperature > -40 && temperature < 100;
      bool pressureValid    = !isnan(pressure)  && pressure > 0;
      if (temperatureValid && pressureValid) {
        temperatureSum += temperature;
        pressureSum    += pressure;
        validCount++;
      }
      delay(READ_DELAY_MS);
    }
    
    if(validCount>0){
      toret.temperature = temperatureSum / validCount;
      toret.pressure    = pressureSum / validCount;
    }
    else {
      toret.temperature = _BMP280.readTemperature();
      toret.pressure = _BMP280.readPressure();
    }

    toret.time = Logger::timeToString();
    return toret;
}

void BMP280Monitor::logMetrics(const bmp280Metrics& metrics){
    if (_logger != nullptr) {
      _logger->log("Sensor: "+_sensorName+". Time: "+  metrics.time+"\n");
      _logger->log("\tTemperature: "+  String(metrics.temperature, 2)+" +-0.3C\n");
      _logger->log("\tPressure   : "+  String(metrics.pressure, 2)+" Pa\n");
    }
}

