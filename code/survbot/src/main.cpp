#include <Arduino.h>
#include <WiFi.h>
#include <sstream>
#include "LittleFS.h"
#include <ESPAsyncWebServer.h>

enum Direction
{
  STOP,
  UP,
  DOWN,
  LEFT,
  RIGHT,
  UP_LEFT,
  UP_RIGHT,
  DOWN_LEFT,
  DOWN_RIGHT,
  TURN_LEFT,
  TURN_RIGHT
};

#define FRONT_RIGHT_MOTOR 0
#define BACK_RIGHT_MOTOR 1
#define FRONT_LEFT_MOTOR 2
#define BACK_LEFT_MOTOR 3

#define FORWARD 1
#define BACKWARD -1

// Set your Static IP address
IPAddress local_IP(192, 168, 1, 11); // typical SoftAP default
IPAddress gateway(192, 168, 1, 11);
IPAddress subnet(255, 255, 255, 0);

static const int pan = 13; // 13
// static const int tilt = 12;

void setServo(int pin, int pwmChannel = 0, int freq = 50, int resolution = 16)
{
  ledcSetup(pwmChannel, freq, resolution);
  ledcAttachPin(pin, pwmChannel);
}

void setServoAngle(int angle, int pwmChannel = 0)
{
  int minUs = 500;
  int maxUs = 2400;
  int us = map(angle, 0, 180, minUs, maxUs);
  int duty = (int)((us / 20000.0) * 65535);
  ledcWrite(pwmChannel, duty);
}

struct MOTOR_PINS
{
  int pinIN1;
  int pinIN2;
};

std::vector<MOTOR_PINS> motorPins =
    {
        {19, 21}, // mtr1
        {22, 23}, // mtr2 23
        {17, 18}, // mtr3
        {4, 16},  // mtr4
};

const char *ssid = "survbot";
const char *password = "12345678";

AsyncWebServer server(80);
AsyncWebSocket ws("/ws");

void rotateMotor(int motorNumber, int motorDirection, int motorSpeed = 150)
{
  if (motorDirection == FORWARD)
  {
    analogWrite(motorPins[motorNumber].pinIN1, motorSpeed);
    analogWrite(motorPins[motorNumber].pinIN2, 0);
  }
  else if (motorDirection == BACKWARD)
  {
    analogWrite(motorPins[motorNumber].pinIN1, 0);
    analogWrite(motorPins[motorNumber].pinIN2, motorSpeed);
  }
  else
  {
    analogWrite(motorPins[motorNumber].pinIN1, motorSpeed);
    analogWrite(motorPins[motorNumber].pinIN2, motorSpeed);
  }
}



void processCarMovement(int inputValue)
{
  // Serial.printf("Got value as %s %d\n", inputValue);
  switch (inputValue)
  {

  case UP:
    rotateMotor(FRONT_RIGHT_MOTOR, FORWARD);
    rotateMotor(BACK_RIGHT_MOTOR, FORWARD);
    rotateMotor(FRONT_LEFT_MOTOR, FORWARD);
    rotateMotor(BACK_LEFT_MOTOR, FORWARD);
    Serial.println("move up");
    break;

  case DOWN:
    rotateMotor(FRONT_RIGHT_MOTOR, BACKWARD);
    rotateMotor(BACK_RIGHT_MOTOR, BACKWARD);
    rotateMotor(FRONT_LEFT_MOTOR, BACKWARD);
    rotateMotor(BACK_LEFT_MOTOR, BACKWARD);
    Serial.println("move down");
    break;

  case LEFT:
    rotateMotor(FRONT_RIGHT_MOTOR, FORWARD);
    rotateMotor(BACK_RIGHT_MOTOR, BACKWARD);
    rotateMotor(FRONT_LEFT_MOTOR, BACKWARD);
    rotateMotor(BACK_LEFT_MOTOR, FORWARD);
    Serial.println("move left");
    break;

  case RIGHT:
    rotateMotor(FRONT_RIGHT_MOTOR, BACKWARD);
    rotateMotor(BACK_RIGHT_MOTOR, FORWARD);
    rotateMotor(FRONT_LEFT_MOTOR, FORWARD);
    rotateMotor(BACK_LEFT_MOTOR, BACKWARD);
    Serial.println("move right");
    break;

  case UP_LEFT:
    rotateMotor(FRONT_RIGHT_MOTOR, FORWARD);
    rotateMotor(BACK_RIGHT_MOTOR, STOP);
    rotateMotor(FRONT_LEFT_MOTOR, STOP);
    rotateMotor(BACK_LEFT_MOTOR, FORWARD);
    Serial.println("move up left");
    break;

  case UP_RIGHT:
    rotateMotor(FRONT_RIGHT_MOTOR, STOP);
    rotateMotor(BACK_RIGHT_MOTOR, FORWARD);
    rotateMotor(FRONT_LEFT_MOTOR, FORWARD);
    rotateMotor(BACK_LEFT_MOTOR, STOP);
    Serial.println("move up right");
    break;

  case DOWN_LEFT:
    rotateMotor(FRONT_RIGHT_MOTOR, STOP);
    rotateMotor(BACK_RIGHT_MOTOR, BACKWARD);
    rotateMotor(FRONT_LEFT_MOTOR, BACKWARD);
    rotateMotor(BACK_LEFT_MOTOR, STOP);
    Serial.println("move down left");
    break;

  case DOWN_RIGHT:
    rotateMotor(FRONT_RIGHT_MOTOR, BACKWARD);
    rotateMotor(BACK_RIGHT_MOTOR, STOP);
    rotateMotor(FRONT_LEFT_MOTOR, STOP);
    rotateMotor(BACK_LEFT_MOTOR, BACKWARD);
    Serial.println("move down right");
    break;

  case TURN_LEFT:
    rotateMotor(FRONT_RIGHT_MOTOR, FORWARD);
    rotateMotor(BACK_RIGHT_MOTOR, FORWARD);
    rotateMotor(FRONT_LEFT_MOTOR, BACKWARD);
    rotateMotor(BACK_LEFT_MOTOR, BACKWARD);
    Serial.println("turn left");
    break;

  case TURN_RIGHT:
    rotateMotor(FRONT_RIGHT_MOTOR, BACKWARD);
    rotateMotor(BACK_RIGHT_MOTOR, BACKWARD);
    rotateMotor(FRONT_LEFT_MOTOR, FORWARD);
    rotateMotor(BACK_LEFT_MOTOR, FORWARD);
    Serial.println("turn right");
    break;

  case STOP:
    rotateMotor(FRONT_RIGHT_MOTOR, STOP);
    rotateMotor(BACK_RIGHT_MOTOR, STOP);
    rotateMotor(FRONT_LEFT_MOTOR, STOP);
    rotateMotor(BACK_LEFT_MOTOR, STOP);

    break;

  default:
    rotateMotor(FRONT_RIGHT_MOTOR, STOP);
    rotateMotor(BACK_RIGHT_MOTOR, STOP);
    rotateMotor(FRONT_LEFT_MOTOR, STOP);
    rotateMotor(BACK_LEFT_MOTOR, STOP);
    break;
  }
}

