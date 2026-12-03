
#include <CurieIMU.h>

// ========================================
// Arduino - ANSI Tilt Labyrinth
// Arduino 101 / CurieIMU
// Terminal: ANSI/VT100, 115200 baud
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

const int THRESHOLD = 2800;
const unsigned long MOVE_MS = 145;

// Change signs if movement is reversed.
const int X_DIR = -1;
const int Y_DIR = 1;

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
// Accelerometer
// ========================================

void calibrate() {
  int x, y, z;
  long sx = 0;
  long sy = 0;

  status("Hold board still: calibrating...", YELLOW);

  delay(350);

  for (int i = 0; i < 80; i++) {
    CurieIMU.readAccelerometer(x, y, z);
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

  // Red hazard cells
  bool hazard =
      (x == 3 && y == 3) ||
      (x == 9 && y == 7);

  if (hazard) {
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
  Serial.print("ARDUINO  /  TILT LABYRINTH");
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
  Serial.print("[R] Restart  [C] Calibrate  [P] Pause");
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

void drawBar(int value) {
  int n = constrain(abs(value) / 1600, 0, 8);

  Serial.print(value < 0 ? "<" : ">");
  Serial.print(CYAN);

  for (int i = 0; i < 8; i++) {
    Serial.print(i < n ? '=' : '.');
  }

  Serial.print(RESET);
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

  // Flash the player cell red.
  cursor(TOP + py, LEFT + px * 2);
  Serial.print(HAZARDBG WHITE BOLD "XX" RESET);
  delay(180);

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

  if ((px == 3 && py == 3) ||
      (px == 9 && py == 7)) {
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
  CurieIMU.readAccelerometer(x, y, z);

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
// Keyboard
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

// ========================================
// Arduino entry points
// ========================================

void setup() {
  Serial.begin(115200);

  unsigned long waitStart = millis();
  while (!Serial && millis() - waitStart < 3000) {
  }

  CurieIMU.begin();
  CurieIMU.setAccelerometerRange(2);

  terminalInit();
  calibrate();
  restartGame();
}

void loop() {
  handleKeyboard();
  updateMovement();

  // HUD refreshes only five times per second.
  if (millis() - lastHUD >= 200) {
    if (!gameOver && !paused) {
      drawHUD();
    }
    lastHUD = millis();
  }
}
