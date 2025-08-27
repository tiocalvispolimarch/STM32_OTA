#include <Arduino.h>
#include <WiFi.h>
#include "STM32-OTA.h"

#include <HTTPClient.h>


#define	PIN_BOOT0	32
#define	PIN_BOOT1	33
#define PIN_RST 	2

#define	MAX_INTENTOS_INIT	10
String stringtmp;


// Variables globales para almacenar el bin
uint8_t *bufferBIN = nullptr;
int numDatosArchivo = 0;


// ---- Config WiFi ----
const char* ssid = "MdmPromos";
const char* password = "WPromos2022";

// URL del firmware .bin

//const char* firmwareURL = "https://raw.githubusercontent.com/tiocalvispolimarch/CodigoBinariotoSTM32/main/BluePill.bin";
const char* firmwareURL = "https://raw.githubusercontent.com/tiocalvispolimarch/CodigoBinariotoSTM32/refs/heads/main/SMIB_HTTP_SAS_RTOS.bin";

// Prototipos
bool cargarBIN_HTTP(const char *url);
void programarBIN(uint8_t *bufferBIN, int numDatosArchivo);


extern uint8_t *bufferBIN;
extern int numDatosArchivo;


//MODO RUN
void MainFlashMemoryMode(){
  digitalWrite(PIN_RST, LOW);
  delay(100);
	digitalWrite(PIN_BOOT0, LOW);
	digitalWrite(PIN_BOOT1, LOW);
  delay(100);
  digitalWrite(PIN_RST, HIGH);
  Serial.println("MainFlashMemoryMode");
}

//MODO PROGRAMACION
void SystemMemoryMode(){
 	digitalWrite(PIN_BOOT0, HIGH);
	digitalWrite(PIN_BOOT1, LOW);
   digitalWrite(PIN_RST, LOW);
  delay(100);
  digitalWrite(PIN_RST, HIGH);
  Serial.println("SystemMemoryMode");
}


/***********************
 FUNCION PARA PREPARAR AL MICRO STM32 EN MODO PROGRAMACION
	INICIAL LA COMUNICACIÓN CON EL BOOTLOADER DEL MICROCONTROLADOR
 DEVUELVE: 
	0 EN CASO DE FALLA
	1 SI EL MICRO RESPONDIO AL COMANDO DE RECONOCIMIENTO DEL BL
***********************/
bool Inicia_STM32(){
bool salir=0;
int rdtmp=0;
byte numIntentos=0;

	#if	MODO_DEPURACION>0
		Serial.println("Inicia_STM32()");
	#endif

	while( (salir==0) && (numIntentos<MAX_INTENTOS_INIT) ){
		#if	MODO_DEPURACION>0
			Serial.print("Intento: ");
			Serial.println(numIntentos);
		#endif
		
		Serial2.write(STM32INIT);
		delay(10);
		if (Serial2.available() > 0){
			rdtmp = Serial2.read();
			#if	MODO_DEPURACION>0
				Serial.print("Resp STM32: ");
				Serial.println(rdtmp, HEX);
			#endif
		}
		if( (rdtmp == STM32OK) | (rdtmp == STM32ROK) ){
			salir=1;
			#if	MODO_DEPURACION>0
				Serial.print("Resp STM32Init: ");
				Serial.println(rdtmp, HEX);
			#endif
		}
		numIntentos++;
	}
	if(salir==0){
		#if	MODO_DEPURACION>0
			Serial.println("Init error");
		#endif
	}	
	return salir;
}
/***********************
 FUNCION PARA LIMPIAR LA MEMORIA DE CODIGO DEL MICROCONTROLADOR STM32

 DEVUELVE: 
	0 EN CASO DE FALLA
	1 SI LA MEMORIA SE BORRO EXITOSAMENTE
***********************/
bool Limpia_STM32(){
bool salir=0;	
	#if	MODO_DEPURACION>0
		Serial.println("Limpia_STM32()");
	#endif
	stringtmp = stm32GetId();
	#if	MODO_DEPURACION>0
		Serial.print("Resp GetId: ");
		Serial.println(stringtmp);
	#endif
	if (stringtmp == STERR){
		stringtmp = stm32GetId();
		#if	MODO_DEPURACION>0
			Serial.print("Resp GetId: ");
			Serial.println(stringtmp);
		#endif
	}
	
	byte resp = stm32Erase();
	if ( resp== STM32OK){
		#if	MODO_DEPURACION>0
			Serial.print("stm32Erase() OK: ");
			Serial.println(resp,HEX);
		#endif
		salir = 1;
	}
	else{
		resp = stm32Erasen();
		if (resp == STM32OK){
			salir = 1;
			#if	MODO_DEPURACION>0
				Serial.print("stm32Erasen() OK: ");
				Serial.println(resp,HEX);
			#endif
		}
		else{
			#if	MODO_DEPURACION>0
				Serial.print("Error al borrar: ");
				Serial.println(resp,HEX);
			#endif
		}
	}
	return salir;
}





