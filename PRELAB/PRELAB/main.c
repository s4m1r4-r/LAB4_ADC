/*
 * Prelab4.c
 *
 * Created: 01/04/2026 22:18:22
 * Author: Samira Hernández
 * Description: Contador binario de 8 bits
 */


/****************************************/
// HEAD (Libraries)
#define F_CPU 16000000UL
#include <avr/io.h>
#include <util/delay.h>
#include <avr/interrupt.h>

// VARIABLES
volatile uint8_t contador = 0;
volatile uint8_t estado_anterior = 0x0C; // PC2 y PC3 inicialmente en 1 (pull-up)

/****************************************/
// FUNCTION PROTOTYPES
void setup(void); 
void initADC();

/****************************************/
// MAIN FUNCTION

int main(void) {
	setup();
	sei(); // Habilitar interrupciones globales

	while (1) {
		// Mapeo del contador a los LEDs
		// Bits 0-5 -> PB0-PB5
		PORTB = (PORTB & 0xC0) | (contador & 0x3F);
		
		// Bits 6-7 -> PC0-PC1
		PORTC = (PORTC & 0xFC) | ((contador >> 6) & 0x03);
	}
}



/****************************************/
// NON-INTERRUPT SUBROUTINES
void setup(void) {
	// LEDs: PB0-PB5 y PC0-PC1 como salidas
	DDRB |= 0x3F;
	DDRC |= 0x03;

	// Botones: PC2 y PC3 como entradas con Pull-up
	DDRC &= ~0x0C;
	PORTC |= 0x0C;

	// --- Configuración de Interrupciones para Puerto C ---
	// 1. Habilitar el grupo de interrupciones PCIE1 (asociado al Puerto C)
	PCICR |= (1 << PCIE1);
	
	// 2. Habilitar pines específicos: PCINT10 (PC2) y PCINT11 (PC3)
	PCMSK1 |= (1 << PCINT10) | (1 << PCINT11);
}

/****************************************/
// INTERRUPT ROUTINES
ISR(PCINT1_vect) {
	uint8_t estado_actual = PINC & 0x0C; // Leer solo los pines de los botones
	
	// Detectar si PC2 cambió de 1 a 0 (Flanco de bajada - Incrementar)
	if (!(estado_actual & (1 << PINC2)) && (estado_anterior & (1 << PINC2))) {
		contador++;
	}
	
	// Detectar si PC3 cambió de 1 a 0 (Flanco de bajada - Decrementar)
	if (!(estado_actual & (1 << PINC3)) && (estado_anterior & (1 << PINC3))) {
		contador--;
	}
	
	estado_anterior = estado_actual; // Guardar estado para la próxima interrupción
}

void initADC()
{
	ADMUX = 0;
	// AREF = AVxc, justificación a la izquierda; Selección ADC6
	ADMUX  |=(1<<REFS0)	| (1 << ADLAR)| (1 << MUX2)|(1 << MUX1)|(1 << MUX0);
	ADCSRA = 0;
	// Habilitar ADC y seleccionar prescaler = 8; 1MHz/8 = 125 kHz
	ADCSRA |= (1 << ADEN) | (1 << ADIE)| (1 << ADPS2)| (1 << ADPS1)|(1 << ADPS0);
}


ISR(ADC_vect)
{
	PORTD = ADCH;
	ADCSRA |= (1 << ADSC);
}
