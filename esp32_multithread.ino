/*
 Core 0: Kasvattaa globaalia tilaa jatkuvasti
 Core 1: Raportoi tilan käyttäjälle
 */


QueueHandle_t tulosJono;

// Core 0 - Laskee jatkuvasti kasvavaa lukua
void TaskLaskenta( void * pvParameters ){

  unsigned long jatkuvaLuku = 0; 

  for(;;){
    // Lisätään lukuun jotain jokaisella kierroksella
    jatkuvaLuku++;

    // Lähetetään UUSIN luku jonoon. 
    // xQueueOverwrite on ammattilaisen valinta tilatiedolle: 
    // se korvaa vanhan viestin, jos kukaan ei' ole lukenut sitä vielä.
    xQueueOverwrite(tulosJono, &jatkuvaLuku);
    
    // Pidetään laskenta vakaana (10 päivitystä sekunnissa)
    vTaskDelay(pdMS_TO_TICKS(100)); 
  }
}

// Core 1 - Ohjaus ja Serial-raportointi
void TaskKontrolli( void * pvParameters ){


  pinMode(2, OUTPUT);

  unsigned long lukuVastaanotettu = 0;

  for(;;){
    // LED-vilkutus (varmistaa että ydin 1 ei' jumiudu)
    digitalWrite(2, HIGH);
    vTaskDelay(pdMS_TO_TICKS(50));
    digitalWrite(2, LOW);
    vTaskDelay(pdMS_TO_TICKS(450));

    // Luetaan uusin luku jonosta
    
    // Käytetään pdMS_TO_TICKS(0), eli ei' odoteta jos jono on tyhjä
    if(xQueueReceive(tulosJono, &lukuVastaanotettu, 0) == pdPASS) {
      Serial.print("[Core 1] Vastaanotettu Core 0:lta: ");
      Serial.println(lukuVastaanotettu);
    }
  }
}

void setup() {
  Serial.begin(115200);

  // Alustetaan jono yhdelle viestille (Overwrite-tyylinen käyttö)
  tulosJono = xQueueCreate(1, sizeof(unsigned long));

  if(tulosJono == NULL) {
    Serial.println("Kriittinen virhe: Jonoa ei' voitu luoda!");
    return;
  }

  // Tehtävien jako ytimille
  xTaskCreatePinnedToCore(TaskLaskenta, "Laskija", 2048, NULL, 1, NULL, 0);
  xTaskCreatePinnedToCore(TaskKontrolli, "Ohjaaja", 2048, NULL, 1, NULL, 1);
}

void loop() {
  // FreeRTOS hallitsee, loop() poistetaan käytöstä
  vTaskDelete(NULL);
}