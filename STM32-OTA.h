/*   
Programacion remota para STM32 via UART, utilizando bootloader de ST
Pruebas realizadas en STM32F103C8T6

AAC - Septiembre 2024
*/


#ifndef _STM32_OTA_H_
	#define _STM32_OTA_H_
#endif
#include <Arduino.h>
/* 
#ifndef	_PUERTO_COM_STM32
	#define	_PUERTO_COM_STM32
	HardwareSerial PUERTO_COM_STM32(1);
	#define	miTX1	17//33 
	#define	miRX1	5//39
#endif
#define	COM_STM32	PUERTO_COM_STM32

*/

  #define	miTX1	17//33 
	#define	miRX1	5//39

#define	MODO_DEPURACION		3


#define STERR     		"ERROR"
#define STM32INIT  		0x7F          // Send Init command 
#define STM32OK  		  0x79          // return ACK
#define STM32ROK  		0x1F          // return NACK
#define STM32GET  		0             // get version command
#define STM32RUN  		0x21          // Restart and Run programm
#define STM32RD  		  0x11          // Read flash command
#define STM32WR  		  0x31          // Write flash command
#define STM32UNPCTWR  0x73          // Unprotest WR command
#define STM32ERASE  	0x43          // Erase flash command
#define STM32ERASEN 	0x44          // Erase extended flash command
#define STM32ID  		  0x02          // get chip ID command
#define STM32STADDR  	0x8000000     // STM32 codes start address			

#define STM32ERR  		0x3F
#define F10xx8  "STM32F103x8/B"     //tested
#define F10xx6  "STM32F103x4/6"		
#define F10xxc  "STM32F103xC/D/E"
#define F107    "STM32F105/107"
#define F03x46  "STM32F03xx4/6"		//tested
#define F030xc  "STM32F030xC"
#define F030x8  "STM32F030x8/05x"
#define F40x_41x "STM32F40x/41x"   // incluye STM32F407VE

void stm32SendCommand(unsigned char commd);
unsigned char stm32Erase();
unsigned char stm32Erasen();
unsigned char stm32Read(unsigned char * rdbuf, unsigned long rdaddress, unsigned char rdlong);
unsigned char stm32Address(unsigned long addr);
unsigned char stm32SendData(unsigned char * data, unsigned char datalen);
unsigned char getChecksum( unsigned char * data, unsigned char len);
String stm32GetId();
char stm32Version();