void handleRoot(AsyncWebServerRequest *request)
{
  request->send(LittleFS, "/control.html", "text/html");
}

void handleNotFound(AsyncWebServerRequest *request)
{
  request->send(404, "text/plain", "File Not Found");
}

void onWebSocketEvent(AsyncWebSocket *server,
                      AsyncWebSocketClient *client,
                      AwsEventType type,
                      void *arg,
                      uint8_t *data,
                      size_t len)
{
  switch (type)
  {
  case WS_EVT_CONNECT:
    Serial.printf("WebSocket client #%u connected from %s\n", client->id(), client->remoteIP().toString().c_str());

    setServoAngle(90);

    break;
  case WS_EVT_DISCONNECT:
    Serial.printf("WebSocket client #%u disconnected\n", client->id());
    processCarMovement(0);
    setServoAngle(90);

    break;
  case WS_EVT_DATA:
    AwsFrameInfo *info;
    info = (AwsFrameInfo *)arg;
    if (info->final && info->index == 0 && info->len == len && info->opcode == WS_TEXT)
    {
      std::string myData = "";
      myData.assign((char *)data, len);
      std::istringstream ss(myData);
      std::string key, value;
      std::getline(ss, key, ',');
      std::getline(ss, value, ',');
      Serial.printf("Key [%s] Value[%s]\n", key.c_str(), value.c_str());
      int valueInt = atoi(value.c_str());
      if (key == "MoveCar")
      {
        processCarMovement(valueInt);
      }
      else if (key == "Pan")
      {
        setServoAngle(valueInt);
        Serial.printf("moving sercvo pan \n");
      }
      else if (key == "Tilt")
      {
        // servo1.write(valueInt);
        Serial.printf("moving sercvo tilt\n");
      }
      /*       else if (key == "MoveCam")
            {
              processCamMovement(valueInt);
            } */
    }
    break;
  case WS_EVT_PONG:
  case WS_EVT_ERROR:
    break;
  default:
    break;
  }
}

void setUpPinModes()
{

  for (int i = 0; i < motorPins.size(); i++)
  {
    pinMode(motorPins[i].pinIN1, OUTPUT);
    pinMode(motorPins[i].pinIN2, OUTPUT);
    rotateMotor(i, STOP);
  }
}

void initLittleFS()
{
  if (!LittleFS.begin(true))
  {
    Serial.println("An error has occurred while mounting LittleFS");
  }
  Serial.println("LittleFS mounted successfully");
}

void setup(void)
{
  Serial.begin(115200);
  setUpPinModes();
  setServo(13);
  setServoAngle(90);
  if (!WiFi.softAPConfig(local_IP, gateway, subnet))
  {
    Serial.println("Failed to configure SoftAP");
  }
  WiFi.softAP(ssid, password);
  initLittleFS();

  Serial.print("AP IP address: ");
  Serial.println(WiFi.softAPIP());

  server.on("/", HTTP_GET, handleRoot);
  server.onNotFound(handleNotFound);

  ws.onEvent(onWebSocketEvent);
  server.addHandler(&ws);

  server.begin();
  Serial.println("HTTP server started");
}

void loop()
{
  ws.cleanupClients();
}
