#include <Wire.h>
#include "RTClib.h"
#include <Dusk2Dawn.h>

RTC_DS3231 rtc;

// Replace with your actual coordinates
const float LATITUDE = 51.5;     // Example: London
const float LONGITUDE = -0.13;   // Example: London
Dusk2Dawn Home(LATITUDE, LONGITUDE, 0);

int offTime = 0;

void setup() {
Serial.begin(9600);
  if (!rtc.begin()) {
    Serial.println("Couldn't find RTC");
    while (1);
  }

  if (rtc.lostPower()) {
    Serial.println("RTC lost power, setting the time!");
    // Set the date and time to compile time
    rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
    //rtc.adjust(DateTime(2026, 8, 20, 17, 35, 0)); // YYYY, MM, DD, HH, MM, SS
  }

  // Read current RTC time
  DateTime now = rtc.now();

  // Compile time (from the moment the sketch was built)
  DateTime compiled(F(__DATE__), F(__TIME__));

  // Check if RTC is invalid or way off
  // (example: more than 2 minutes difference)
  TimeSpan diff = now - compiled;

  if (abs(diff.totalseconds()) > 1) {  // 120 seconds tolerance
    Serial.println("RTC time mismatch, adjusting to compile time...");
    rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
  } else {
    Serial.println("RTC time looks valid, keeping current value.");
  }
}

void loop() {
  DateTime now = rtc.now();
  bool inBST = isBST(now); 
  int sunrise = 0;
  int sunset = 0; 
  String dateFormat = "";

  // Get current time in minutes since midnight
  int currentMinutes = now.hour() * 60 + now.minute();

  // Get today's sunrise and sunset times in minutes since midnight (local time UTC)
  if (inBST) {
    sunrise = Home.sunrise(now.year(), now.month(), now.day(), 0) + 60;
    sunset = Home.sunset(now.year(), now.month(), now.day(), 0) + 60;
    dateFormat = "BST";
  } else {
    sunrise = Home.sunrise(now.year(), now.month(), now.day(), 0);
    sunset = Home.sunset(now.year(), now.month(), now.day(), 0);
    dateFormat = "GMT";
  }

  if(sunset < 1320){
    offTime = 1320;
  } else {
    offTime = sunset + 60;
  }

  // Debug info
  Serial.print("Now: ");
  Serial.print(now.timestamp(DateTime::TIMESTAMP_TIME));
  Serial.print(" | Sunrise: ");
  Serial.print(sunrise / 60);
  Serial.print(":");
  Serial.print(sunrise % 60);
  Serial.print(" | Sunset: ");
  Serial.print(sunset / 60);
  Serial.print(":");
  Serial.print(sunset % 60);
  Serial.print(" | Off-Time: ");
  Serial.print(offTime / 60);
  Serial.print(":");
  Serial.print(offTime % 60);
  Serial.println(" | " + dateFormat);

  delay(60000);  // Check once per minute
}

  bool isBST(DateTime now) {
  int year = now.year();
  int month = now.month();
  int day = now.day();
  int hour = now.hour();

  // BST is only in effect from the last Sunday in March to the last Sunday in October
  if (month < 3 || month > 10) {
    return false; // January, February, November, December
  }

  if (month > 3 && month < 10) {
    return true; // April to September
  }

  // Calculate the last Sunday of March
  if (month == 3) {
    // Last Sunday of March
    int lastSunday = 31 - (DateTime(year, 3, 31).dayOfTheWeek());
    if (day > lastSunday) return true;
    if (day < lastSunday) return false;
    return hour >= 1; // On the transition day, BST starts at 1:00 AM GMT
  }

  // Calculate the last Sunday of October
  if (month == 10) {
    int lastSunday = 31 - (DateTime(year, 10, 31).dayOfTheWeek());
    if (day < lastSunday) return true;
    if (day > lastSunday) return false;
    return hour < 2; // On the transition day, BST ends at 2:00 AM BST
  }

  return false; // fallback
}
