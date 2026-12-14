const int LED_PIN = 9; // Пин, к которому подключен светодиод (должен поддерживать ШИМ, например 9, 10, 11)

void setup() {
  pinMode(LED_PIN, OUTPUT);
}

void loop() {
  // Плавное нарастание яркости
  for (int brightness = 0; brightness <= 255; brightness++) {
    analogWrite(LED_PIN, brightness);
    delay(10); // Задержка для плавности
  }
  
  // Плавное затухание яркости
  for (int brightness = 255; brightness >= 0; brightness--) {
    analogWrite(LED_PIN, brightness);
    delay(10);
  }
  
  delay(1000); // Пауза перед следующим циклом
}
