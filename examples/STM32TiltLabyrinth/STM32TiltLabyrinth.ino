#include <Wire.h>

// ========================================
// STM32 - ANSI Tilt Labyrinth
// B-L475E-IOT01A (STM32L475VG) / on-board LSM6DSL
// Terminal: ANSI/VT100, 115200 baud via ST-LINK Virtual COM port
//
// Arduino IDE: install "STM32 MCU based boards" (STM32duino core),
//   Board: "Discovery" -> Board part number: "B-L475E-IOT01A"
//   Upload method: "STM32CubeProgrammer (SWD)" or "Mass Storage"
// No extra libraries needed: the LSM6DSL is driven directly over I2C.
// ========================================

#define ESC "\x1B["

// ANSI 256-colour palette
#define RESET    ESC "0m"
#define BOLD     ESC "1m"
#define DIM      ESC "2m"
#define BLUE     ESC "38;5;39m"
#define CYAN     ESC "38;5;51m"
#define GREEN    ESC "38;5;46m"
#define YELLOW   ESC "38;5;226m"
#define RED      ESC "38;5;196m"
#define WHITE    ESC "38;5;255m"
#define GREY     ESC "38;5;245m"
#define WALLBG   ESC "48;5;24m"
#define FLOORBG  ESC "48;5;234m"
#define PLAYERBG ESC "48;5;220m"
#define HAZARDBG ESC "48;5;160m"
#define GOALBG   ESC "48;5;28m"

// ========================================
// Board hardware
// ========================================

// LSM6DSL sits on I2C2: SDA = PB11, SCL = PB10, address 0x6A.
TwoWire imuI2C(PB11, PB10);

const uint8_t LSM6DSL_ADDR     = 0x6A;
const uint8_t REG_WHO_AM_I     = 0x0F;  // reads 0x6A
const uint8_t REG_CTRL1_XL     = 0x10;
const uint8_t REG_CTRL3_C      = 0x12;
const uint8_t REG_OUTX_L_XL    = 0x28;

// Blue user button (PC13, active low) recalibrates; green LED2 (PB14)
// flashes when a hazard is hit.
#ifndef USER_BTN
#define USER_BTN PC13
#endif
#ifndef LED_BUILTIN
#define LED_BUILTIN PB14
#endif

bool imuOk = false;

// ========================================
// Game state
// ========================================

const byte W = 21;
const byte H = 11;

const byte TOP = 6;
const byte LEFT = 5;

// Each maze cell occupies two terminal columns.
const char* maze[H] = {
  "#####################",
  "#     #             #",
  "# ### # ##### ##### #",
  "#   #   #     #     #",
  "### ##### ### # ### #",
  "#   #     #   #   # #",
  "# ### ##### ##### # #",
  "#     #       #     #",
  "# ### # ##### # ### #",
  "#   #         #     #",
  "#####################"
};

int px, py;
int startX, startY;
int goalX, goalY;

int zeroX = 0;
int zeroY = 0;

int tiltX = 0;
int tiltY = 0;

int level = 1;
int lives = 3;
int score = 0;
int steps = 0;

bool paused = false;
bool gameOver = false;

unsigned long startTime = 0;
unsigned long lastMove = 0;
unsigned long lastHUD = 0;
unsigned long pausedAt = 0;

// LSM6DSL at +/-2 g gives 16384 counts per g, the same scale as
// CurieIMU at range 2, so the original threshold still applies.
const int THRESHOLD = 2800;
const unsigned long MOVE_MS = 145;

// Change signs (or swap axes in readAccel) if movement is reversed.
const int X_DIR = -1;
const int Y_DIR = 1;

// ========================================
// LSM6DSL accelerometer (minimal driver)
// ========================================

bool imuWrite(uint8_t reg, uint8_t value) {
  imuI2C.beginTransmission(LSM6DSL_ADDR);
  imuI2C.write(reg);
  imuI2C.write(value);
  return imuI2C.endTransmission() == 0;
}

bool imuRead(uint8_t reg, uint8_t* buf, uint8_t len) {
  imuI2C.beginTransmission(LSM6DSL_ADDR);
  imuI2C.write(reg);
  if (imuI2C.endTransmission(false) != 0) return false;
  if (imuI2C.requestFrom(LSM6DSL_ADDR, len) != len) return false;
  for (uint8_t i = 0; i < len; i++) buf[i] = imuI2C.read();
  return true;
}

bool imuBegin() {
  imuI2C.begin();
  imuI2C.setClock(400000);

  uint8_t id = 0;
  if (!imuRead(REG_WHO_AM_I, &id, 1) || id != 0x6A) return false;

  // CTRL3_C: BDU (block data update) + IF_INC (auto-increment address)
  if (!imuWrite(REG_CTRL3_C, 0x44)) return false;
  // CTRL1_XL: ODR 104 Hz, full scale +/-2 g
  if (!imuWrite(REG_CTRL1_XL, 0x40)) return false;

  delay(20);
  return true;
}

