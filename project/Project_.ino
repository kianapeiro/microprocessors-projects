#include <MD_MAX72xx.h>
#include <SPI.h>
#include <EEPROM.h>

#define HARDWARE_TYPE MD_MAX72XX::FC16_HW
#define MAX_DEVICES 4
#define CS_PIN 10
#define BTN_LEFT  2
#define BTN_RIGHT 3
#define BTN_UP    4
#define BTN_DOWN  5
#define BTN_FIRE  6

MD_MAX72XX ledMatrix(HARDWARE_TYPE, CS_PIN, MAX_DEVICES);

bool displayArray[16][16];
int spaceshipRow = 15;
int spaceshipCol = 7;
int bulletRow = -1;
int bulletCol = -1;

void clearArray() {
  for (int i = 0; i < 16; i++) {
    for (int j = 0; j < 16; j++) {
      displayArray[i][j] = false;
    }
  }
}

void updateMatrix() {
  ledMatrix.clear();
  for (int row = 0; row < 16; row++) {
    for (int col = 0; col < 16; col++) {
      int device, rowInDevice, colInDevice;
      if (row < 8 && col < 8) {
        device = 1;
        rowInDevice = row;
        colInDevice = col;
      } else if (row < 8 && col >= 8) {
        device = 0;
        rowInDevice = row;
        colInDevice = col-8;
      } else if (row >= 8 && col < 8) {
        device = 3;
        rowInDevice = row-8;
        colInDevice = col;
      } else {
        device = 2;
        rowInDevice = row-8;
        colInDevice = col-8;
      }
      ledMatrix.setPoint(rowInDevice, colInDevice+(device*8), displayArray[row][col]);
    }
  }
}

void createAliens() {
  int aliensCreated = 0;
  clearArray();
  while (aliensCreated < 16) {
    int row = random(0, 7);
    int col = random(1, 15);
    if (!displayArray[row][col]) {
      displayArray[row][col] = true;
      aliensCreated++;
    }
  }
}

void drawSpaceship() {
  displayArray[spaceshipRow][spaceshipCol - 1] = true;
  displayArray[spaceshipRow][spaceshipCol] = true;
  displayArray[spaceshipRow][spaceshipCol + 1] = true;
  displayArray[spaceshipRow - 1][spaceshipCol] = true;
}

void clearSpaceship() {
  displayArray[spaceshipRow][spaceshipCol - 1] = false;
  displayArray[spaceshipRow][spaceshipCol] = false;
  displayArray[spaceshipRow][spaceshipCol + 1] = false;
  displayArray[spaceshipRow - 1][spaceshipCol] = false;
}

void moveSpaceship(int dx, int dy) {
  int newRow = spaceshipRow + dy;
  int newCol = spaceshipCol + dx;
  if (newCol - 1 < 0 || newCol + 1 >= 16) return;
  if (newRow < 9 || newRow >= 16) return;
  clearSpaceship();
  spaceshipRow = newRow;
  spaceshipCol = newCol;
  drawSpaceship();
}

void fireBullet() {
  if (bulletRow == -1) {
    bulletRow = spaceshipRow - 2;
    bulletCol = spaceshipCol;
  }
}

void updateBullet() {
  if (bulletRow == -1) return;
  displayArray[bulletRow][bulletCol] = false;
  bulletRow--;
  if (bulletRow >= 0 && displayArray[bulletRow][bulletCol]) {
    displayArray[bulletRow][bulletCol] = false;
    bulletRow = -1;
  }
  if (bulletRow < 0) {
    bulletRow = -1;
  } else {
    displayArray[bulletRow][bulletCol] = true;
  }
}

bool areAliensLeft() {
  for (int row = 0; row < 8; row++) {
    for (int col = 0; col < 16; col++) {
      if (displayArray[row][col]) return true;
    }
  }
  return false;
}

void resetGame() {
  ledMatrix.clear();
  delay(1000);
  createAliens();
  bulletRow = -1;
  spaceshipRow = 15;
  spaceshipCol = 7;
  drawSpaceship();
}

void setup() {
  ledMatrix.begin();
  ledMatrix.clear();
  pinMode(BTN_LEFT, INPUT_PULLUP);
  pinMode(BTN_RIGHT, INPUT_PULLUP);
  pinMode(BTN_UP, INPUT_PULLUP);
  pinMode(BTN_DOWN, INPUT_PULLUP);
  pinMode(BTN_FIRE, INPUT_PULLUP);
  unsigned long prevSeed = EEPROM.read(0) + millis() + micros();
  randomSeed(prevSeed);
  EEPROM.write(0, random(1, 255));
  createAliens();
  drawSpaceship();
  updateMatrix();
}

void loop() {
  if (digitalRead(BTN_LEFT) == LOW) moveSpaceship(1, 0);
  if (digitalRead(BTN_RIGHT) == LOW) moveSpaceship(-1, 0);
  if (digitalRead(BTN_UP) == LOW) moveSpaceship(0, -1);
  if (digitalRead(BTN_DOWN) == LOW) moveSpaceship(0, 1);
  if (digitalRead(BTN_FIRE) == LOW) fireBullet();
  updateBullet();
  if (!areAliensLeft()) {
    resetGame();
  }
  updateMatrix();
  delay(100);
}