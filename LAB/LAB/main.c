/*
 * LAB.c
 *
 * Created: 12/04/2026 16:45:48
 * Author : Wendy Samira Hernández Rivera
 * Description: Implementación de ADC
 */ 

#define F_CPU 16000000UL
#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/delay.h>

// --- VARIABLES GLOBALES ---
volatile uint8_t contador = 0;
volatile uint8_t estado_anterior = 0x0C;
volatile uint8_t valorADC = 0;

// TABLA ÁNODO COMÚN (0 enciende, 1 apaga)
uint8_t hexaDisplay[] = {
	0xC0, 0xF9, 0xA4, 0xB0, 0x99, 0x92, 0x82, 0xF8,
	0x80, 0x90, 0x88, 0x83, 0xC6, 0xA1, 0x86, 0x8E
};

// --- PROTOTIPOS ---
void setup(void);

int main(void) {
	setup();
	sei(); // Habilitar interrupciones
	
	while (1) {
		// 1. Iniciar conversión ADC
		ADCSRA |= (1 << ADSC);
		
		// 2. Contador de 8 bits (LEDs)
		// Bits 0-5 en PB0-PB5
		PORTB = (PORTB & 0xC0) | (contador & 0x3F);
		// Bits 6-7 en PC0-PC1
		PORTC = (PORTC & 0xFC) | ((contador >> 6) & 0x03);

		// 3. Alarma (Post-Lab): Comparar ADC vs Contador
		if (valorADC > contador) {
			PORTB |= (1 << PB6); // Encender alarma en PB6
			} else {
			PORTB &= ~(1 << PB6);
		}

		// 4. Multiplexado de Displays (ADC en Hexadecimal)
		uint8_t highNibble = (valorADC >> 4) & 0x0F;
		uint8_t lowNibble = valorADC & 0x0F;

		// Display Unidades (PC5)
		PORTD = hexaDisplay[lowNibble];
		PORTC |= (1 << PC5); PORTC &= ~(1 << PC4);
		_delay_ms(2);

		// Display Decenas (PC4)
		PORTD = hexaDisplay[highNibble];
		PORTC |= (1 << PC4); PORTC &= ~(1 << PC5);
		_delay_ms(2);
	}
}

void setup(void) {
	// 1. CONFIGURACIÓN DE PUERTOS
	DDRD = 0xFF;  // Todos los segmentos (A-G + D7) como salida
	DDRB |= 0x7F; // LEDs (0-5) y Alarma (PB6)
	DDRC |= 0x33; // LEDs (0-1) y Control de Displays (PC4 y PC5) como SALIDA
	
	DDRC &= ~0x0C; // Botones PC2 y PC3 como ENTRADA
	PORTC |= 0x0C; // Pull-ups para los botones

	// 2. CONFIGURACIÓN DEL ADC (ESPECÍFICO PARA A6)
	ADMUX = 0; // LIMPIEZA TOTAL: Evita que queden canales anteriores activos
	
	// REFS0: Referencia a AVcc (5V)
	// ADLAR: Justificado a la izquierda (el valor de 8 bits queda en ADCH)
	ADMUX |= (1 << REFS0) | (1 << ADLAR);

	// SELECCIÓN DE CANAL 6 (ADC6):
	// Para el Canal 6 en el 328PB, solo MUX2 y MUX1 deben estar en 1 (0110 binario)
	// Si MUX0 estuviera en 1, leería el Canal 7 o el 5 por error.
	ADMUX |= (1 << MUX2) | (1 << MUX1);

	// CONFIGURACIÓN DE CONTROL
	// Habilitar ADC (ADEN), Habilitar Interrupción (ADIE)
	// Prescaler de 128 para estabilidad (ADPS 2,1,0)
	ADCSRA = (1 << ADEN) | (1 << ADIE) | (1 << ADPS2) | (1 << ADPS1) | (1 << ADPS0);
	
	// 3. INTERRUPCIONES PCINT (Para los botones)
	PCICR |= (1 << PCIE1);
	PCMSK1 |= (1 << PCINT10) | (1 << PCINT11);
}

// --- RUTINAS DE INTERRUPCIÓN ---

// Interrupción de Botones
ISR(PCINT1_vect) {
	uint8_t estado_actual = PINC & 0x0C;
	// Botón PC2 (Incrementar)
	if (!(estado_actual & (1 << PINC2)) && (estado_anterior & (1 << PINC2))) {
		contador++;
	}
	// Botón PC3 (Decrementar)
	if (!(estado_actual & (1 << PINC3)) && (estado_anterior & (1 << PINC3))) {
		contador--;
	}
	estado_anterior = estado_actual;
}

// Interrupción de ADC (Se activa cuando termina la conversión)
ISR(ADC_vect) {
	valorADC = ADCH; // Guardar los 8 bits superiores
}
