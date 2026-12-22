#include <xc.h>
#include <stdint.h>
#include <cp0defs.h>

// Configuration
#pragma config FWDTEN = OFF
#pragma config FNOSC = FRCPLL
#pragma config FPLLIDIV = DIV_2
#pragma config FPLLMUL = MUL_20
#pragma config FPLLODIV = DIV_1
#pragma config FPBDIV = DIV_2

// Definitions
#define SYS_FREQ 80000000UL
#define PBCLK 40000000UL

#define TFT_WR 0x0010u // RD4
#define TFT_RD 0x0020u // RD5
#define TFT_RST 0x0080u // RD7
#define TFT_RS 0x0200u // RD9
#define TFT_CS 0x0400u // RD10
#define TFT_CONTROL 0x6B0
#define TFT_DATA 0x00FFu // RE0-RE7
#define WHITE 0xFFFFu
#define BLACK 0x0000u

#define C1 PORTAbits.RA9
#define C2 PORTAbits.RA10
#define C3 PORTAbits.RA14
#define C4 PORTAbits.RA15

static const int keypadMap[4][4] = {
    {1, 2, 3, 10},
    {4, 5, 6, 11},
    {7, 8, 9, 12},
    {13, 0, 14, 15}
};

static int pwmDutyPercent = 0;
static int keypadEntryValue = 0;
static int keypadDigitCount = 0;
static char keypadEntryDigits[4] = "";

static const uint8_t fontDigits[10][5] = {
    {0x3E,0x51,0x49,0x45,0x3E}, // 0
    {0x00,0x42,0x7F,0x40,0x00}, // 1
    {0x42,0x61,0x51,0x49,0x46}, // 2
    {0x21,0x41,0x45,0x4B,0x31}, // 3
    {0x18,0x14,0x12,0x7F,0x10}, // 4
    {0x27,0x45,0x45,0x45,0x39}, // 5
    {0x3C,0x4A,0x49,0x49,0x30}, // 6
    {0x01,0x71,0x09,0x05,0x03}, // 7
    {0x36,0x49,0x49,0x49,0x36}, // 8
    {0x06,0x49,0x49,0x29,0x1E} // 9
};

static const uint8_t fontLetters[26][5] = {
    {0x7E,0x11,0x11,0x11,0x7E}, // A
    {0x7F,0x49,0x49,0x49,0x36}, // B

   {0x3E,0x41,0x41,0x41,0x22}, // C
   {0x7F,0x41,0x41,0x22,0x1C}, // D
   {0x7F,0x49,0x49,0x49,0x41}, // E
   {0x7F,0x09,0x09,0x09,0x01}, // F
   {0x3E,0x41,0x49,0x49,0x7A}, // G
   {0x7F,0x08,0x08,0x08,0x7F}, // H
   {0x00,0x41,0x7F,0x41,0x00}, // I
   {0x20,0x40,0x41,0x3F,0x01}, // J
   {0x7F,0x08,0x14,0x22,0x41}, // K
   {0x7F,0x40,0x40,0x40,0x40}, // L
   {0x7F,0x02,0x0C,0x02,0x7F}, // M
   {0x7F,0x04,0x08,0x10,0x7F}, // N
   {0x3E,0x41,0x41,0x41,0x3E}, // O
   {0x7F,0x09,0x09,0x09,0x06}, // P
   {0x3E,0x41,0x51,0x21,0x5E}, // Q
   {0x7F,0x09,0x19,0x29,0x46}, // R
   {0x46,0x49,0x49,0x49,0x31}, // S
   {0x01,0x01,0x7F,0x01,0x01}, // T
   {0x3F,0x40,0x40,0x40,0x3F}, // U
   {0x1F,0x20,0x40,0x20,0x1F}, // V
   {0x3F,0x40,0x38,0x40,0x3F}, // W
   {0x63,0x14,0x08,0x14,0x63}, // X
   {0x07,0x08,0x70,0x08,0x07}, // Y
   {0x61,0x51,0x49,0x45,0x43} // Z
};
static const uint8_t fontSpace[5] = {0,0,0,0,0};
static const uint8_t fontColon[5] = {0,0x36,0x36,0,0};
static const uint8_t fontPercent[5] = {0x63,0x13,0x08,0x64,0x63};
static const uint8_t fontDash[5] = {0x08,0x08,0x08,0x08,0x08};

void delay_ms(unsigned int ms) {
    while (ms--) {
        uint32_t start = _CP0_GET_COUNT();
        while ((uint32_t)(_CP0_GET_COUNT() - start) < SYS_FREQ / 2000UL) { }
    }
}

// TFT Functions

// Pulse
static void TFTWriteByte(uint8_t value) {
    LATECLR = TFT_DATA;
    LATESET = value;
    LATDCLR = TFT_WR;
    LATDSET = TFT_WR;
}

// Send a Command Byte
static void TFTCommand(uint8_t command) {
    LATDCLR = TFT_RS;
    TFTWriteByte(command);
    LATDSET = TFT_RS;
}

