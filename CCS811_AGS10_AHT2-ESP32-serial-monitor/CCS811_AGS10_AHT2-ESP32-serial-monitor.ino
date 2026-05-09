#include "Adafruit_CCS811.h"
#include <Adafruit_Sensor.h>
#include <Adafruit_AHTX0.h>
#include <Wire.h>

#define I2C_ADDRESS 0x1A  // Replace with the AGS10 I2C address
#define SDA_PIN 6        // I2C SDA pin for ESP32-C3
#define SCL_PIN 7       // I2C SCL pin for ESP32-C3

Adafruit_CCS811 ccs;
Adafruit_AHTX0 aht;

sensors_event_t humidity, temp;

class MovingAverage {
  private:
    int _numReadings;
    float *_readings;
    int _readIndex = 0;
    int _samplesCollected = 0;
    float _total = 0.0;

  public:
    MovingAverage(int size) {
      _numReadings = size;
      _readings = new float[_numReadings];

      for (int i = 0; i < _numReadings; i++) {
        _readings[i] = 0.0;
      }
    }

    ~MovingAverage() {
      delete[] _readings;
    }

    float update(float newValue) {

      _total -= _readings[_readIndex];
      _readings[_readIndex] = newValue;
      _total += newValue;
      _readIndex++;

      if (_readIndex >= _numReadings) {
        _readIndex = 0;
      }

      // Count valid samples until buffer is full
      if (_samplesCollected < _numReadings) {
        _samplesCollected++;
      }

      return _total / (float)_samplesCollected;
    }
};

float readCCS811= 0;
float readAGS10= 0;
float readTempAHT21 = 0;
float readHumAHT21 = 0;
long sensorsTime= 0;
float smoothCCS811;
float smoothAGS10;
float smoothTemp;
float smoothHum;
int startup = 1;
long oldtime;
long oldtimeled;

/*************************** Sketch Code ************************************/

// Functions (x2) to read AGS10, this first one calculates the CRC
uint8_t crc8_ags10(uint8_t *data, uint8_t len) {
  uint8_t crc = 0xFF;
  for (uint8_t i = 0; i < len; i++) {
    crc ^= data[i];
    for (uint8_t b = 0; b < 8; b++) {
      crc = (crc & 0x80) ? (crc << 1) ^ 0x31 : (crc << 1);
    }
  }
  return crc;
}
// now we effectively read the sensor value
uint32_t read_ags10(void) {
  uint8_t buf[5] = {0};

  // AGS10 requires a register write (0x00) before reading
  Wire.beginTransmission(I2C_ADDRESS);
  uint8_t err = Wire.endTransmission(); // send and capture whether it responded
  if (err == 0) { // if Wire.beginTransmission was successfull
    Wire.write(0x00);
    Wire.endTransmission();
  
    // Read 5 bytes: 1 status + 3 data + 1 CRC
    Wire.requestFrom(I2C_ADDRESS, 5);
    if (Wire.available() == 5) {
      for (int i = 0; i < 5; i++) buf[i] = Wire.read();
    } else {
      Serial.println("AGS10: read failed");
      return 0;
    }

    // Validate CRC over first 4 bytes
    if (crc8_ags10(buf, 4) != buf[4]) {
      Serial.println("AGS10: CRC error");
      return 0;
    }

    // Check status bit 0: must be 0 (ready)
    if (buf[0] & 0x01) {
      Serial.println("AGS10: sensor not ready");
      return 0;
    }
    // Assemble 24-bit big-endian TVOC value from bytes 1-3
    return ((uint32_t)buf[1] << 16) | ((uint32_t)buf[2] << 8) | buf[3];
  }else{ // if Wire.beginTransmission was not successfull
    readAGS10 = 0;
  }
  
}

MovingAverage valueCCS811(6);
MovingAverage valueAGS10(6);
MovingAverage valueTemp(6);
MovingAverage valueHum(6);


void setup() {
  Wire.begin(SDA_PIN, SCL_PIN, 10000); // speed has to be this low to accomodate the AGS10 sensor
  Serial.begin(115200);
  pinMode(2, OUTPUT);
 
  delay(2000);
  
  if(!ccs.begin()){
    Serial.println("Failed to start CCS811 sensor! Please check your wiring.");    
  }
 
  if (!ccs.available()) {
    Serial.println("CCS811 timeout during startup");
  }
  if (! aht.begin()) {
    Serial.println("Could not find AHT? Check wiring");
    
  }
   
  readSensors(); // makes all sensor readings at startup
  
}

void loop() {
    
  if(millis() - oldtimeled > 200){ // if this LED stops blinking, the program has hang somewhere
    oldtimeled+= 200;
    digitalWrite(2, !digitalRead(2));
  }

  
  if(millis() - sensorsTime >= 5000){
    sensorsTime+= 5000;

    // All sensor readings here >> 
    readSensors();
    
    smoothTemp = valueTemp.update(readTempAHT21);
    smoothHum = valueHum.update(readHumAHT21);
    smoothCCS811 = valueCCS811.update(readCCS811);
    smoothAGS10 = valueAGS10.update(readAGS10);
     
    char buf[80];
    snprintf(buf, sizeof(buf), "Temperature:%.2f,Humidity:%.2f,CCS811:%.2f,AGS10:%.2f",
         smoothTemp, smoothHum, smoothCCS811, smoothAGS10);
    Serial.println(buf);
    
  }
}

void readSensors(){ // do all sensors readings here  
  
  // We first get humidity and temperature from AHT21, so that
  // we can feed that into CCS811  
  if (aht.begin()) {
    aht.getEvent(&humidity, &temp);// populate temp and humidity AHT21 objects with fresh data
    readTempAHT21 = temp.temperature;
    readHumAHT21 = humidity.relative_humidity;
  } else {
    readTempAHT21 = 0;
    readHumAHT21 = 0;
  }
  // get AGS10 TVOC (sensor presence/verification is embedded in the function)
  readAGS10  = read_ags10();

  // get CCS811 eCO2
  if(ccs.available()){
    ccs.setEnvironmentalData(smoothHum, smoothTemp); // humidity, temperature
    if(!ccs.readData()){
      readCCS811 = ccs.geteCO2();
    }
  }else{
    readCCS811 = 0;
  }
}
