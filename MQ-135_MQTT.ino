/*
 * Envío de información del DHT11 por MQTT
 * por: Hugo Escalpelo
 * Fecha: 28 de julio de 2021
 * Actualizado por: Gustavo M-A.
 * Fecha: 25 de abril de 2023
 * 
 * Este programa realiza la lectura del sensor DHT11 con ayuda de la biblioteca
 * de Adafruit y envía el temperatura y humedad relativa por MQTT en un JSON.
 * Este programa está basado en el programa MQTT Basic y JSON básic del repositorio
 * de Código IoT
 * 
 * Componente     PinESP32CAM     Estados lógicos
 * ledStatus------GPIO 33---------On=>LOW, Off=>HIGH
 * ledFlash-------GPIO 4----------On=>HIGH, Off=>LOW
 * 
 * DHT11    ESP32CAM
 * S--------GPIO 13
 * GND------GND
 * +--------5V 
 */

//Bibliotecas
#include <WiFi.h>  // Biblioteca para el control de WiFi
#include <PubSubClient.h> //Biblioteca para conexion MQTT
const int pinMQ135 = 14; // Pin de entrada para el MQ-135
//Datos de WiFi
const char* ssid = "IZZI-EF0D";  // Aquí debes poner el nombre de tu red, en nuestro caso generamos una red local
const char* password = "C863FC34EF0D";  // Aquí debes poner la contraseña de tu red
//const char* mqtt_server = "192.168.1.102"; // Si estas en una red local, coloca la IP asignada, en caso contrario, coloca la IP publica
//IPAddress server(192,168,1,102);
const char* mqtt_server = "192.168.0.9"; // Si estas en una red local, coloca la IP asignada, en caso contrario, coloca la IP publica
IPAddress server(192,168,0,9);

// Objetos
WiFiClient espClient; // Este objeto maneja los datos de conexion WiFi
PubSubClient client(espClient); // Este objeto maneja los datos de conexion al broker
// Variables
int flashLedPin = 4;  // Para indicar el estatus de conexión
int statusLedPin = 33; // Para ser controlado por MQTT
long timeNow, timeLast; // Variables de control de tiempo no bloqueante
int data = 0; // Contador
int wait = 1000;  // Indica la espera cada 1 segundos para envío de mensajes MQTT
// Inicialización del programa
void setup() {
  // Iniciar comunicación serial
  Serial.begin (115200);
  Serial.println ("Programa iniciado");
  pinMode(pinMQ135, INPUT);
  adcAttachPin(pinMQ135); // Configura el pin como entrada ADC
  analogSetPinAttenuation(pinMQ135, ADC_11db); // Configura la atenuación del ADC
  //
  pinMode (flashLedPin, OUTPUT);
  pinMode (statusLedPin, OUTPUT);
  digitalWrite (flashLedPin, LOW);
  digitalWrite (statusLedPin, HIGH);

  Serial.println();
  Serial.println();
  Serial.print("Conectar a ");
  Serial.println(ssid);
 
  /*WiFi.begin(ssid, password); // Esta es la función que realiz la conexión a WiFi
 
  while (WiFi.status() != WL_CONNECTED) { // Este bucle espera a que se realice la conexión
    digitalWrite (statusLedPin, HIGH);
    delay(500); //dado que es de suma importancia esperar a la conexión, debe usarse espera bloqueante
    digitalWrite (statusLedPin, LOW);
    Serial.print(".");  // Indicador de progreso
    delay (5);
  }*/
    delay (1000); // Esta espera es solo una formalidad antes de iniciar la comunicación con el broker
}// fin del void setup ()

// Cuerpo del programa, bucle principal
//int valorADC=0;

void loop() {
  //Verificar siempre que haya conexión al broker
    int valorADC = analogRead(pinMQ135);
  float voltaje = valorADC * 3.3 / 4095.0; // Conversión a voltios
  float ppm = map(voltaje, 0, 3.3, 0, 1000); // Conversión a ppm (ajusta según la calibración)
  Serial.print("Valor ADC: ");
  Serial.print(valorADC);
  Serial.print(" | Voltaje: ");
  Serial.print(voltaje);
  Serial.print(" V | PPM: ");
  Serial.print(ppm);
  Serial.println(" ppm");
  delay(1000);
  conect();
  //Serial.println("Cliente conectado, si no reconectar");
  if (!client.connected()) {
    reconnect();  // En caso de que no haya conexión, ejecutar la función de reconexión, definida despues del void setup ()
    Serial.println("Se ha mandado a la funcion reconectar GMA");
  }// fin del if (!client.connected())
  client.loop(); // Esta función es muy importante, ejecuta de manera no bloqueante las funciones necesarias para la comunicación con el broker
  delay(wait);
  timeNow = millis(); // Control de tiempo para esperas no bloqueantes
  
  
  if (timeNow - timeLast > wait) { // Manda un mensaje por MQTT cada cinco segundos
   //if (true) {
    timeLast = timeNow; // Actualización de seguimiento de tiempo
    // Obtener temperatura y humedad

  
  // Clasificación de la calidad del aire
  if (ppm < 200) {
    Serial.println("Calidad del aire: Buena");
  } else if (ppm < 400) {
    Serial.println("Calidad del aire: Moderada");
  } else if (ppm < 600) {
    Serial.println("Calidad del aire: Mala");
  } else {
    Serial.println("Calidad del aire: Muy mala");
  }
  
  //delay(1000);

    // Secuencia que se asegura de que la conexión con el sensor exista
    if (isnan(valorADC )) {
      Serial.println(F("Failed to read from DHT sensor!"));
      return;
    }

    //printLocalTime();
    //String json = "{\"id\":\"Incubadora\",\"temp\":"+String(t)"}";
    String json = "{\"Calidad\":"+String(ppm)+"}";
    //String json = "{\"id\":\"Temperatura\",\"Calidad\":"+String(ppm)"}";
    Serial.println(json); // Se imprime en monitor solo para poder visualizar que el string esta correctamente creado
    int str_len = json.length() + 1;//Se calcula la longitud del string
    char char_array[str_len];//Se crea un arreglo de caracteres de dicha longitud
    json.toCharArray(char_array, str_len);//Se convierte el string a char array    
    client.publish("FCaEI/mqtt/GMA/CalidadAire", char_array); 
    //codigoIoT/flow5/mqtt/clima, o checar si es: codigoIoT/Mor/mqtt/flow4 (checar  *) 
    delay(1000);    
  }// fin del if (timeNow - timeLast > wait)
    WiFi.disconnect(true);
  delay(500);
}// fin del void loop ()

