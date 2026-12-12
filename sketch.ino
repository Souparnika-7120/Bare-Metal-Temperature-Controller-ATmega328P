
#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/atomic.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

// ==========================================
// 1. GLOBAL VARIABLES
// ==========================================

// Timer system tick
volatile unsigned long systemTick = 0;

// RX ring buffer
#define RX_BUFFER_SIZE 32

volatile char rxBuffer[RX_BUFFER_SIZE];
volatile uint8_t rxHead = 0;
volatile uint8_t rxTail = 0;

// Temperature controller variables
float setpoint = 50.0;
float actualTemperature = 25.0;
float filteredTemperature = 25.0;
float heaterPower = 0.0;

float alpha = 0.2;

// PI controller
const float Kp = 2.0;
const float Ki = 0.5;
const float dt = 0.1;

float integral = 0.0;

// UART command variables
bool uartSetpointActive = false;

char commandBuffer[32];
uint8_t commandIndex = 0;

// ==========================================
// 2. ADC INITIALIZATION
// ==========================================

void ADC_Init() {

  // AVcc reference, ADC0 input
  ADMUX = (1 << REFS0);

  // Enable ADC, prescaler 128
  ADCSRA = (1 << ADEN) |
           (1 << ADPS2) |
           (1 << ADPS1) |
           (1 << ADPS0);
}

unsigned int ADC_Read() {

  ADCSRA |= (1 << ADSC);

  while (ADCSRA & (1 << ADSC));

  return ADC;
}

// ==========================================
// 3. TIMER1 INITIALIZATION
// ==========================================

void Timer_Init() {

  TCCR1A = 0;
  TCCR1B = 0;

  // CTC mode
  TCCR1B |= (1 << WGM12);

  // Prescaler 256
  TCCR1B |= (1 << CS12);

  // 10 ms interrupt
  OCR1A = 624;

  // Enable compare match interrupt
  TIMSK1 |= (1 << OCIE1A);
}

ISR(TIMER1_COMPA_vect) {

  systemTick++;
}

// ==========================================
// 4. PWM INITIALIZATION
// ==========================================

void PWM_Init() {

  // D3 = OC2B output
  DDRD |= (1 << DDD3);

  // Fast PWM, non-inverting mode
  TCCR2A = (1 << COM2B1) |
           (1 << WGM21) |
           (1 << WGM20);

  // Prescaler 64
  TCCR2B = (1 << CS22);

  OCR2B = 0;
}

void PWM_Update() {

  if (heaterPower < 0) {
    heaterPower = 0;
  }

  if (heaterPower > 100) {
    heaterPower = 100;
  }

  OCR2B = (unsigned char)
          (heaterPower * 255.0 / 100.0);
}

// ==========================================
// 5. UART INITIALIZATION
// ==========================================

void UART_Init() {

  // 9600 baud at 16 MHz
  UBRR0H = 0;
  UBRR0L = 103;

  // Enable transmitter, receiver and RX interrupt
  UCSR0B = (1 << RXEN0) |
           (1 << TXEN0) |
           (1 << RXCIE0);

  // 8 data bits, no parity, 1 stop bit
  UCSR0C = (1 << UCSZ01) |
           (1 << UCSZ00);
}

// ==========================================
// 6. UART TRANSMISSION - POLLING
// ==========================================

void UART_Transmit(char data) {

  while (!(UCSR0A & (1 << UDRE0)));

  UDR0 = data;
}

void UART_Print(const char *text) {

  while (*text) {

    UART_Transmit(*text);

    text++;
  }
}

// ==========================================
// 7. UART RX INTERRUPT
// ==========================================

ISR(USART_RX_vect) {

  char receivedData = UDR0;

  uint8_t nextHead =
      (rxHead + 1) % RX_BUFFER_SIZE;

  if (nextHead != rxTail) {

    rxBuffer[rxHead] = receivedData;

    rxHead = nextHead;
  }
}

// ==========================================
// 8. UART RING BUFFER READ
// ==========================================

int UART_Read() {

  int data = -1;

  ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {

    if (rxHead != rxTail) {

      data = rxBuffer[rxTail];

      rxTail =
          (rxTail + 1) % RX_BUFFER_SIZE;
    }
  }

  return data;
}

// ==========================================
// 9. TEMPERATURE MODEL
// ==========================================

void Update_Temperature() {

  float heatingEffect =
      heaterPower * 0.01;

  float coolingEffect =
      (actualTemperature - 25.0) * 0.02;

  actualTemperature +=
      heatingEffect - coolingEffect;
}

// ==========================================
// 10. IIR FILTER
// ==========================================

void IIR_Filter() {

  filteredTemperature =
      alpha * actualTemperature +
      (1.0 - alpha) * filteredTemperature;
}