static void TFTSetRange(uint8_t command, uint16_t end) {
    TFTCommand(command);
    TFTWriteByte(0);
    TFTWriteByte(0);
    TFTWriteByte((uint8_t)(end >> 8));
    TFTWriteByte((uint8_t)end);
}

void TFTInit(void) {
    LATDSET = TFT_CONTROL;

    TRISDCLR = TFT_CONTROL;
    LATECLR = TFT_DATA;
    TRISECLR = TFT_DATA;

    LATDCLR = TFT_RST;
    delay_ms(20);
    LATDSET = TFT_RST;
    delay_ms(120);
    LATDCLR = TFT_CS;

    TFTCommand(0x11);        // exit sleep
    delay_ms(120);    
    TFTCommand(0x3A);        // pixel format
    TFTWriteByte(0x55);              // 16 bits per pixel
    TFTCommand(0x36);
    TFTWriteByte(0x28);             // 320x240

    TFTSetRange(0x2A, 319);   // Column window
    TFTSetRange(0x2B, 239);   // Row window
}

static const uint8_t *GetFont(char character) {
    if (character >= 'a' && character <= 'z') character -= 32;
    if (character >= 'A' && character <= 'Z') return fontLetters[character - 'A'];
    if (character >= '0' && character <= '9') return fontDigits[character - '0'];
    if (character == ':') return fontColon;
    if (character == '%') return fontPercent;
    if (character == '-') return fontDash;
    return fontSpace;
}

static void AddTextRow(uint8_t *ink, unsigned int y, unsigned int textY, const char *message) {
    unsigned int character, column, scale, row, x;
    const uint8_t *bitmap;
    if (y < textY || y >= textY + 21) return;
    row = (y - textY) / 3;
    for (character = 0; message[character] != '\0' && character < 16; character++) {
        bitmap = GetFont(message[character]);
        for (column = 0; column < 5; column++) {
            if (bitmap[column] & (1u << row)) {
                x = 20 + character * 18 + column * 3;
                for (scale = 0; scale < 3; scale++) {
                    if (x + scale < 320) ink[x + scale] = 1;
                }
            }
        }
    }
}

// Redraw the entire screen
void TFTDrawScreen(const char *line1, const char *line2, const char *line3, uint16_t textColor) {
    unsigned int x, y;
    uint8_t ink[320];
    uint8_t fgHi = (uint8_t)(textColor >> 8);
    uint8_t fgLo = (uint8_t)textColor;
    TFTSetRange(0x2A, 319);
    TFTSetRange(0x2B, 239);
    TFTCommand(0x2C);
    for (y = 0; y < 240; y++) {
        for (x = 0; x < 320; x++) ink[x] = 0;
        AddTextRow(ink, y, 35, line1);
        AddTextRow(ink, y, 95, line2);
        AddTextRow(ink, y, 155, line3);
        for (x = 0; x < 320; x++) {

           if (ink[x]) {
               TFTWriteByte(fgHi);
               TFTWriteByte(fgLo);
           } else {
               TFTWriteByte(0xFF);
               TFTWriteByte(0xFF);
           }
        }
    }
    TFTCommand(0x29);
}

// Redraw one row only
static void TFTDrawTextRow(unsigned int textY, const char *message, uint16_t textColor) {
    unsigned int x, y;
    uint8_t ink[320];
    uint8_t fgHi = (uint8_t)(textColor >> 8);
    uint8_t fgLo = (uint8_t)textColor;
    TFTCommand(0x2A);
    TFTWriteByte(0);
    TFTWriteByte(0);
    TFTWriteByte(1);
    TFTWriteByte(63);
    TFTCommand(0x2B);
    TFTWriteByte((uint8_t)(textY >> 8));
    TFTWriteByte((uint8_t)textY);
    TFTWriteByte((uint8_t)((textY + 20) >> 8));
    TFTWriteByte((uint8_t)(textY + 20));
    TFTCommand(0x2C);
    for (y = textY; y < textY + 21; y++) {
        for (x = 0; x < 320; x++) ink[x] = 0;
        AddTextRow(ink, y, textY, message);
        for (x = 0; x < 320; x++) {
            if (ink[x]) {
                TFTWriteByte(fgHi);
                TFTWriteByte(fgLo);
            } else {
                TFTWriteByte(0xFF);
                TFTWriteByte(0xFF);
            }
        }
    }
    TFTCommand(0x29);
}

// Builds the “DUTY: xxx%” line on the display
static void MakeDutyLine(char *line) {
    int i = 0, number = pwmDutyPercent, j;
    const char prefix[] = "DUTY: ";
    for (j = 0; prefix[j] != '\0'; j++) line[i++] = prefix[j];
    if (number >= 100) line[i++] = '0' + number / 100;
    if (number >= 10) line[i++] = '0' + (number / 10) % 10;
    line[i++] = '0' + number % 10;
    line[i++] = '%';
    line[i] = '\0';
}

// Builds the “ENTRY: xxx” line on the display
static void MakeEntryLine(char *line) {
    int i = 0, j;
    const char prefix[] = "ENTRY: ";
    for (j = 0; prefix[j] != '\0'; j++) line[i++] = prefix[j];
    for (j = 0; j < keypadDigitCount; j++) line[i++] = keypadEntryDigits[j];
    line[i] = '\0';

}

