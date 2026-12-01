#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "graphics.h"

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET    -1
#define SCREEN_ADDRESS 0x3C

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

#define VRX_PIN 32
#define VRY_PIN 33
#define BTN 23
#define buzzer 4

#define LEFT_THRESHOLD_LARGE 50
#define LEFT_THRESHOLD_SMALL 900
#define RIGHT_THRESHOLD_LARGE 4000
#define RIGHT_THRESHOLD_SMALL 3100
#define UP_THRESHOLD_LARGE 50
#define UP_THRESHOLD_SMALL 900
#define DOWN_THRESHOLD_LARGE 4000
#define DOWN_THRESHOLD_SMALL 3100

#define COMMAND_NO 0x00
#define COMMAND_LEFT_LARGE 0x01
#define COMMAND_RIGHT_LARGE 0x02
#define COMMAND_UP_LARGE 0x04
#define COMMAND_DOWN_LARGE 0x08
#define COMMAND_LEFT_SMALL 0x10
#define COMMAND_RIGHT_SMALL 0x20
#define COMMAND_UP_SMALL 0x40
#define COMMAND_DOWN_SMALL 0x80

int valueX = 0;
int valueY = 0;
int command = COMMAND_NO;

const int channel=0;

int shipY = 20;
int shipX = 20;
int shotX;
int shotposY=26;
int obstacleX = SCREEN_WIDTH;
int obsposY=random(20, 56);
int obsspeed=5;
bool hitshot=false;

int alien2X = SCREEN_WIDTH + 64; 
int alien2Y = random(20, 56);
int alien2DirY = 1;
bool hitAlien2 = false;
int score=0;
int highscore=0;


//background effect variables
const int num_stars=15;
int starX[num_stars];
int starY[num_stars];


enum option {menu, game};
option State=menu;


void setup() {
  pinMode(BTN, INPUT_PULLUP);
  ledcAttachChannel(buzzer, 2000, 8, channel);
  Wire.begin(21, 22);

  for(int i=0; i<num_stars; i++)
  {
    starX[i]=random(0, SCREEN_WIDTH);
    starY[i]=random(16, SCREEN_HEIGHT);
  }

  display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS);
  display.clearDisplay();
  display.display();
}

void loop() {


  switch(State)
  {
    case menu:
      handleMenu();
    break;

    case game:
      handleGame();
    break;

    default: break;
  }

  
}

void handleMenu()
{
      if(score>highscore)
        highscore=score;
      display.clearDisplay();
      display.setCursor(32, 0);
      display.setTextSize(1);
      display.setTextColor(SSD1306_WHITE);
      display.print("Space game");
      display.drawLine(0, 15, SCREEN_WIDTH, 15, SSD1306_WHITE);
      display.setTextSize(1);
      display.setTextColor(SSD1306_WHITE);
      display.setCursor(10, 25);
      display.print("Press the button");
      display.setTextSize(1);
      display.setCursor(20, 45);
      display.print("High score: ");
      display.print(highscore);
      display.display();

      if(digitalRead(BTN) == LOW)
      {
        int countdown = 3;
        while(countdown >= 0)
        {
          display.clearDisplay();
          display.setTextSize(2);
          display.setTextColor(SSD1306_WHITE);
          display.setCursor(60, 25);
          display.print(countdown);
          display.display();
          delay(1000);
          countdown--;
        }
        
        shipY = 20;
        shipX = 20;
        score = 0;
        obstacleX = SCREEN_WIDTH;
        obsposY = random(20, 56);
        hitshot = false;

        alien2X = SCREEN_WIDTH + 64; 
        alien2Y = random(20, 56);
        hitAlien2 = false;

        shotX = 139;
        shotposY = 26;
        obsspeed=5;
        State=game;
      }
}

