

/*
 * POSTLAB.c
 *
 * Created: 9/03/2026  21:34
 * Author: Wendy Samira Hernández Rivera
 * Description: Control de displays 7 segmentos con ADC, botones e interrupciones
 */

/****************************************/
// Encabezado (Libraries)
/****************************************/

#define F_CPU 16000000UL

#include <avr/io.h>
#include <util/delay.h>
#include <avr/interrupt.h>

/****************************************/
// Variables globales
/****************************************/

// Variables para botones (antirrebote por software)
volatile uint8_t ButtonLastState_1 = 1;
volatile uint8_t ButtonLastState_2 = 1;

// Contadores principales
volatile uint8_t contador = 0;      // Contador manual con botones
volatile uint8_t contadorADC = 0;   // Valor leído del ADC

// Variables para separar en nibbles
uint8_t LowNibble = 0;
uint8_t HighNibble = 0;

// Tabla para display 7 segmentos (Ánodo común)
// 0 enciende segmento, 1 apaga
// Segmentos conectados a D0–D6
unsigned char hexaDisplay[16] = {
	0x40, 0x79, 0x24, 0x30,
	0x19, 0x12, 0x02, 0x78,
	0x00, 0x10, 0x08, 0x03,
	0x46, 0x21, 0x06, 0x0E
};

// Tiempo de multiplexado
const unsigned int tMulx = 5;

/****************************************/
// Function prototypes
/****************************************/

void initADC(void);     // Inicializa ADC
void dec_hex(uint8_t);  // Convierte a hexadecimal (nibbles)
void alarm(void);       // Control de alarma
void update_leds(void); // Actualiza LEDs binarios

/****************************************/
// Main Function
/****************************************/

int main(void)
{
	cli();          // Deshabilitar interrupciones globales
	initADC();      // Inicializar ADC
	
	//========================
	// CONFIGURACIÓN DE SALIDAS
	//========================
	
	// Puerto D:
	// PD0–PD6 ? Segmentos A-G
	// PD7 ? Control Display 1
	DDRD = 0xFF;
	PORTD = 0xFF; // Apagar todos (ánodo común)
	
	// Puerto B:
	// PB0–PB5 ? LEDs (D8–D13)
	DDRB |= 0x3F;
	PORTB = 0;
	
	// Puerto C:
	// PC0–PC1 ? LEDs (A0–A1)
	// PC4 ? Display 2
	// PC5 ? LED alarma
	DDRC |= (1<<DDC0)|(1<<DDC1)|(1<<DDC4)|(1<<DDC5);
	
	//========================
	// CONFIGURACIÓN DE ENTRADAS
	//========================
	
	// Botones en A2 (PC2) y A3 (PC3) con resistencia pull-up
	DDRC &= ~((1<<DDC2)|(1<<DDC3));
	PORTC |= (1<<PC2)|(1<<PC3);
	
	// Desactivar USART para usar D0 y D1 como IO
	UCSR0B = 0;

	//========================
	// CONFIGURACIÓN DE INTERRUPCIONES
	//========================
	
	// Habilitar interrupciones por cambio en PORTC
	PCICR |= (1<<PCIE1);
	// Activar interrupciones en PC2 y PC3
	PCMSK1 |= (1<<PCINT10)|(1<<PCINT11);
	
	sei(); // Habilitar interrupciones globales

	//========================
	// LOOP PRINCIPAL
	//========================
	while (1)
	{
		// Iniciar conversión ADC
		ADCSRA |= (1<<ADSC);
		
		// Actualizar LEDs con valor del contador
		update_leds();
		
		// Evaluar condición de alarma
		alarm();
		
		// Separar valor ADC en dos dígitos hexadecimales
		dec_hex(contadorADC);
		
		//========================
		// MULTIPLEXADO DE DISPLAYS
		//========================
		
		// DISPLAY 1 (PD7)
		PORTD = (hexaDisplay[HighNibble] & 0x7F); // Cargar segmentos
		PORTD &= ~(1<<PD7); // Encender display 1 (LOW)
		PORTC |= (1<<PC4);  // Apagar display 2
		_delay_ms(tMulx);
		PORTD |= (1<<PD7);  // Apagar display 1
		
		// DISPLAY 2 (PC4)
		PORTD = (hexaDisplay[LowNibble] & 0x7F);
		PORTC &= ~(1<<PC4); // Encender display 2 (LOW)
		PORTD |= (1<<PD7);  // Apagar display 1
		_delay_ms(tMulx);
		PORTC |= (1<<PC4);  // Apagar display 2
	}
}

/****************************************/
// NON-Interrupt subroutines
/****************************************/

// Actualiza LEDs en binario con el valor del contador
void update_leds(void) {
	// Bits bajos ? PORTB (D8–D13)
	PORTB = (PORTB & 0xC0) | (contador & 0x3F);
	
	// Bits altos ? PORTC (A0–A1)
	PORTC = (PORTC & 0xFC) | ((contador >> 6) & 0x03);
}

// Control del LED de alarma (A5)
void alarm(void){
	if (contadorADC > contador){
		PORTC |= (1<<PC5);  // Encender alarma
	} else {
		PORTC &= ~(1<<PC5); // Apagar alarma
	}
}

// Separar número en nibbles (hexadecimal)
void dec_hex(uint8_t val){
	HighNibble = (val >> 4) & 0x0F;
	LowNibble  = val & 0x0F;
}

// Inicialización del ADC (A6)
void initADC(void){
	// Referencia AVCC, justificado izquierda, canal ADC6
	ADMUX = (1<<REFS0) | (1<<ADLAR) | (1<<MUX2) | (1<<MUX1);
	
	// Habilitar ADC + interrupción + prescaler 128
	ADCSRA = (1<<ADEN) | (1<<ADIE) | 
	         (1<<ADPS2) | (1<<ADPS1) | (1<<ADPS0);
}

/****************************************/
// Interrupt routines
/****************************************/

// Interrupción del ADC
ISR(ADC_vect){
	// Guardar valor alto del ADC (8 bits)
	contadorADC = ADCH;
}

// Interrupción por cambio en botones (PORTC)
ISR(PCINT1_vect){
	
	// Leer estados actuales de botones
	uint8_t ButtonState_1 = (PINC & (1<<PINC2)) ? 1 : 0;
	uint8_t ButtonState_2 = (PINC & (1<<PINC3)) ? 1 : 0;
	
	// Botón 1 ? Incremento
	if ((ButtonState_1 == 0) && (ButtonLastState_1 == 1)){
		contador++;
	}
	ButtonLastState_1 = ButtonState_1;
	
	// Botón 2 ? Decremento
	if ((ButtonState_2 == 0) && (ButtonLastState_2 == 1)){
		contador--;
	}
	ButtonLastState_2 = ButtonState_2;
}