void TFTStartupScreen(void) {
    TFTDrawScreen("STARTUP", "BME538 PROJECT", "", BLACK);
}

void TFTMainScreen(void) {
    char dutyLine[20], entryLine[20];
    MakeDutyLine(dutyLine);
    MakeEntryLine(entryLine);
    TFTDrawScreen(dutyLine, entryLine, "", BLACK);
}

// Only updates the Entry line
void TFTEntryScreen(void) {
    char entryLine[20];
    MakeEntryLine(entryLine);
    TFTDrawTextRow(95, entryLine, BLACK);
}

// Updates Duty and Entry lines
void TFTDutyScreen(void) {
    char dutyLine[20];
    MakeDutyLine(dutyLine);
    TFTDrawTextRow(35, dutyLine, BLACK);
    TFTEntryScreen();
}

void TFTErrorScreen(void) {
    TFTDrawScreen("INVALID", "MUST BE 0-100", "", BLACK);
}

// KEYPAD

void KeypadInit(void) {
    DDPCONbits.JTAGEN = 0;
    TRISACLR = 0x00F0;
    TRISASET = 0xC600;
    LATACLR = 0x00F0;
}

// Scans the matrix, returns the key
int ReadKeypad(void) {
    int row, col;
    LATACLR = 0x00F0;
    if (C1 && C2 && C3 && C4) return 17;
    for (row = 0; row < 4; row++) {
        volatile int i;
        col = -1;
        LATASET = 0x00F0;
        LATACLR = (1u << (row + 4));
        for (i = 0; i < 1000; i++) { }
        if (!C1) col = 0;
        else if (!C2) col = 1;
        else if (!C3) col = 2;
        else if (!C4) col = 3;
        if (col >= 0) {
            LATACLR = 0x00F0;
            return keypadMap[row][col];
        }
    }
    LATACLR = 0x00F0;
    return 17;
}

// Make sure the same key isn't read multiple times on one press
int GetKey(void) {
    int key = ReadKeypad();
    if (key != 17) {
        delay_ms(30);
        if (ReadKeypad() == key) {
            while (ReadKeypad() != 17) { }
            delay_ms(30);
            return key;
        }
    }
    return 17;
}

// PWM

void PWMInit(void) {
    TRISDbits.TRISD0 = 0;
    LATDbits.LATD0 = 0;
    T2CON = 0;
    TMR2 = 0;
    T2CONbits.TCKPS = 2;           // PS 1:4
    PR2 = 9999;
    OC1CON = 0;
    OC1R = 0;              // first pulse is 0% duty cycle
    OC1RS = 0;
    OC1CONbits.OCTSEL = 0;
    OC1CONbits.OCM = 6;
    T2CONbits.ON = 1;
    OC1CONbits.ON = 1;
}

void PWMUpdate(int duty) {
    if (duty < 0 || duty > 100) return;
    OC1RS = (unsigned int)(((unsigned long)(PR2 + 1) * (unsigned long)duty) / 100UL);
}

int main(void) {
    int pressedKey;

   CHECONbits.PFMWS = 2;
   CHECONbits.PREFEN = 3;
   BMXCONbits.BMXWSDRM = 0;

   KeypadInit();
   PWMInit();
   TFTInit();

   pwmDutyPercent = 0;             // LED off at start
   PWMUpdate(0);
   keypadEntryValue = 0;
   keypadDigitCount = 0;
   keypadEntryDigits[0] = '\0';

   TFTStartupScreen();
   delay_ms(1500);
   TFTMainScreen();

   while (1) {
       pressedKey = GetKey();
       if (pressedKey >= 0 && pressedKey <= 9) {
           if (keypadDigitCount < 3) { // accept 3 digits max
               keypadEntryDigits[keypadDigitCount++] = '0' + pressedKey;

                keypadEntryDigits[keypadDigitCount] = '\0';
                keypadEntryValue = keypadEntryValue * 10 + pressedKey;
                TFTEntryScreen();
           }
       } else if (pressedKey == 13) { // * backspace
           if (keypadDigitCount > 0) {
               keypadDigitCount--;
               keypadEntryDigits[keypadDigitCount] = '\0';
               keypadEntryValue /= 10;
               TFTEntryScreen();
           }
       } else if (pressedKey == 14) { // # enter
           if (keypadDigitCount > 0 && keypadEntryValue <= 100) {
               pwmDutyPercent = keypadEntryValue;
               PWMUpdate(pwmDutyPercent);
               keypadEntryValue = 0;
               keypadDigitCount = 0;
               keypadEntryDigits[0] = '\0';
               TFTDutyScreen();
           } else { // Invalid so PWM unchanged
               keypadEntryValue = 0;
               keypadDigitCount = 0;
               keypadEntryDigits[0] = '\0';
               TFTErrorScreen();
               delay_ms(1500);
               TFTMainScreen();
           }
       }
    }
    return 0;
}
