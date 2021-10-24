/*
   Model Rocket Telemetry Logger Version 3

   Copyright (C) 2021 Danilo Nascimento
   GNU General Public License v3.0
   Permissions of this strong copyleft license are conditioned on making available complete source code of licensed works and modifications,
   which include larger works using a licensed work, under the same license.
   Copyright and license notices must be preserved. Contributors provide an express grant of patent rights.

   Contact information
   -------------------
   E-mail: 31519404+ndanilo8@users.noreply.github.com
*/

#include <header.h>

Chrono liftoffTimer; // time taken to detect positive liftoff
unsigned long prevLoopTime;
unsigned long currentLoopTime;

void setup()
{
  // put your setup code here, to run once:

  // initialize debuging
#if is_DEBUG
  Serial.begin(SERIAL_BAUD);
  while (!Serial)
  {
    ; // pause till we open our serial monitor
  }
  goToState(TEST);
#endif
  Wire.begin();
  SPI.begin();

  bool startupError = false;

  if (!telemetry.begin())
    startupError = true;

  if (!nav.begin())
    startupError = true;

  if (!pyro.begin())
    startupError = true;

  if (!altimeter.begin())
    startupError = true;

  if (!battery.begin())
    startupError = true;

  while (startupError == true)
  {
    // beep and light red LED
    ;
  }
}

void loop()
{
  // put your main code here, to run repeatedly:
  currentLoopTime = micros();
  data.loopTime = float(currentLoopTime - prevLoopTime) / 1000000.0f;
  prevLoopTime = currentLoopTime;

  nav.update();
  altimeter.update();
  battery.readVoltate();

  switch (data.state)
  {
  case IDLE:
    // add a radio receiver function to change state or a physical button when pressed or not pressed it changes to liftoff state (remove before flight kinda thing)
    // right now it will just forward to liftoff mode
    goToState(LIFTOFF);
    break;

  case LIFTOFF:

    if (data.imu.accel.x >= LAUNCH_ACCEL_THRESHOLD || data.altimeter.altitude >= LIFTOFF_ALTITUDE_THRESHOLD)
    {
      if (liftoffTimer.hasPassed(LAUNCH_ACCEL_TIME_THRESHOLD)) //here we add a fail safe timer so liftoff is only detect if a accel threshold is exceded for some particular time
        goToState(POWERED_ASCENT);
    }
    break;

  case POWERED_ASCENT:
    // calculate total accel of the vehicle = sqrt(x^2 + y^2 + z^2)
    data.imu.accelTotal = sqrt((data.imu.accel.x * data.imu.accel.x) + (data.imu.accel.y * data.imu.accel.y) + (data.imu.accel.z * data.imu.accel.z));

    //TODO add log2SD function here
    if (data.imu.accelTotal < ACCEL_UNPOWERED_THRESHOLD)
      goToState(MECU);

    break;

  case MECU:
    if (altimeter.detectApogge())
      goToState(APOGGE);

    break;

  case APOGGE:
    if (pyro.fire(PIN_PYRO_1_EN))
      goToState(PARACHUTE_DESCENT);

    break;

  case PARACHUTE_DESCENT:
    if (data.altimeter.altitude <= LIFTOFF_ALTITUDE_THRESHOLD) // this might not work if we get stuck on a tree or above at a house top.. then the threshold will never be reached and the system will be kept in this state: to mitigate this we could check the rocket attitute to see if its stationary or not
      goToState(LANDED);

    break;

  case LANDED:
    // BEEP and blink LED: make it easier to find!

    break;

  case ABORT:
    //not much we could do besides firing the parachute..
    data.is_abort = true; // system level flag | we could also just check the system state... lol
    break;

  case TEST:
    //debug mode
#if is_DEBUG
    telemetry.send2uart();
    // Serial.println("Yaw: ");
    // Serial.print(data.imu.eulerAngles.yaw);
    // Serial.print(", Pitch: ");
    // Serial.print(data.imu.eulerAngles.pitch);
    // Serial.print(", Roll: ");
    // Serial.print(data.imu.eulerAngles.roll);

    // Serial.println("Accel x: ");
    // Serial.print(data.imu.accel.x);
    // Serial.print(", y: ");
    // Serial.print(data.imu.accel.y);
    // Serial.print(", z: ");
    // Serial.print(data.imu.accel.z);

    // Serial.println("Gyro x: ");
    // Serial.print(data.imu.gyro.x);
    // Serial.print(", y: ");
    // Serial.print(data.imu.gyro.y);
    // Serial.print(", z:");
    // Serial.print(data.imu.gyro.z);

    // Serial.println("Altitude: ");
    // Serial.print(data.altimeter.altitude);
    // Serial.print(" , Temperature: ");
    // Serial.print(data.altimeter.temperature);
    // Serial.print(" , verticalSpeed: ");
    // Serial.print(data.altimeter.verticalVelocity);
#endif
    break;
  }
}
