#include <Arduino.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>

// SomeTerm terminal test suite for Arduino (Serial).
// Use 115200 baud, 8N1. Disable local echo in the terminal.
#define CSI "\x1B["
#define RST CSI "0m"
#define BLD CSI "1m"
#define GRN CSI "32m"
#define YEL CSI "33m"
#define CYN CSI "36m"
#define RED CSI "31m"

const unsigned long BAUD = 115200;
char command[128];
size_t commandLength = 0;
bool previousCR = false;
bool streaming = false;
unsigned long streamInterval = 500;
unsigned long lastStream = 0;
unsigned long sampleNumber = 0;
bool pendingPrompt = false;

void prompt() { Serial.print("\r\n" GRN "arduino> " RST); }
void heading(const char *s) { Serial.print("\r\n" BLD CYN "=== "); Serial.print(s); Serial.println(" ===" RST); }
void rgb(uint8_t r, uint8_t g, uint8_t b, bool background = false) {
  Serial.print(background ? CSI "48;2;" : CSI "38;2;");
  Serial.print(r); Serial.write(';'); Serial.print(g); Serial.write(';'); Serial.print(b); Serial.write('m');
}
void indexed(uint8_t n, bool background = false) {
  Serial.print(background ? CSI "48;5;" : CSI "38;5;"); Serial.print(n); Serial.write('m');
}
void showHelp() {
  heading("SomeTerm test menu");
  Serial.println("help          This menu");
  Serial.println("all           Run all visual tests sequentially");
  Serial.println("info          Connection, uptime and counters");
  Serial.println("basic         Numbers, ASCII, tabs and alignment");
  Serial.println("lines         CR, LF and CRLF semantics");
  Serial.println("colors        ANSI 8/16 foreground/background colours");
  Serial.println("palette       Full ANSI 256-colour palette");
  Serial.println("rgb           24-bit RGB foreground/background gradients");
  Serial.println("styles        SGR text attributes and reset behaviour");
  Serial.println("unicode       UTF-8 symbols, accented text, box drawing");
  Serial.println("cursor        Relative cursor movements and save/restore");
  Serial.println("erase         Erase-in-line and erase-in-display");
  Serial.println("edit          Insert/delete characters and lines");
  Serial.println("tabs          Horizontal tab and tab-stop behaviour");
  Serial.println("wrap          Long-line wrapping and edge cases");
  Serial.println("progress      Carriage-return progress updates");
  Serial.println("dashboard     In-place multi-line redraw");
  Serial.println("stream        Toggle continuous samples");
  Serial.println("rate N        Set stream period in ms (10..60000)");
  Serial.println("burst N       Send N numbered lines (1..5000)");
  Serial.println("bytes N       Send N printable bytes (1..100000)");
  Serial.println("query         Request cursor position and device attributes");
  Serial.println("echo TEXT     Echo supplied text");
  Serial.println("reset         Stop stream and reset sample counter");
  Serial.println("clear         Clear display and home cursor");
  Serial.println("NOTE: cursor/erase/edit/query may be unsupported in some terminals.");
}
void infoTest() {
  heading("Information");
  Serial.print("Arduino serial baud: "); Serial.println(BAUD);
  Serial.print("Uptime (ms): "); Serial.println(millis());
  Serial.print("Stream: "); Serial.println(streaming ? "ON" : "OFF");
  Serial.print("Stream interval (ms): "); Serial.println(streamInterval);
  Serial.print("Samples: "); Serial.println(sampleNumber);
  Serial.println("Commands are ASCII; received CR, LF and CRLF all submit a command.");
}
void basicTest() {
  heading("Basic output");
  Serial.println("Expected: numbers, punctuation, tabs and spacing render normally.");
  Serial.print("DEC: "); Serial.println(3735928559UL);
  Serial.print("HEX: 0x"); Serial.println(0xDEADBEEFUL, HEX);
  Serial.print("BIN: "); Serial.println(42, BIN);
  Serial.print("FLOAT: "); Serial.println(3.14159265, 6);
  Serial.println("Symbols: !@#$%^&*()[]{}<>?/\\|~`'\"");
  Serial.println("Column\tValue\tSquare");
  for (int i=0;i<8;i++) { Serial.print(i); Serial.write('\t'); Serial.print(i+10); Serial.write('\t'); Serial.println(i*i); }
}
void linesTest() {
  heading("CR/LF behaviour");
  Serial.println("Expected: 'LF only' overwrites 'CR only' (CR returns to column 0).");
  Serial.println("Expected: 'CR+LF' starts at column 8 of the next line (LF retains column).");
  Serial.println("Expected: The next prompt starts at column 0.");
  Serial.println("The following three writes are the actual test:");
  Serial.print("CR only\r");
  Serial.print("LF only\n");
  Serial.print("CR+LF\r\n");
}
void colorsTest() {
  heading("ANSI 8/16 colours");
  Serial.println("Expected: 8 standard + 8 bright colours; backgrounds change too.");
  for (int i=30;i<=37;i++) { Serial.print(CSI); Serial.print(i); Serial.print("mForeground "); Serial.print(i); Serial.println(RST); }
  for (int i=90;i<=97;i++) { Serial.print(CSI); Serial.print(i); Serial.print("mBright foreground "); Serial.print(i); Serial.println(RST); }
  for (int i=40;i<=47;i++) { Serial.print(CSI); Serial.print(i); Serial.print("m Background "); Serial.print(i); Serial.println(" " RST); }
  for (int i=100;i<=107;i++) { Serial.print(CSI); Serial.print(i); Serial.print("m Bright background "); Serial.print(i); Serial.println(" " RST); }
  Serial.println("Note: exact colours depend on the terminal theme.");
}
void paletteTest() {
  heading("ANSI 256-colour palette");
  Serial.println("Expected: 0-15 theme colours, 16-231 RGB cube, 232-255 grayscale.");
  for (int i=0;i<256;i++) {
    indexed((uint8_t)i, true);
    // Use spaces as colour swatches; the numeric label is outside the swatch.
    Serial.print("  " RST);
    if ((i+1)%16==0) { Serial.print("  "); Serial.print(i-15); Serial.print("-"); Serial.println(i); }
  }
  Serial.print(RST);
}
void rgbTest() {
  heading("24-bit RGB true colour");
  Serial.println("Expected: smooth gradients, without obvious steps or colour collapse.");
  Serial.println("Foreground red -> green -> blue:");
  for (int i=0;i<=60;i++) {
    int r = i<=30 ? 255-(i*255/30) : 0;
    int g = i<=30 ? i*255/30 : 255-((i-30)*255/30);
    int b = i<=30 ? 0 : (i-30)*255/30;
    rgb(r,g,b); Serial.write('#');
  }
  Serial.println(RST);
  Serial.println("Background red -> blue:");
  for (int i=0;i<=60;i++) { rgb(255-i*255/60,0,i*255/60,true); Serial.write(' '); }
  Serial.println(RST);
  Serial.println("Distinct RGB foreground values:");
  const uint8_t c[][3] = {{255,0,0},{0,255,0},{0,0,255},{255,128,0},{128,0,255},{0,255,255},{255,255,255},{128,128,128}};
  for (unsigned i=0;i<sizeof(c)/sizeof(c[0]);i++) {
    rgb(c[i][0],c[i][1],c[i][2]);
    Serial.print("RGB("); Serial.print(c[i][0]); Serial.write(','); Serial.print(c[i][1]); Serial.write(','); Serial.print(c[i][2]); Serial.println(")" RST);
  }
}
void stylesTest() {
  heading("SGR text attributes");
  Serial.println("Expected: each attribute changes the text; RESET restores normal.");
  const int codes[] = {1,2,3,4,5,7,8,9,21,53};
  const char *names[] = {"Bold","Dim","Italic","Underline","Blink (may be disabled)","Reverse","Conceal","Strike","Double underline (optional)","Overline (optional)"};
  for (unsigned i=0;i<sizeof(codes)/sizeof(codes[0]);i++) {
    Serial.print(CSI); Serial.print(codes[i]); Serial.print('m'); Serial.print(names[i]); Serial.println(RST " | normal again");
  }
  Serial.println(CSI "1;4;38;2;255;100;40mCombined bold + underline + true colour" RST);
  Serial.println("Normal text after reset.");
}
void unicodeTest() {
  heading("UTF-8 rendering");
  Serial.println("Expected: symbols render as glyphs, not replacement characters.");
  Serial.println("Accents: cafe\xCC\x81, na\xC3\xAFve, \xC3\xBC" "ber");
  Serial.println("Greek: \xCE\xB1 \xCE\xB2 \xCE\xB3 \xCE\x94 \xCE\xA9");
  Serial.println("Math: \xCF\x80 \xE2\x89\xA0 \xE2\x89\xA4 \xE2\x88\x9E \xE2\x88\x9A");
  Serial.println("Box: \xE2\x94\x8C\xE2\x94\x80\xE2\x94\x80\xE2\x94\xAC\xE2\x94\x80\xE2\x94\x80\xE2\x94\x90");
  Serial.println("     \xE2\x94\x82  \xE2\x94\x82  \xE2\x94\x82");
  Serial.println("     \xE2\x94\x94\xE2\x94\x80\xE2\x94\x80\xE2\x94\xB4\xE2\x94\x80\xE2\x94\x80\xE2\x94\x98");
  Serial.println("CJK: \xE4\xB8\xAD\xE6\x96\x87 \xE6\x97\xA5\xE6\x9C\xAC\xE8\xAA\x9E");
  Serial.println("Emoji (font-dependent): \xF0\x9F\x98\x80 \xF0\x9F\x9A\x80");
}
void cursorTest() {
  heading("Relative cursor control");
  Serial.println("Expected: three lines become A: UPDATED, B: UPDATED, C: original.");
  Serial.println("A: original"); Serial.println("B: original"); Serial.println("C: original");
  delay(400);
  Serial.print(CSI "3A" CSI "2K" "A: UPDATED\r\n");
  Serial.print(CSI "2K" "B: UPDATED\r\n");
  Serial.print(CSI "1B"); // Return to position after the original C line.
  Serial.println("Cursor movement complete (the three lines above should be intact).");
  Serial.println("Expected: the word SAVED appears on a new line.");
  Serial.print(CSI "s");
  Serial.print("temporary");
  Serial.print(CSI "u" CSI "2K" "SAVED\r\n");
}
void eraseTest() {
  heading("Erase controls (failure-visible)");
  Serial.println("Expected: |Short| with no remnants of the long text.");
  Serial.print("|Very long original text|");
  Serial.print("\r" CSI "2K" "|Short|\r\n");

  Serial.println("Expected: |ABCXYZ| with no leftover digits.");
  Serial.print("|ABC123456789|");
  Serial.print("\r" CSI "4C" CSI "0K" "XYZ|\r\n");

  Serial.println("Expected: six spaces followed by XYZ| (CSI 1K).");
  Serial.print("|12345XYZ|");
  Serial.print("\r" CSI "6C" CSI "1K" "XYZ|\r\n");
  Serial.println("Display clear is tested separately using 'clear'.");
}
void editTest() {
  heading("Insert/delete characters (failure-visible)");
  Serial.println("Each result must match exactly, including the closing |.");

  Serial.println("Insert 2 blanks (CSI 2@): expected |ABCD|.");
  Serial.print("|AD|");
  Serial.print("\r" CSI "2C" CSI "2@" "BC\r\n");

  Serial.println("Delete 2 chars (CSI 2P): expected |ABCD|.");
  Serial.print("|ABxxCD|");
  Serial.print("\r" CSI "3C" CSI "2P" "\r\n");

  Serial.println("Insert 3 blanks (CSI 3@): expected |HELLO WORLD!|.");
  Serial.print("|HELWORLD!|");
  Serial.print("\r" CSI "4C" CSI "3@" "LO \r\n");

  Serial.println("Delete 3 chars (CSI 3P): expected |HELLO WORLD!|.");
  Serial.print("|HELLO xxxWORLD!|");
  Serial.print("\r" CSI "7C" CSI "3P" "\r\n");

  Serial.println("Line insertion/deletion is not exercised (it modifies the display).");
}
void tabsTest() {
  heading("Horizontal tab stops");
  Serial.println("Expected: columns generally align at multiples of 8 (terminal-dependent).");
  Serial.println("A\tB\tC");
  Serial.println("1234567\tX\tY");
  Serial.println("12345678\tX\tY");
}
void wrapTest() {
  heading("Wrapping and long lines");
  Serial.println("Expected: next line wraps at the right margin, preserving character order.");
  for (int i=0;i<300;i++) Serial.write('A'+i%26);
  Serial.print("\r\nEND OF 300 CHARACTERS\r\n");
  Serial.println("Expected: next 80-character line may exactly fill an 80-column terminal.");
  for (int i=0;i<80;i++) Serial.write('0'+i%10);
  Serial.print("\r\nEND OF 80 CHARACTERS\r\n");
}
void progressTest() {
  heading("Carriage-return progress bar");
  Serial.println("Expected: one updating progress line, finishing at 100%.");
  for (int i=0;i<=100;i+=5) {
    Serial.print("\rProgress [");
    for (int j=0;j<20;j++) Serial.write(j<i/5 ? '#' : '.');
    Serial.print("] "); Serial.print(i); Serial.print("%   ");
    delay(70);
  }
  Serial.print("\r\n");
}
void dashboardTest() {
  heading("In-place dashboard redraw");
  Serial.println("Expected: three values update in place, without accumulating rows.");
  Serial.print("Counter: 0\r\nTemperature: 0\r\nVoltage: 0\r\n");
  for (int i=1;i<=12;i++) {
    Serial.print(CSI "3A");
    Serial.print(CSI "2K" "Counter: "); Serial.print(i); Serial.print("\r\n");
    Serial.print(CSI "2K" "Temperature: "); Serial.print(22.0+i*0.25,2); Serial.print(" C\r\n");
    Serial.print(CSI "2K" "Voltage: "); Serial.print(3.0+i*0.02,3); Serial.print(" V\r\n");
    delay(120);
  }
  Serial.println("Dashboard finished.");
}
void sample() {
  sampleNumber++;
  Serial.print(CYN "[ms="); Serial.print(millis()); Serial.print("]" RST " #"); Serial.print(sampleNumber);
  Serial.print(" temp="); Serial.print(25.0+5.0*sin(sampleNumber*0.1),2);
  Serial.print(" voltage="); Serial.print(3.3+0.1*cos(sampleNumber*0.07),3);
  Serial.println(sampleNumber%10==0 ? " status=" YEL "WARN" RST : " status=" GRN "OK" RST);
}
void burstTest(unsigned long n) {
  if (n<1 || n>5000) { Serial.println("Range: 1..5000"); return; }
  heading("Burst output");
  Serial.print("Sending "); Serial.print(n); Serial.println(" lines; verify no missing sequence numbers.");
  unsigned long start=millis();
  for (unsigned long i=0;i<n;i++) {
    Serial.print("Line "); Serial.print(i); Serial.print(" | ms="); Serial.print(millis());
    Serial.print(" | data=0x"); Serial.println(i*2654435761UL,HEX);
  }
  Serial.print("Write elapsed ms (not render time): "); Serial.println(millis()-start);
}
void bytesTest(unsigned long n) {
  if (n<1 || n>100000) { Serial.println("Range: 1..100000"); return; }
  heading("Printable byte throughput");
  Serial.print("Sending "); Serial.print(n); Serial.println(" bytes (plus line breaks).");
  unsigned long start=millis();
  for (unsigned long i=0;i<n;i++) {
    Serial.write((uint8_t)('!'+i%94));
    if (i%80==79) Serial.print("\r\n");
  }
  Serial.print("\r\nElapsed ms (write time only): "); Serial.println(millis()-start);
}
void queryTest() {
  heading("Terminal response queries");
  Serial.println("Sending DSR (ESC[6n) and primary DA (ESC[c).");
  Serial.println("Expected: a capable terminal may reply with ESC[row;colR and ESC[?...c.");
  Serial.println("Replies are shown as hex bytes for 1 second; unsupported queries may be ignored.");
  Serial.print(CSI "6n" CSI "c");
  unsigned long start=millis();
  bool any=false;
  while (millis()-start<1000) {
    while (Serial.available()) {
      uint8_t b=(uint8_t)Serial.read();
      if (!any) { Serial.print("\r\nReply bytes: "); any=true; }
      if (b<16) Serial.write('0');
      Serial.print(b,HEX); Serial.write(' ');
    }
  }
  if (!any) Serial.println("\r\nNo response received.");
  else Serial.println();
}
bool parseCount(const char *s, unsigned long *out) {
  if (!*s || *s=='-' || *s=='+') return false;
  char *end;
  unsigned long n=strtoul(s,&end,10);
  if (end==s || *end!='\0') return false;
  *out=n;
  return true;
}
// Run a repeatable, bounded suite. Destructive clear, continuous streaming,
// arbitrary echo and very large stress tests remain separate commands.
void allTests() {
  streaming = false;
  heading("RUN ALL TESTS");
  Serial.println("Runs visual tests with brief pauses between them.");
  Serial.println("No input is required; wait for ALL TESTS COMPLETE.");
  Serial.println("Large stress tests and clear are excluded.");
  delay(700);

  infoTest();       delay(350);
  basicTest();      delay(350);
  linesTest();      delay(350);
  colorsTest();     delay(350);
  paletteTest();    delay(350);
  rgbTest();        delay(350);
  stylesTest();     delay(350);
  unicodeTest();    delay(350);
  tabsTest();       delay(350);
  wrapTest();       delay(350);
  cursorTest();     delay(350);
  eraseTest();      delay(350);
  editTest();       delay(350);
  progressTest();   delay(350);
  dashboardTest();  delay(350);

  heading("Streaming sample test");
  Serial.println("Expected: five timestamped sample lines.");
  for (int i=0; i<5; i++) { sample(); delay(150); }
  delay(350);

  burstTest(100);   delay(350);
  bytesTest(1024);  delay(350);
  queryTest();

  Serial.print(RST);
  heading("ALL TESTS COMPLETE");
  Serial.println("Review the output above; run individual commands to investigate failures.");
}

