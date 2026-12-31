// Definição das bibliotecas


#include <esp_now.h>
#include <WiFi.h>
#include "HX711.h"                        //Biblioteca da Balança de carga
#include <OneWire.h>                      //Biblioteca da Temperatura
#include <DallasTemperature.h>            //Biblioteca da Temperatura
#include <PID_v2.h>
#include "WiFi.h"                         // Biblioteca Wifi
#include "PubSubClient.h"                 // Biblioteca Broker
#include "config.h"                       // Credenciais (copie de config.example.h)


// Definição das portarias
#define DT   17                       // Porta do sinal da balança               
#define CK   16                       // Porta do sinal da balança 
float fator_calibracao =  405306.00;  // Fator de calibração aferido na Calibraçao
#define ONE_WIRE_BUS 21               // Porta do sinal do termopar DS18B20
 // definição dos pinos das bombas e dos rabos quentes
 int PWM_PIN_Bomba_fria = 27;
 int PWM_PIN_Bomba_quente = 14; 
 int PWM_PIN_Aquecimento = 12;
 int PWM_PIN_Aquecimento2 = 4;
         
// para os termopares 
int ndispositivos = 0;               // Cte para contar o numero de termopares
const int freq = 1000;
const int resolution = 8;

// definição para algumas instancias para temperatura e balança

HX711 balanca;                                                        // define instancia balança HX711
OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature sensors(&oneWire);                                  // Valor inicial da temperatura

// Obtendo o endereço de cada sensor 
DeviceAddress sensor1_reator;
DeviceAddress sensor2_reator;
DeviceAddress sensor3_reator;
DeviceAddress sensor4_tanque_frio;
DeviceAddress sensor5_tanque_quente;

// PID_Temperatura 

double setpoint, input, output;
double kpt=80, kit=25, kdt=.8;
//Parametros PID da temperatura
PID myPID(&input, &output, &setpoint,kpt,kit,kdt,DIRECT);

//PID_volume_tanque_frio

double setpointn_frio, inputn_frio, outputn_frio;
double kpn_frio=200 ,kin_frio=70 ,kdn_frio=0.025;

//Parametros PID do volume
PID myPIDn_frio(&inputn_frio, &outputn_frio, &setpointn_frio,kpn_frio,kin_frio,kdn_frio,DIRECT);

//PID_volume_tanque_quente

double setpointn_quente, inputn_quente, outputn_quente;
double kpn_quente=200 ,kin_quente=70 ,kdn_quente=0.025;
//Parametros PID do volume
PID myPIDn_quente(&inputn_quente, &outputn_quente, &setpointn_quente,kpn_quente,kin_quente,kdn_quente,DIRECT);



// ESP_NOW (RECEIVER)- Para usarmos é nescessário  

// ESP 32_ Envio da velocidade do motor de passo (MAC em config.h)
uint8_t broadcastAddress[] = MAC_ESP_AGITACAO;

// Observação: A estrutura da msg deve ser igual ao esp secundario
typedef struct struct_message {
  float b;
} struct_message;

// Cria uma estrutura para enviar os dadoss
struct_message myData;

// callback quando os dados são enviados
void OnDataSent(const uint8_t *mac_addr, esp_now_send_status_t status) {
  Serial.print("\r\nLast Packet Send Status:\t");
  Serial.println(status == ESP_NOW_SEND_SUCCESS ? "Delivery Success" : "Delivery Fail");
}


// WiFi - Conexão

const char* ssid = WIFI_SSID;
const char* password = WIFI_PASSWORD;


// IBM CLOUD - Definições das conexões 

#define ORG IBM_ORG
#define DEVICE_TYPE "ESP32"             // nome do dispositivo definido no iot cloud
#define DEVICE_ID IBM_DEVICE_ID        // Mac adress cadastrado no iot cloud
#define TOKEN IBM_TOKEN      // token gerado para autenticação

// definições de segurança e caminho para publicação dos dados
char server[] = ORG ".messaging.internetofthings.ibmcloud.com";
char authMethod[] = "use-token-auth";
char token[] = TOKEN;
char clientId[] = "d:" ORG ":" DEVICE_TYPE ":" DEVICE_ID;

char pubTopic1[] = "iot-2/evt/temperatura1_reator/fmt/json";
char pubTopic2[] = "iot-2/evt/temperatura2_reator/fmt/json";
char pubTopic3[] = "iot-2/evt/temperatura3_reator/fmt/json";
char pubTopic4[] = "iot-2/evt/temperatura4/fmt/json";
char pubTopic5[] = "iot-2/evt/temperatura5/fmt/json";
char pubTopic6[] = "iot-2/evt/volume/fmt/json";
char pubTopic7[] = "iot-2/evt/pwm_bombafria/fmt/json";
char pubTopic8[] = "iot-2/evt/pwm_bombaquente/fmt/json";
char pubTopic9[] = "iot-2/evt/pwm_aquecimento/fmt/json";
char pubTopic10[] = "iot-2/evt/velocidade_agitacao/fmt/json";