// Funciones de usuario

// Esta función permite tomar acciones en caso de que se reciba un mensaje correspondiente a un tema al cual se hará una suscripción
void callback(char* topic, byte* message, unsigned int length) {

  // Indicar por serial que llegó un mensaje
  Serial.print("Llegó un mensaje en el tema: ");
  Serial.print(topic);

  // Concatenar los mensajes recibidos para conformarlos como una varialbe String
  String messageTemp; // Se declara la variable en la cual se generará el mensaje completo  
  for (int i = 0; i < length; i++) {  // Se imprime y concatena el mensaje
    Serial.print((char)message[i]);
    messageTemp += (char)message[i];
  }

  // Se comprueba que el mensaje se haya concatenado correctamente
  Serial.println();
  Serial.print ("Mensaje concatenado en una sola variable: ");
  Serial.println (messageTemp);

  // En esta parte puedes agregar las funciones que requieras para actuar segun lo necesites al recibir un mensaje MQTT

  // Ejemplo, en caso de recibir el mensaje true - false, se cambiará el estado del led soldado en la placa.
  // El ESP323CAM está suscrito al tema codigoIoT/ejemplo/mqttin
  if (String(topic) == "FCaEI/mqtt/GMA/CalidadAire") {  // En caso de recibirse mensaje en el tema codigoIoT/ejemplo/mqttin
    if(messageTemp == "true"){
      Serial.println("Led encendido");
      digitalWrite(flashLedPin, HIGH);
    }// fin del if (String(topic) == "codigoIoT/ejemplo/mqttin")
    else if(messageTemp == "false"){
      Serial.println("Led apagado");
      digitalWrite(flashLedPin, LOW);
    }// fin del else if(messageTemp == "false")
  }// fin del if (String(topic) == "codigoIoT/ejemplo/mqttin")
}// fin del void callback

// Función para reconectarse
void reconnect() {
  // Bucle hasta lograr conexión
  while (!client.connected()) { // Pregunta si hay conexión
    Serial.print("Tratando de contectarse...");
    // Intentar reconexión
    if (client.connect("ESP32CAMClient")) { //Pregunta por el resultado del intento de conexión
      Serial.println("Conectado");
      //client.subscribe("codigoIoT/mqtt"); // Esta función realiza la suscripción al tema
      client.subscribe("FCaEI/mqtt/GMA/CalidadAire"); // Esta función realiza la suscripción al tema
    }// fin del  if (client.connect("ESP32CAMClient"))
    else {  //en caso de que la conexión no se logre
      Serial.print("Conexion fallida, Error rc=");
      Serial.print(client.state()); // Muestra el codigo de error
      Serial.println(" Volviendo a intentar en 5 segundos");
      // Espera de 5 segundos bloqueante
      delay(1000);
      Serial.println (client.connected ()); // Muestra estatus de conexión
    }// fin del else
  }// fin del bucle while (!client.connected())
}// fin de void reconnect(

void printLocalTime()
{
  struct tm timeinfo;
  if(!getLocalTime(&timeinfo)){
    Serial.println("Failed to obtain time");
    return;
  }
  Serial.println(&timeinfo, "%A, %B %d %Y %H:%M:%S");
}
void conect()
{
  WiFi.begin(ssid, password); // Esta es la función que realiz la conexión a WiFi
 
  while (WiFi.status() != WL_CONNECTED) { // Este bucle espera a que se realice la conexión
    digitalWrite (statusLedPin, HIGH);
    delay(500); //dado que es de suma importancia esperar a la conexión, debe usarse espera bloqueante
    digitalWrite (statusLedPin, LOW);
    Serial.print(".");  // Indicador de progreso
    delay (5);
  }
    // Cuando se haya logrado la conexión, el programa avanzará, por lo tanto, puede informarse lo siguiente
  Serial.println();
  Serial.println("WiFi conectado");
  Serial.println("Direccion IP: ");
  Serial.println(WiFi.localIP());

  // Si se logro la conexión, encender led
  if (WiFi.status () > 0){
  digitalWrite (statusLedPin, LOW);
     Serial.println("Linea 88, wifi estatus, se logro la conexion");
  delay (1000); // Esta espera es solo una formalidad antes de iniciar la comunicación con el broker

   Serial.println("Comienza la conexion al broquer");
  // Conexión con el broker MQTT
  client.setServer(server, 1883); // Conectarse a la IP del broker en el puerto indicado
  //client.setCallback(callback); // Activar función de CallBack, permite recibir mensajes MQTT y ejecutar funciones a partir de ellos
  delay(1500);  // Esta espera es preventiva, espera a la conexión para no perder información
  Serial.println("Termina la conexion al broquer");
  timeLast = millis (); // Inicia el control de tiempo
  }
}