void readAccel(int& x, int& y, int& z) {
  uint8_t b[6];
  if (!imuOk || !imuRead(REG_OUTX_L_XL, b, 6)) {
    x = zeroX;
    y = zeroY;
    z = 0;
    return;
  }
  x = (int16_t)(b[0] | (b[1] << 8));
  y = (int16_t)(b[2] | (b[3] << 8));
  z = (int16_t)(b[4] | (b[5] << 8));
}

// ========================================
// Terminal control
// ========================================

void cursor(byte row, byte col) {
  Serial.print(ESC);
  Serial.print(row);
  Serial.print(';');
  Serial.print(col);
  Serial.print('H');
}

void terminalInit() {
  Serial.print(ESC "0m");
  Serial.print(ESC "2J");
  Serial.print(ESC "H");
  Serial.print(ESC "?25l"); // Hide cursor
  Serial.print(ESC "?7l");  // Disable line wrap
}

void clearLine(byte row) {
  cursor(row, 1);
  Serial.print(ESC "2K");
}

void status(const char* message,
            const char* colour = CYAN) {
  clearLine(22);
  cursor(22, 5);
  Serial.print(colour);
  Serial.print(message);
  Serial.print(RESET);
}

// ========================================
// Calibration
// ========================================

void calibrate() {
  int x, y, z;
  long sx = 0;
  long sy = 0;

  if (!imuOk) {
    status("LSM6DSL not found on I2C2 - check board!", RED);
    return;
  }

  status("Hold board still: calibrating...", YELLOW);

  delay(350);

  for (int i = 0; i < 80; i++) {
    readAccel(x, y, z);
    sx += x;
    sy += y;
    delay(15);
  }

  zeroX = sx / 80;
  zeroY = sy / 80;

  status("Calibration complete.", GREEN);
}

// ========================================
// Maze rendering
// ========================================

bool isHazard(int x, int y) {
  return (x == 3 && y == 3) ||
         (x == 9 && y == 7);
}

void drawCell(int x, int y) {
  cursor(TOP + y, LEFT + x * 2);

  if (x == px && y == py) {
    Serial.print(PLAYERBG);
    Serial.print(ESC "30m");
    Serial.print(BOLD "[]" RESET);
    return;
  }

  if (x == goalX && y == goalY) {
    Serial.print(GOALBG WHITE BOLD);
    Serial.print("<>");
    Serial.print(RESET);
    return;
  }

  if (isHazard(x, y)) {
    Serial.print(HAZARDBG WHITE BOLD);
    Serial.print("!!");
    Serial.print(RESET);
    return;
  }

  if (maze[y][x] == '#') {
    Serial.print(WALLBG BLUE);
    Serial.print("##");
    Serial.print(RESET);
  } else {
    Serial.print(FLOORBG "  " RESET);
  }
}

void drawFrame() {
  terminalInit();

  cursor(2, 5);
  Serial.print(BOLD CYAN);
  Serial.print("STM32  /  TILT LABYRINTH");
  Serial.print(RESET);

  cursor(3, 5);
  Serial.print(GREY);
  Serial.print("==========================================");
  Serial.print(RESET);

  cursor(5, 5);
  Serial.print(DIM WHITE);
  Serial.print("TILT TO NAVIGATE");
  Serial.print(RESET);

  for (int y = 0; y < H; y++) {
    for (int x = 0; x < W; x++) {
      drawCell(x, y);
    }
  }

  cursor(18, 5);
  Serial.print(BOLD WHITE);
  Serial.print("LEVEL     LIVES     SCORE     TIME");
  Serial.print(RESET);

  cursor(21, 5);
  Serial.print(GREY);
  Serial.print("[R] Restart  [C]/Blue btn Calibrate  [P] Pause");
  Serial.print(RESET);

  cursor(24, 5);
  Serial.print(DIM);
  Serial.print("Yellow: player  Green: exit  Red: hazard");
  Serial.print(RESET);

  status("Reach the green exit!", GREEN);
}

// ========================================
// HUD
// ========================================

void drawBar(int value) {
  int n = constrain(abs(value) / 1600, 0, 8);

  Serial.print(value < 0 ? "<" : ">");
  Serial.print(CYAN);

  for (int i = 0; i < 8; i++) {
    Serial.print(i < n ? '=' : '.');
  }

  Serial.print(RESET);
}

void drawHUD() {
  cursor(19, 5);
  Serial.print(ESC "2K");

  cursor(19, 5);
  Serial.print(BOLD CYAN);
  Serial.print("  ");
  Serial.print(level);
  Serial.print("         ");

  Serial.print(RED);
  for (int i = 0; i < 3; i++) {
    Serial.print(i < lives ? '*' : '.');
  }

  Serial.print(WHITE);
  Serial.print("       ");
  Serial.print(score);
  Serial.print("       ");

  Serial.print(YELLOW);
  Serial.print((millis() - startTime) / 1000);
  Serial.print("s");

  Serial.print(RESET);

  // Display live tilt as two simple bar meters.
  cursor(20, 5);
  Serial.print(ESC "2K");
  cursor(20, 5);

  Serial.print(GREY "X " RESET);
  drawBar(tiltX);

  Serial.print(GREY "   Y " RESET);
  drawBar(tiltY);
}

// ========================================
// Game management
// ========================================

