/*   
Programacion remota para STM32 via UART, utilizando bootloader de ST
Pruebas realizadas en STM32F103C8T6

AAC - Septiembre 2024
*/


#include "STM32-OTA.h"



void stm32SendCommand(unsigned char commd) {    // Tested
  Serial2.write(commd);
  Serial2.write(~commd);
}

unsigned char stm32Erase() {     // Tested
	unsigned char eraseflag = 0;
	stm32SendCommand(STM32ERASE);
	while (!Serial2.available());
	if (Serial2.read() == STM32OK)
	{
		Serial2.write(0xFF);
		Serial2.write(0x00);
	}
	else 
		return STM32ERR;
	while (!Serial2.available());
	eraseflag = Serial2.read();
	return eraseflag;
}

unsigned char stm32Erasen() {     // Tested
  unsigned char eraseflag = 0;
  stm32SendCommand(STM32ERASEN);
  while (!Serial2.available());
  if (Serial2.read() == STM32OK)
  {
    Serial2.write(0xFF);
    Serial2.write(0xFF);
    Serial2.write(0x00);
  }
  else return STM32ERR;
  while (!Serial2.available());
  eraseflag = Serial2.read();
  return eraseflag;
}

// No test yet
unsigned char stm32Run()   {
  stm32SendCommand(STM32RUN);
  while (!Serial2.available());
  if (Serial2.read() == STM32OK) {
    stm32Address(STM32STADDR);
    return STM32OK;
  }
  else
    return STM32ERR;
}

// No test yet
unsigned char stm32Read(unsigned char * rdbuf, unsigned long rdaddress, unsigned char rdlong) {
  //unsigned char eraseflag = 0;
  stm32SendCommand(STM32RD);
  while (!Serial2.available());
  if (Serial2.read() == STM32OK)
    stm32Address(rdaddress);
  else return STM32ERR;
  while (!Serial2.available());
  if (Serial2.read() == STM32OK)
    stm32SendCommand(rdlong);
  while (!Serial2.available());
  size_t rdlen = Serial2.available();
  Serial2.readBytes(rdbuf, rdlen);
  return STM32OK;
}

unsigned char stm32Address(unsigned long addr) {    // Tested
	unsigned char sendaddr[4];
	unsigned char addcheck = 0;
	sendaddr[0] = addr >> 24;
	sendaddr[1] = (addr >> 16) & 0xFF;
	sendaddr[2] = (addr >> 8) & 0xFF;
	sendaddr[3] = addr & 0xFF;
	
	#if MODO_DEPURACION>2
		Serial.print("Dato enviado correctamente a la tarjeta: 0x");
	#endif
	for (int i = 0; i <= 3; i++) {
		Serial2.write(sendaddr[i]);
		addcheck ^= sendaddr[i];
		#if MODO_DEPURACION>2
			if(sendaddr[i]<0x10)
				Serial.print('0');
			Serial.print(sendaddr[i],HEX);
		#endif
	}
	Serial2.write(addcheck);
	#if MODO_DEPURACION>2
		Serial.print(addcheck,HEX);
		Serial.println("  ");
	#endif
	while (!Serial2.available());
	return Serial2.read();
}

unsigned char stm32SendData(unsigned char * data, unsigned char datalen) {     // Tested
	//int sdata[datalen];
	Serial2.write(datalen);
	#if MODO_DEPURACION>2
		Serial.print(datalen);
	#endif
	for (int i = 0; i <= datalen; i++) {
		Serial2.write(data[i]);
   /// Serial.print(data[i]);
		#if MODO_DEPURACION>2
			Serial.print(data[i],HEX);
			Serial.print(" ");
		#endif
	}
	Serial2.write(getChecksum(data, datalen));
	#if MODO_DEPURACION>2
		Serial.print(getChecksum(data, datalen),HEX);
		Serial.println();
	#endif
	while (!Serial2.available());
	return Serial2.read();
}

char stm32Version() {     // Tested
  unsigned char vsbuf[14];
  stm32SendCommand(STM32GET);
  while (!Serial2.available());
  vsbuf[0] = Serial2.read();
  if (vsbuf[0] != STM32OK)
    return STM32ERR;
  else {
    Serial2.readBytesUntil(STM32OK, vsbuf, 14);
    return vsbuf[1];
  }
}

String stm32GetId() {     // Tested
int getid = 0;
unsigned char sbuf[5];
	stm32SendCommand(STM32ID);
	while (!Serial2.available());
	sbuf[0] = Serial2.read();

	if (sbuf[0] == STM32OK) {
		Serial2.readBytesUntil(STM32OK, sbuf, 4);
		getid = sbuf[1];
		getid = (getid << 8) + sbuf[2];
		if (getid == 0x410)
			return F10xx8;
		if (getid == 0x412)
			return F10xx6;
		if (getid == 0x418)
			return F107;
		if (getid == 0x444)
			return F03x46;
		if (getid == 0x414)
			return F10xxc;
		if (getid == 0x440)
			return F030x8;
		if (getid == 0x442)
			return F030xc;
    if (getid == 0x413)
			return F40x_41x;
	}
	else{
		return STERR;
	}
	return STERR;
}

unsigned char getChecksum( unsigned char * data, unsigned char len) {    // Tested
  unsigned char lendata = len;
  for (int i = 0; i <= len; i++)
    lendata ^= data[i];
  return lendata;
}


