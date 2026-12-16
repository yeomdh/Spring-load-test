// ============================================================================
//            Lycoming Engine Valve Spring Tension Check.
//  Using the load cell YZC-1B 100Kg & HX711 module for spring tension check.
//         The I2C 16x2 LiquidCrystal display driver & HM-10 Bluetooth.
// ============================================================================ 
//  The circuit (I2C, Updated Pin Map & Bluetooth):
//  * LCD SDA pin to Arduino Analog pin A4
//  * LCD SCL pin to Arduino Analog pin A5
//  * LCD VCC pin to 5V
//  * LCD GND pin to ground
//  * YZC-1B Loadcell Red to HX711 E+ / VCC
//  * YZC-1B Loadcell Black to HX711 E- / Signal +
//  * YZC-1B Loadcell Green to HX711 A+ / Signal -
//  * YZC-1B Loadcell White to HX711 A- / GND
//  * HX711 DOUT pin to Arduino digital pin 6
//  * HX711 SCK pin to Arduino digital pin 5
//  * HX711 GND pin to Arduino GND
//  * HX711 VCC pin to 5V
//  * Reset Button pin to digital pin 4 (with internal pull-up)
//  * Reset Button other pin to ground
//  * HM-10 Bluetooth TX to Arduino digital pin 2 (SoftwareSerial RX)
//  * HM-10 Bluetooth RX to Arduino digital pin 3 (SoftwareSerial TX)
// ============================================================================

// 라이브러리 불러오기
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <HX711.h>
#include <SoftwareSerial.h>                     // 블루투스 통신용 라이브러리

// 로드셀 및 블루투스 핀 정의
const int LOADCELL_DOUT_PIN = 6;
const int LOADCELL_SCK_PIN = 5;
const int RESET_BUTTON_PIN = 4;                 // 영점 리셋 버튼 핀

// 소프트웨어 시리얼 핀 설정 (RX: 2번, TX: 3번)
SoftwareSerial BTSerial(2, 3); 

HX711 scale;

// 로드셀 캘리브레이션 팩터 (Calibration Factor)
float calibration_factor = 39500.0;             // *참고: 무게의 추를 달아보며 정확한 값으로 수정

// I2C LCD 설정 (주소: 0x27 또는 0x3F, 16글자 2줄)
LiquidCrystal_I2C lcd(0x27, 16, 2);

void setup() {
  // 블루투스 통신 시작 (HM-10 기본 통신 속도: 9600)
  BTSerial.begin(9600);

  // LCD 초기화 및 백라이트 켜기
  lcd.init();
  lcd.backlight();
  
  // 첫 번째 줄은 고정 출력
  lcd.setCursor(0, 0);
  lcd.print("*SPRING TENSION*");
  
  // 버튼 및 로드셀 설정
  pinMode(RESET_BUTTON_PIN, INPUT_PULLUP);
  scale.begin(LOADCELL_DOUT_PIN, LOADCELL_SCK_PIN);

  // 두 번째 줄만 흐르게 하는 문자열 설정
  String longMessage = "     YZC-1B 100kg Spring Tension Meter Initializing............";
  int messageLength = longMessage.length();
  
  // 문자열을 16글자씩 끊어서 두 번째 줄에 출력하는 반복문
  for (int i = 0; i <= messageLength - 16; i++) {
    lcd.setCursor(0, 1);
    // 긴 문자열에서 i번째부터 16글자만 잘라서 출력
    lcd.print(longMessage.substring(i, i + 16)); 
    delay(200);                                  // 흘러가는 속도 조절
  }

  // 센서 안정화 및 초기 영점(Tare) 잡기
  scale.set_scale();
  scale.tare();                     
  scale.set_scale(calibration_factor);
  delay(1000);
  
  // 준비 완료 메시지 출력
  lcd.setCursor(0, 1);
  lcd.print(" Ready to check ");
}

void loop() {
  // 리셋 버튼이 눌렸는지 확인 (LOW가 되면 버튼이 눌린 것)
  if (digitalRead(RESET_BUTTON_PIN) == LOW) {
    lcd.setCursor(0, 1);
    lcd.print("Reset to 0.0 lbs");
    scale.tare();                               // 현재 하중을 0으로 재설정
    delay(2000);                                // 디바운싱 딜레이
    
    lcd.setCursor(0, 1);
    lcd.print(" Ready to check ");               // 줄 전체 덮어쓰기로 잔상 방지
    delay(2000);
  }

  // 현재 Spring Tension 값 읽기
  float tension_kg = scale.get_units(5);         // 5번 읽어서 평균값 저장
  float tension_lbs = tension_kg * 2.20462;      // 1 kg = 2.20462 lbs

  // LCD 모니터 출력 (자릿수에 따른 커서 위치 조정)
  lcd.setCursor(0, 1);
  lcd.print("                ");                 // 두 번째 줄 잔상 지우기용 공백 출력

  if (tension_lbs < 0.0) {
    lcd.setCursor(4, 1);
  } 
  else if (tension_lbs >= 0 && tension_lbs <= 9.9) {
    lcd.setCursor(5, 1);
  } 
  else if (tension_lbs > 9.9 && tension_lbs <= 99.9) {
    lcd.setCursor(4, 1);
  } 
  else {
    lcd.setCursor(3, 1);
  }

  lcd.print(tension_lbs, 1); 
  lcd.print(" lbs");

  // 블루투스로 장력 숫자 값만 전송 ... 줄비꿈 없음
  BTSerial.print(tension_lbs, 1);

  delay(200);                                    // 측정 주기 조절
}