void handleGame()
{
  valueX = analogRead(VRX_PIN);
  valueY = analogRead(VRY_PIN);
  command = COMMAND_NO;

  //joystick control
  if (valueX < LEFT_THRESHOLD_SMALL)
  {
    if (valueX < LEFT_THRESHOLD_LARGE)
    {
      command |= COMMAND_LEFT_LARGE;
    }
    else
      command |= COMMAND_LEFT_SMALL;
  }
  else if (valueX > RIGHT_THRESHOLD_SMALL) 
  {
    if (valueX > RIGHT_THRESHOLD_LARGE) 
    {
      command |= COMMAND_RIGHT_LARGE;
    }
    else
      command |= COMMAND_RIGHT_SMALL;
  }

  if (valueY < UP_THRESHOLD_SMALL) 
  { 
    if (valueY < UP_THRESHOLD_LARGE) 
    { 
      command |= COMMAND_UP_LARGE;
    }
    else
      command |= COMMAND_UP_SMALL;
  }
  else if (valueY > DOWN_THRESHOLD_SMALL) 
  {
    if (valueY > DOWN_THRESHOLD_LARGE) 
    {
      command |= COMMAND_DOWN_LARGE;
    }
    else
      command |= COMMAND_DOWN_SMALL;
  }

  if (command & COMMAND_LEFT_LARGE) shipX -= 3;
  if (command & COMMAND_RIGHT_LARGE) shipX += 3;
  if (command & COMMAND_UP_LARGE) shipY -= 3;
  if (command & COMMAND_DOWN_LARGE) shipY += 3;
  if (command & COMMAND_LEFT_SMALL) shipX -= 1;
  if (command & COMMAND_RIGHT_SMALL) shipX += 1;
  if (command & COMMAND_UP_SMALL) shipY -= 1;
  if (command & COMMAND_DOWN_SMALL) shipY += 1;

  if (shipX < 0) shipX = 0;
  if (shipX > SCREEN_WIDTH - 16) shipX = SCREEN_WIDTH - 16;
  if (shipY < 15) shipY = 16;
  if (shipY > SCREEN_HEIGHT - 16) shipY = SCREEN_HEIGHT - 16;
  
  //shot
  shotX += 5 + obsspeed/5;
  if (shotX > 138 && digitalRead(BTN) == LOW) {
    shotX = shipX;
    shotposY = shipY + 6;
    hitshot = false;
    
    playLaserSound();
  }


  //enemy movement
  obstacleX-=obsspeed/5;

  alien2X -= obsspeed/5;
  alien2Y += alien2DirY;
  if (alien2Y <= 18 || alien2Y >= 56) {
    alien2DirY = -alien2DirY;
  }

  //game over logic
  if (obstacleX < -10 || alien2X < -10) {
    display.clearDisplay();
    display.setTextSize(2);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(5, 25);
    display.print("Game Over");
    display.setTextSize(1);
    display.setCursor(34, 45);
    display.print("Score: ");
    display.print(score);
    display.display();
    playGameOverSound();
    delay(2000);
    State=menu;
    return;
  }

  //hit alien
  if (!hitshot) {
    if (shotX < obstacleX + 8 && 
        shotX + 10 > obstacleX && 
        shotposY < obsposY + 8 && 
        shotposY + 3 > obsposY) {
          
      hitshot = true;
      obstacleX = SCREEN_WIDTH;
      obsposY = random(20, 56);
      score++;
      obsspeed++;
      if (score % 20 == 0)
        obsspeed = max(5, obsspeed / 2);
      playHitSound();
    }
  }

  //hit ufo
  if (!hitshot) {
    if (shotX < alien2X + 8 && 
        shotX + 10 > alien2X && 
        shotposY < alien2Y + 8 && 
        shotposY + 3 > alien2Y) {
          
      alien2X = SCREEN_WIDTH + random(20, 50);
      alien2Y = random(20, 56);
      score++;
      playHitSound();
    }
  }
 


  //Clear Display
  display.clearDisplay();

  //background
  updateStars();
  
  //score
  display.setCursor(1, 0);
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.print("Score: ");
  display.print(score);
  
  //Draw ship 
  display.drawBitmap(shipX, shipY, spaceship, 16, 16, SSD1306_WHITE);

  //Draw line
  display.drawLine(0, 15, SCREEN_WIDTH, 15, SSD1306_WHITE);

  // Draw shot
  if(!hitshot)
    display.fillRect(shotX, shotposY, 10, 3, SSD1306_WHITE);

  //Draw enemies 
  display.drawBitmap(obstacleX, obsposY, alien, 8, 8, SSD1306_WHITE);
  display.drawBitmap(alien2X, alien2Y, ufo, 8, 8, SSD1306_WHITE);
  
  display.display();
  delay(30);
}