void execute(char *s) {
  while (*s==' ' || *s=='\t') s++;
  size_t len=strlen(s);
  while (len && (s[len-1]==' ' || s[len-1]=='\t')) s[--len]='\0';
  if (!*s) return;
  if (!strcmp(s,"help")) showHelp();
  else if (!strcmp(s,"all")) allTests();
  else if (!strcmp(s,"info")) infoTest();
  else if (!strcmp(s,"basic")) basicTest();
  else if (!strcmp(s,"lines")) linesTest();
  else if (!strcmp(s,"colors")) colorsTest();
  else if (!strcmp(s,"palette")) paletteTest();
  else if (!strcmp(s,"rgb")) rgbTest();
  else if (!strcmp(s,"styles")) stylesTest();
  else if (!strcmp(s,"unicode")) unicodeTest();
  else if (!strcmp(s,"cursor")) cursorTest();
  else if (!strcmp(s,"erase")) eraseTest();
  else if (!strcmp(s,"edit")) editTest();
  else if (!strcmp(s,"tabs")) tabsTest();
  else if (!strcmp(s,"wrap")) wrapTest();
  else if (!strcmp(s,"progress")) progressTest();
  else if (!strcmp(s,"dashboard")) dashboardTest();
  else if (!strcmp(s,"stream")) {
    streaming=!streaming; lastStream=millis();
    Serial.println(streaming ? "Streaming ON; use 'stream' to stop." : "Streaming OFF.");
  }
  else if (!strncmp(s,"rate ",5)) {
    unsigned long n;
    if (parseCount(s+5,&n) && n>=10 && n<=60000) { streamInterval=n; Serial.print("Period: "); Serial.print(n); Serial.println(" ms"); }
    else Serial.println("Usage: rate N (10..60000)");
  }
  else if (!strncmp(s,"burst ",6)) {
    unsigned long n;
    if (parseCount(s+6,&n)) burstTest(n); else Serial.println("Usage: burst N (1..5000)");
  }
  else if (!strncmp(s,"bytes ",6)) {
    unsigned long n;
    if (parseCount(s+6,&n)) bytesTest(n); else Serial.println("Usage: bytes N (1..100000)");
  }
  else if (!strcmp(s,"query")) queryTest();
  else if (!strncmp(s,"echo ",5)) { Serial.print("Echo: "); Serial.println(s+5); }
  else if (!strcmp(s,"reset")) { streaming=false; sampleNumber=0; Serial.println("Stream stopped; counter reset."); }
  else if (!strcmp(s,"clear")) { Serial.print(CSI "2J" CSI "H"); }
  else { Serial.print(RED "Unknown command: " RST); Serial.println(s); Serial.println("Type 'help'."); }
}
void receiveInput() {
  while (Serial.available()) {
    char c=(char)Serial.read();
    if (c=='\r' || c=='\n') {
      if (c=='\n' && previousCR) { previousCR=false; continue; }
      previousCR=(c=='\r');
      Serial.print("\r\n");
      command[commandLength]='\0';
      execute(command);
      commandLength=0;
      pendingPrompt=true;
      continue;
    }
    previousCR=false;
    if (c=='\b' || (uint8_t)c==127) {
      if (commandLength) { commandLength--; Serial.print("\b \b"); }
    } else if ((uint8_t)c>=32 && (uint8_t)c<=126) {
      if (commandLength<sizeof(command)-1) { command[commandLength++]=c; Serial.write(c); }
      else Serial.write('\a');
    }
  }
  if (pendingPrompt) { prompt(); pendingPrompt=false; }
}
void setup() {
  Serial.begin(BAUD);
  unsigned long start=millis();
  while (!Serial && millis()-start<3000) delay(10);
  delay(300);
  Serial.print("\r\n" BLD CYN "=======================================\r\n");
  Serial.print(" Arduino - SomeTerm Test Suite\r\n");
  Serial.print("=======================================" RST "\r\n");
  Serial.println("115200 baud, 8N1 | Type 'help' for tests.");
  Serial.println("Disable local echo; Linux ModemManager may send unsolicited AT commands.");
  prompt();
}
void loop() {
  receiveInput();
  if (streaming && millis()-lastStream>=streamInterval) {
    lastStream=millis();
    sample();
    // Stream output can interrupt typing; this deliberately tests mixed I/O.
  }
}