// Iniciando o Wifi e o Mqtt- A portaria 1883 é comumente utilizada para a comunicação via broker
WiFiClient wifiClient;
PubSubClient client(server, 1883, NULL, wifiClient);




void setup(){
  // Inicia o protocolo serial
  
  Serial.begin(115220); 
   Serial.print("Connecting to "); 
    Serial.print(ssid);
    WiFi.begin(ssid, password);
    while (WiFi.status() != WL_CONNECTED) {
      delay(500);
      Serial.print(".");
    } 
    Serial.println("");
    
    Serial.print("WiFi connected, IP address: "); 
    Serial.println(WiFi.localIP());

    if (!client.connected()) {
        Serial.print("Reconnecting client to ");
        Serial.println(server);
        while (!client.connect(clientId, authMethod, token)) {
            Serial.print(".");
            delay(500);
        }
        Serial.println("Bluemix connected");
    }



  
  WiFi.mode(WIFI_STA);

  // Init ESP-NOW
  if (esp_now_init() != ESP_OK) {
    Serial.println("Erro ao inicializar o ESPNOW");
    return;
  }

  // Uma vez que o Esp Now é iniciado, nos vamos registrar para mandar CB para 
  // obter o estatus da transmissão dos pacotes
  esp_now_register_send_cb(OnDataSent);
  
  // Register peer
  esp_now_peer_info_t peerInfo;
  memcpy(peerInfo.peer_addr, broadcastAddress, 6);
  peerInfo.channel = 0;  
  peerInfo.encrypt = false;
  
  // Add peer        
  if (esp_now_add_peer(&peerInfo) != ESP_OK){
    Serial.println("Failed to add peer");
    return;
  }
// Definindo valores para os dados que serão enviados
 
    myData.b = 100; // SETA O RPM - 100= 100 RPM

  // Envio da mensagem via ESP-NOW
  esp_err_t result = esp_now_send(broadcastAddress, (uint8_t *) &myData, sizeof(myData));
   
  if (result == ESP_OK) {
    Serial.println("enviado com sucesso");
  }
  else {
    Serial.println("Erro ao enviar os dados");
  }
 
  
  // BALANÇA
  Serial.println("Balança com HX711 - celula de carga 5 Kg");
  Serial.println("Pressione t para Tara");
  balanca.begin(DT, CK);                  // inicio da balança 
  balanca.set_scale(fator_calibracao);    // fator de calibração para ajustar a célula de carga
  balanca.tare();
  
  //TERMOPARES
  sensors.begin();                        // inicia o sensor de temperatura
  ndispositivos = (sensors.getDeviceCount(),DEC);// obtem a contagem de sensores de temparaturas
  Serial.print("Neste barramento foram encontrados ");
  Serial.print(sensors.getDeviceCount(), DEC);
  Serial.println(" sensores.");
  sensors.getAddress(sensor1_reator, 0);
  sensors.getAddress(sensor2_reator, 4);
  sensors.getAddress(sensor3_reator, 2);
  sensors.getAddress(sensor4_tanque_frio, 1);
  sensors.getAddress(sensor5_tanque_quente, 3);
  
  // PID_TEMPERATURA

  setpoint=32;
  myPID.SetMode(AUTOMATIC);
  myPID.SetTunings(kpt,kit,kdt);

  ledcSetup(PWM_PIN_Aquecimento, freq, resolution);
  ledcAttachPin(4, PWM_PIN_Aquecimento);
  ledcSetup( PWM_PIN_Aquecimento2, freq, resolution);
  ledcAttachPin(27, PWM_PIN_Aquecimento);
 
  // PID_NÍVEL Reservatório FRIO
  setpointn_frio=1;
  myPIDn_frio.SetMode(AUTOMATIC);
  myPIDn_frio.SetTunings(kpn_frio,kin_frio,kdn_frio);

  ledcSetup(PWM_PIN_Bomba_fria, freq, resolution);
  ledcAttachPin(12, PWM_PIN_Bomba_fria);

  //   PID_NÍVEL_Reservatório QUENTE

  setpointn_quente=1;
  myPIDn_quente.SetMode(AUTOMATIC);
  myPIDn_quente.SetTunings(kpn_quente,kin_quente,kdn_quente);
  ledcSetup(PWM_PIN_Bomba_quente, freq, resolution);
  ledcAttachPin(14, PWM_PIN_Bomba_quente);
}
long lastMsg = 0;
void loop(){
  client.loop();
 
 Serial.println(" ");
 
  if (Serial.available())
  {
    char temp = Serial.read();
    if (temp == 't' || temp == 'T')
    {
      balanca.tare();
      Serial.println(" Balança zerada");
    }
  }
  
     
 
  sensors.requestTemperatures();

float tsensor1_reator= sensors.getTempC(sensor1_reator);
  Serial.print("Temperatura sensor R1: ");
  Serial.print(tsensor1_reator);
  Serial.println("°C");
  
  float tsensor2_reator= sensors.getTempC(sensor2_reator);
  Serial.print("Temperatura sensor R2: ");
  Serial.print(tsensor2_reator);
  Serial.println("°C");
  
  float tsensor3_reator= sensors.getTempC(sensor3_reator);
  Serial.print("Temperatura sensor R3: ");
  Serial.print(tsensor3_reator);
  Serial.println("°C");
  
  float tsensor4_tanque_frio= sensors.getTempC(sensor4_tanque_frio);
  Serial.print("Temperatura sensor tanque frio: ");
  Serial.print(tsensor4_tanque_frio);
  Serial.println("°C");
  
  float tsensor5_tanque_quente= sensors.getTempC(sensor5_tanque_quente);
  Serial.print("Temperatura sensor tanque quente: ");
  Serial.print(tsensor5_tanque_quente);
  Serial.println("°C");
  
   myPID.Compute();
   ledcWrite(PWM_PIN_Aquecimento, output);
   ledcWrite(PWM_PIN_Aquecimento2, output);

  Serial.print("Temperatura tanque quente: "); 
  Serial.print(input);  
  Serial.println("°C");
  Serial.print("Pwm da temperatura: "); 
  Serial.println(output);

  sensors.requestTemperatures();
  inputn_frio=balanca.get_units(), 1; 
  inputn_quente=balanca.get_units(), 1;
  myPIDn_frio.Compute();
  myPIDn_quente.Compute();
  
  ledcWrite(PWM_PIN_Bomba_fria, outputn_frio);
  ledcWrite(PWM_PIN_Bomba_quente, outputn_quente);

 Serial.print("Volume do Cstr: ");
 Serial.print(inputn_frio);
 Serial.println("litros");
 Serial.print("Pwm_bomba_entrada_fria: ");
 Serial.println(outputn_frio);
 Serial.print("Pwm_bomba_entrada_quente: ");
 Serial.println(outputn_quente);

// Impressão da velocidade do CSTR
 Serial.print("A velocidade de agitação é : ");
 Serial.print(myData.b);
 Serial.println("Rpm");


 long now = millis();
    if (now - lastMsg > 3000) {
        lastMsg = now; 
        client.publish(pubTopic1, String(tsensor1_reator).c_str()); 
        client.publish(pubTopic2, String(tsensor2_reator).c_str()); 
        client.publish(pubTopic3, String(tsensor3_reator).c_str()); 
        client.publish(pubTopic4, String(tsensor4_tanque_frio).c_str()); 
        client.publish(pubTopic5, String(tsensor5_tanque_quente).c_str()); 
        client.publish(pubTopic6, String(inputn_frio).c_str()); 
        client.publish(pubTopic7, String(outputn_frio).c_str()); 
        client.publish(pubTopic8, String(outputn_quente).c_str()); 
        client.publish(pubTopic9, String(output).c_str()); 
        client.publish(pubTopic10, String(myData.b).c_str()); 
               
    }
}



 

 
    /* Controle PI do motor de passo
    
loat y; // variavel de processo
float sp= 30; // valor de setpoint ( valor da temperatura média das 3 temperaturas dentro do CSTR)
float k = 120; ganho de referencia
float h= 0.1;// amostragem( digitalização
float ti=10 // tempo de integração
float kd = k*(1+h/2*ti)) //ganho proporcional
float p=0;
float i=0;


void motor_passo (){



y =map(analogread(A0),20,358,-40,125);// leitura da varial de processo
Serial.print("Vp = ");
Serial.println(y);

float erro = y-sp ;
Serial.print("Erro= ");
Serial.println(Erro);

p=kd*erro; //define o controle proporcional
i =i +((ki*h*e);// define o controle integral

float u = p+i; // define o sinal de controle(Variável manipulada)

u = map ( u, -4098, 0,255);
Serial.print ( "MV = ");
Serial println(u);
analogWrite(10,u); // escreve o sinal de controle no atuador
}
      */
    