// ==========================================
// 11. PI CONTROLLER
// ==========================================

void PI_Controller() {

  float error =
      setpoint - filteredTemperature;

  integral += error * dt;

  // Integral limiting
  if (integral > 200.0) {
    integral = 200.0;
  }

  if (integral < -200.0) {
    integral = -200.0;
  }

  float output =
      (Kp * error) + (Ki * integral);

  // Limit heater power
  if (output > 100.0) {
    output = 100.0;
  }

  if (output < 0.0) {
    output = 0.0;
  }

  heaterPower = output;
}

// ==========================================
// 12. POTENTIOMETER SETPOINT
// ==========================================

void Update_Setpoint_From_Pot() {

  if (!uartSetpointActive) {

    unsigned int adcValue = ADC_Read();

    setpoint =
        20.0 + (adcValue / 1023.0) * 60.0;
  }
}

// ==========================================
// 13. UART COMMAND PROCESSING
// ==========================================

void Process_Command(char *command) {

  if (strncmp(command, "SET ", 4) == 0 ||
      strncmp(command, "set ", 4) == 0) {

    int value = atoi(command + 4);

    if (value >= 20 && value <= 80) {

      setpoint = value;

      uartSetpointActive = true;

      UART_Print("Setpoint updated: ");

      char number[8];

      itoa(value, number, 10);

      UART_Print(number);

      UART_Print(" C\r\n");
    }

    else {

      UART_Print(
        "Invalid setpoint! Enter 20-80.\r\n"
      );
    }
  }

  else if (strcmp(command, "POT") == 0 ||
           strcmp(command, "pot") == 0) {

    uartSetpointActive = false;

    UART_Print(
      "Potentiometer control enabled.\r\n"
    );
  }

  else if (strlen(command) > 0) {

    UART_Print(
      "Unknown command. Use SET 20-80 or POT.\r\n"
    );
  }
}

void UART_Process_Commands() {

  int receivedData;

  while ((receivedData = UART_Read()) != -1) {

    char receivedChar = (char)receivedData;

    if (receivedChar == '\r' ||
        receivedChar == '\n') {

      if (commandIndex > 0) {

        commandBuffer[commandIndex] = '\0';

        Process_Command(commandBuffer);

        commandIndex = 0;
      }
    }

    else {

      if (commandIndex < sizeof(commandBuffer) - 1) {

        commandBuffer[commandIndex++] =
            receivedChar;
      }

      else {

        commandIndex = 0;

        UART_Print("Command too long.\r\n");
      }
    }
  }
}

// ==========================================
// 14. UART TELEMETRY
// ==========================================

void UART_SendData() {

  char setpointText[12];
  char actualText[12];
  char filteredText[12];
  char heaterText[12];
  char pwmText[12];

  char message[120];

  dtostrf(setpoint, 6, 2, setpointText);

  dtostrf(actualTemperature, 6, 2, actualText);

  dtostrf(filteredTemperature, 6, 2, filteredText);

  dtostrf(heaterPower, 6, 2, heaterText);

  itoa(OCR2B, pwmText, 10);

  snprintf(
    message,
    sizeof(message),
    "Setpoint: %s C | Actual: %s C | Filtered: %s C | Heater: %s %% | PWM: %s\r\n",
    setpointText,
    actualText,
    filteredText,
    heaterText,
    pwmText
  );

  UART_Print(message);
}

// ==========================================
// 15. SETUP
// ==========================================

void setup() {

  cli();

  ADC_Init();

  PWM_Init();

  UART_Init();

  Timer_Init();

  sei();

  UART_Print(
    "\r\nTemperature Controller Started\r\n"
  );

  UART_Print(
    "Commands: SET 20-80 or POT\r\n"
  );
}

// ==========================================
// 16. MAIN LOOP - COOPERATIVE SCHEDULER
// ==========================================

void loop() {

  static unsigned long previousADC = 0;

  static unsigned long previousControl = 0;

  static unsigned long previousTelemetry = 0;

  unsigned long currentTick;

  // Safely read the 32-bit timer tick
  ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {

    currentTick = systemTick;
  }

  // Process incoming UART commands
  UART_Process_Commands();

  // ADC task - every 100 ms
  if (currentTick - previousADC >= 10) {

    previousADC = currentTick;

    Update_Setpoint_From_Pot();
  }

  // Temperature and control task - every 100 ms
  if (currentTick - previousControl >= 10) {

    previousControl = currentTick;

    Update_Temperature();

    IIR_Filter();

    PI_Controller();

    PWM_Update();
  }

  // Telemetry task - every 500 ms
  if (currentTick - previousTelemetry >= 50) {

    previousTelemetry = currentTick;

    UART_SendData();
  }
}