void beginLevel() {
  if (level == 1) {
    startX = 1;
    startY = 1;
    goalX = 19;
    goalY = 9;
  } else {
    startX = 19;
    startY = 9;
    goalX = 1;
    goalY = 1;
  }

  px = startX;
  py = startY;

  steps = 0;
  startTime = millis();
  lastMove = millis();
  lastHUD = 0;
  paused = false;

  drawFrame();
  drawHUD();
}

void restartGame() {
  level = 1;
  lives = 3;
  score = 0;
  gameOver = false;
  beginLevel();
}

void loseLife() {
  lives--;

  // Flash the player cell red (and the board LED).
  cursor(TOP + py, LEFT + px * 2);
  Serial.print(HAZARDBG WHITE BOLD "XX" RESET);
  digitalWrite(LED_BUILTIN, HIGH);
  delay(180);
  digitalWrite(LED_BUILTIN, LOW);

  if (lives <= 0) {
    gameOver = true;
    status("GAME OVER! Press R to restart.", RED);
    return;
  }

  px = startX;
  py = startY;

  drawFrame();
  drawHUD();
  status("Hazard hit! Life lost.", RED);
}

void winLevel() {
  score += 1000;
  score += max(0, 500 - steps * 5);

  status("LEVEL COMPLETE!", GREEN);
  drawHUD();

  for (int i = 0; i < 3; i++) {
    cursor(4, 5);
    Serial.print(i % 2 == 0 ?
      GREEN BOLD "***** SUCCESS *****" RESET :
      CYAN BOLD  "***** SUCCESS *****" RESET);
    delay(220);
  }

  if (level == 1) {
    level = 2;
    beginLevel();
    status("Level 2: Return to the start!", CYAN);
  } else {
    gameOver = true;
    status("YOU WIN! Press R to play again.", GREEN);
  }
}

// ========================================
// Movement
// ========================================

void movePlayer(int dx, int dy) {
  int nx = px + dx;
  int ny = py + dy;

  if (nx < 0 || nx >= W ||
      ny < 0 || ny >= H) {
    return;
  }

  if (maze[ny][nx] == '#') {
    return;
  }

  int oldX = px;
  int oldY = py;

  px = nx;
  py = ny;
  steps++;

  // Only two maze cells are updated.
  drawCell(oldX, oldY);
  drawCell(px, py);

  if (isHazard(px, py)) {
    loseLife();
    return;
  }

  if (px == goalX && py == goalY) {
    winLevel();
  }
}

void updateMovement() {
  if (gameOver || paused) return;

  int x, y, z;
  readAccel(x, y, z);

  tiltX = (x - zeroX) * X_DIR;
  tiltY = (y - zeroY) * Y_DIR;

  if (millis() - lastMove < MOVE_MS) {
    return;
  }

  int dx = 0;
  int dy = 0;

  if (abs(tiltX) >= abs(tiltY)) {
    if (tiltX > THRESHOLD) dx = 1;
    if (tiltX < -THRESHOLD) dx = -1;
  } else {
    if (tiltY > THRESHOLD) dy = 1;
    if (tiltY < -THRESHOLD) dy = -1;
  }

  if (dx != 0 || dy != 0) {
    movePlayer(dx, dy);
    lastMove = millis();
  }
}

// ========================================
// Keyboard and button
// ========================================

void handleKeyboard() {
  while (Serial.available()) {
    char c = Serial.read();

    if (c == 'r' || c == 'R') {
      restartGame();
    }

    if (c == 'c' || c == 'C') {
      calibrate();
      restartGame();
    }

    if (c == 'p' || c == 'P') {
      if (!gameOver) {
        paused = !paused;

        if (paused) {
          pausedAt = millis();
          status("PAUSED - Press P to resume.", YELLOW);
        } else {
          startTime += millis() - pausedAt;
          status("Game resumed.", GREEN);
        }
      }
    }
  }
}

void handleButton() {
  static bool lastPressed = false;
  static unsigned long lastChange = 0;

  bool pressed = digitalRead(USER_BTN) == LOW;  // active low

  if (pressed != lastPressed && millis() - lastChange > 50) {
    lastChange = millis();
    lastPressed = pressed;

    if (pressed) {
      calibrate();
      restartGame();
    }
  }
}

// ========================================
// Arduino entry points
// ========================================

void setup() {
  // On B-L475E-IOT01A, Serial is USART1 (PB6/PB7) routed to the
  // ST-LINK Virtual COM port on the USB cable.
  Serial.begin(115200);
  delay(500);

  pinMode(USER_BTN, INPUT_PULLUP);
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, LOW);

  imuOk = imuBegin();

  terminalInit();
  calibrate();
  if (!imuOk) {
    delay(2000);
  }
  restartGame();
  if (!imuOk) {
    status("LSM6DSL not found on I2C2 - tilt disabled.", RED);
  }
}

void loop() {
  handleKeyboard();
  handleButton();
  updateMovement();

  // HUD refreshes only five times per second.
  if (millis() - lastHUD >= 200) {
    if (!gameOver && !paused) {
      drawHUD();
    }
    lastHUD = millis();
  }
}
