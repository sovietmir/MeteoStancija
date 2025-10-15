#include "AHT10Monitor.h"

AHT10Monitor::AHT10Monitor(HTTPServerManager& serverManager, Logger* logger) 
        : Sensor<aht10Metrics>("AHT10", serverManager, logger),
          _AHT10(AHT10_ADDRESS_0X38)
          {}

void AHT10Monitor::begin() {
    _AHT10.begin(SDA_PIN, SCL_PIN);
    Sensor::begin(); // call parent to register endpoints
}

aht10Metrics AHT10Monitor::read(){
    _logger->log("AHT10Monitor::read() \n");
    aht10Metrics toret;
    toret.time = Logger::timeToString();

    toret.temperature = _AHT10.readTemperature();
    toret.humidity = _AHT10.readHumidity();

    if(toret.temperature==AHT10_ERROR) toret.temperature = NAN;
    if(toret.humidity==AHT10_ERROR)    toret.humidity = NAN;
    return toret;
}

void AHT10Monitor::logMetrics(const aht10Metrics& metrics){
    if (_logger != nullptr) {
      _logger->log("Sensor: "+_sensorName+". Time: "+  metrics.time+"\n");
      _logger->log("\tTemperature: "+  String(metrics.temperature, 2)+" +-0.3C\n");
      _logger->log("\tHumidity   : "+  String(metrics.humidity, 2)+" +-2%\n");
    }
}