void setup() {
  Serial.begin(115200);
  pinMode(PIN_BOOT0, OUTPUT);
	pinMode(PIN_BOOT1, OUTPUT);
  digitalWrite(PIN_BOOT0, LOW);
	digitalWrite(PIN_BOOT1, LOW);
	pinMode(PIN_RST,   OUTPUT);

  // UART para bootloader del STM32 → Serial2
  Serial2.begin(115200, SERIAL_8E1, miRX1, miTX1);

  // Conectar WiFi
  Serial.printf(" Conectando a WiFi %s...\n", ssid);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\n WiFi conectado");

  // 1️⃣ Descargar firmware desde servidor
  if (!cargarBIN_HTTP(firmwareURL)) {
    Serial.println(" No se pudo descargar firmware");
    return;
  }

  // 2️⃣ Poner STM32 en modo bootloader
  SystemMemoryMode();
  if (!Inicia_STM32()) {
    Serial.println(" No se pudo iniciar STM32 en modo bootloader");
    return;
  }

  // 3️⃣ Borrar flash
  if (!Limpia_STM32()) {
    Serial.println(" Error borrando flash");
    return;
  }

  // 4️⃣ Programar firmware en STM32
  programarBIN(bufferBIN, numDatosArchivo);
  MainFlashMemoryMode();

  // 5️⃣ Liberar memoria
  free(bufferBIN);
  bufferBIN = nullptr;

  Serial.println(" Proceso de OTA finalizado!");
}

void loop() {
 
  // nada
}


#define BLOCK_SIZE 256  // Tamaño de bloque en bytes

// bufferBIN: puntero al array que contiene el .bin ya descargado
// numDatosArchivo: tamaño total del archivo en bytes
void programarBIN(uint8_t *bufferBIN, int numDatosArchivo) {
  uint8_t cflag;
  uint8_t binread[BLOCK_SIZE];
  int bloques = numDatosArchivo / BLOCK_SIZE;
  int ultimo  = numDatosArchivo % BLOCK_SIZE;

  Serial.printf(" Iniciando programación, tamaño archivo: %d bytes\n", numDatosArchivo);

  // 🔥 Escribir bloques completos
  for (int i = 0; i < bloques; i++) {
    memcpy(binread, bufferBIN + (i * BLOCK_SIZE), BLOCK_SIZE);

    stm32SendCommand(STM32WR);
    while (!Serial2.available());
    cflag = Serial2.read();

    if (cflag == STM32OK) {
      uint32_t addr = STM32STADDR + (BLOCK_SIZE * i);
      if (stm32Address(addr) == STM32OK) {
        if (stm32SendData(binread, (BLOCK_SIZE - 1)) == STM32OK) {
          if (MODO_DEPURACION > 1) {
            Serial.printf(" Bloque %d escrito en 0x%08lX\n", i, addr);
          } else {
            Serial.print(".");
          }
        } else {
          Serial.print("x");
        }
      }
    } else {
      Serial.print("*");
    }
  }

  // 🔹 Último bloque (si sobran bytes)
  if (ultimo > 0) {
    memcpy(binread, bufferBIN + (bloques * BLOCK_SIZE), ultimo);

    stm32SendCommand(STM32WR);
    while (!Serial2.available());
    cflag = Serial2.read();

    if (cflag == STM32OK) {
      uint32_t addr = STM32STADDR + (BLOCK_SIZE * bloques);
      if (stm32Address(addr) == STM32OK) {
        if (stm32SendData(binread, ultimo) == STM32OK) {
          Serial.println("\n Último bloque programado!");
        }
      }
    }
  }

  Serial.println("\n Programación finalizada!");
}


// Descarga el archivo .bin desde una URL
bool cargarBIN_HTTP(const char *url) {
  HTTPClient http;
  Serial.printf(" Descargando firmware desde: %s\n", url);

  http.begin(url);
  int httpCode = http.GET();

  if (httpCode != HTTP_CODE_OK) {
    Serial.printf(" Error HTTP: %d\n", httpCode);
    http.end();
    return false;
  }

  numDatosArchivo = http.getSize();
  if (numDatosArchivo <= 0) {
    Serial.println(" Tamaño inválido de archivo");
    http.end();
    return false;
  }

  // Reservar memoria para el binario
  bufferBIN = (uint8_t *)malloc(numDatosArchivo);
  if (!bufferBIN) {
    Serial.println(" No se pudo asignar memoria");
    http.end();
    return false;
  }

  // Descargar en bloques
  WiFiClient *stream = http.getStreamPtr();
  int totalLeido = 0;
  while (http.connected() && totalLeido < numDatosArchivo) {
    size_t size = stream->available();
    if (size) {
      int leidos = stream->readBytes(bufferBIN + totalLeido, size);
      totalLeido += leidos;
      Serial.printf(" %d/%d bytes descargados\n", totalLeido, numDatosArchivo);
    }
    delay(10);
  }

  http.end();

  if (totalLeido == numDatosArchivo) {
    Serial.println(" Firmware descargado con éxito");
    return true;
  } else {
    Serial.println(" Error en descarga incompleta");
    free(bufferBIN);
    bufferBIN = nullptr;
    numDatosArchivo = 0;
    return false;
  }
}


