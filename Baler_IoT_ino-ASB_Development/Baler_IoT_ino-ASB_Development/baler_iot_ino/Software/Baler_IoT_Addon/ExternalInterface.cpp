#include "ExternalInterface.h"
#include "Interrupt.h"

bool MultiFunBtnCurState = LOW;     // Stores the current state of the button
bool MultiFunBtnLastState = LOW;    // Stores the last state of the button
bool MultiFunBtnPrsd = false;       // Tracks the button press state
bool MultiFunBtnlongPress = false;  // Tracks if it's a long press
bool IsDeviceInCmdMode = false;
bool getWeightAndTrnsmtPayld = false;
bool baleUnloadingDownEvent = false;
bool ProxSnsrEvntDtctd = false;
bool MultiFunLEDCurState = false;  // Stores the current state of the LED
bool IsLEDONDueToWrpCntExcd = false;
bool waitForOnMultiFuncBtnShortPress = false;
bool IgnoreProxSensEventFor30Sec = false;
bool clearLCDonProxEvent = false;

En_SerialCmd serialCmdEvent = UNDEFINED_SRL;

En_BaleWrapState BaleWrapSt = UNDEFINED;

// the following variables are unsigned longs because the time, measured in
// milliseconds, will quickly become a bigger number than can be stored in an int.
unsigned long prevMillisBaleWrap = 0;
unsigned long PrevMillisPwrUpHx711 = 0;
unsigned long prevMillisMultiFuncStsLED = 0;  // Stores the last time the LED was updated
unsigned long MultiFunBtnPressStartTime = 0;  // Stores the time when the button press started

static unsigned char ProxEventCount = 0;
static unsigned short balecnt = 0;
static unsigned short prevBaleCount = 0;
static float TotalBaleWeight_grms = 0.0;
unsigned long eventIgnoreStartTime = 0.0;
//float CurBaleWeightGrms = 0.0;

extern BalerPayload_S *ptrBalerPayload;
extern bool IsTimerStopped;
extern float knownWeight;
extern ConfigJson_T cnfgJsonData;

String inputString = "";
bool stringComplete = false;
bool isInConfigMode = false;// newly added-12/06/25


void MultiFuncBtnConfig(void) {
  pinMode(MULTI_FUNC_BTN_PIN, INPUT_PULLUP);
}

void MultiFuncStsLEDConfig(void) {
  pinMode(MULTI_FUNC_STATUS_LED_PIN, OUTPUT);
  digitalWrite(MULTI_FUNC_STATUS_LED_PIN, LOW);  // Turn LED off by default
}

void BaleWrapStsBzrConfig(void) {
  pinMode(BALE_WRAP_STATUS_BZR_PIN_RELAY_1, OUTPUT);
  digitalWrite(BALE_WRAP_STATUS_BZR_PIN_RELAY_1, LOW);  // Turn OFF BUZZER by default
  pinMode(RELAY_2, OUTPUT);
  digitalWrite(RELAY_2, LOW);  // Turn OFF BUZZER by default
  pinMode(INDICATOR_PIN, OUTPUT);
  digitalWrite(INDICATOR_PIN, LOW);

  ledcAttachChannel(BUZZER_PIN, PWM_FREQUENCY, PWM_RESOLUTION, PWM_CHANNEL);
}


void attachProximityInterrupt() 
{
    Serial.println("[DEBUG] Inside attachProximityInterrupt()");
    InterruptConfig_T MachEvntAtchIntrpts[] = {
      {PROX_SEN_EVENT_PIN, EN_MACHINE_EVNT_PROXIMITY_SNSR, FALLING}
    };
    attachInterruptFromConfig(MachEvntAtchIntrpts[0]);
    

    Serial.println("[INFO] Proximity interrupt attached");

}


void attachUnloadingInterrupt() 
{ 
   
     Serial.println("[DEBUG] Inside attachUnloadingInterrupt()");
    InterruptConfig_T MachEvntAtchIntrpts[] = {
     {UNLOADING_EVENT_PIN, EN_MACHINE_EVNT_BALE_UNLOADING_DOWN, FALLING}
    };
    attachInterruptFromConfig(MachEvntAtchIntrpts[0]);
    Serial.println("[INFO] Unloading interrupt attached");

}

void MachineConfigOverSerialHndlr(void) {
  if (stringComplete) {
    inputString.trim();  // Removes leading/trailing whitespace incl. \r, \n
    Serial.println(inputString);
    if (inputString == "$SBCFG#") 
    {
      Serial.println("Received config command!");
      isInConfigMode = true;
      serialCmdEvent = MAIN_MENU_OPT_SEL_SRL;
      detachInterrupt(digitalPinToInterrupt(PROX_SEN_EVENT_PIN));//new-11/06
      detachInterrupt(digitalPinToInterrupt(UNLOADING_EVENT_PIN));//new-11/06
      DisplayAnalytics(BALE_INFO_CONFIG_MODE);  // Shows config menu

#if ENABLE_SRL_CMD_DBG
      DisplayMainMenu();
#endif
      powerUp_hx711();
      delay(100);
      SerialCommandsHandlr();
      //DisplayAnalytics(BALE_INFO_CONFIG_UPDATE_DONE);
      powerDown_hx711();
      delay(100);
      isInConfigMode = false; //newly added-12/06
      DisplayAnalytics(BALE_INFO_ATTRIBUTES);//newly added-12/06
      attachProximityInterrupt();//newly added-12/06
      attachUnloadingInterrupt();//newly added-12/06
    }
    else if (inputString.startsWith("$SBCFG,")) 
    {
      Serial.println("entered else if (inputString.startsWith()) condition");
       //isInConfigMode = true;
      detachInterrupt(digitalPinToInterrupt(PROX_SEN_EVENT_PIN));
      detachInterrupt(digitalPinToInterrupt(UNLOADING_EVENT_PIN));
      DisplayAnalytics(BALE_INFO_CFGMODE_CLOUD);
      //powerUp_hx711();
      delay(100);
      HandleSBCFGCommand(inputString);
       //isInConfigMode = false;
      DisplayAnalytics(BALE_INFO_CFGMODE_UPDATE_FROM_CLOUD);
      attachProximityInterrupt();
      attachUnloadingInterrupt();
    }
    else
    {
        Serial.println("[WARN] Unknown serial command format.");
    }
    inputString = "";
    stringComplete = false;
  }
}

void MultiFuncBtnHndlr(void) {
  unsigned long CurrMillis = 0.0;

  // Read the current button state
  MultiFunBtnCurState = digitalRead(MULTI_FUNC_BTN_PIN);

  // Detect a button press
  if (MultiFunBtnCurState == LOW && MultiFunBtnLastState == HIGH) {
    MultiFunBtnPressStartTime = millis();  // Record the start time of the button press
    MultiFunBtnPrsd = true;                // Button is pressed
    MultiFunBtnlongPress = false;          // Reset long press detection
  }

  // Detect button release
  if (MultiFunBtnCurState == HIGH && MultiFunBtnLastState == LOW) {
    if (MultiFunBtnPrsd) {
      CurrMillis = millis();

      if (CurrMillis - MultiFunBtnPressStartTime /*pressDuration*/ >= MULTI_FUNC_BTN_LONG_PRESS_TIME) {
        //OnMultiFuncBtnLongPress();  // Long press detected
      }
      //else if(CurrMillis - MultiFunBtnPressStartTime/*pressDuration*/ < 1000)
      else {
        OnMultiFuncBtnShortPress();  // Short press detected
      }
      MultiFunBtnPrsd = false;  // Reset the button press state
    }
    MultiFunBtnPressStartTime = 0.0;
  }

  //If the button is still pressed, check for long press
  if (MultiFunBtnPrsd) {
    if (millis() - MultiFunBtnPressStartTime /*pressDuration*/ >= MULTI_FUNC_BTN_LONG_PRESS_TIME && !MultiFunBtnlongPress) {
      MultiFunBtnlongPress = true;
      OnMultiFuncBtnLongPress();  // Execute long press function if press exceeds threshold
    }
  }
  // Update the last button state for next loop iteration
  MultiFunBtnLastState = MultiFunBtnCurState;
}


void MultiFuncLEDStateHndlr(void) {
  unsigned long currentMillis = 0;

  if (IsDeviceInCmdMode) {
    currentMillis = millis();  // Get the current time in milliseconds

    // Check if 100 milliseconds have passed
    if (currentMillis - prevMillisMultiFuncStsLED >= MULTI_FUNC_STATUS_LED_INTERVAL) {
      // Save the last time the LED was updated
      prevMillisMultiFuncStsLED = currentMillis;
      // If the LED is on, turn it off, and vice versa
      digitalWrite(MULTI_FUNC_STATUS_LED_PIN, !digitalRead(MULTI_FUNC_STATUS_LED_PIN));  // Toggle LED
    }
  } else {
    if (digitalRead(MULTI_FUNC_STATUS_LED_PIN) == HIGH) {
      digitalWrite(MULTI_FUNC_STATUS_LED_PIN, LOW);
    }
  }
}

// Function for short press
void OnMultiFuncBtnShortPress(void) {
#if ENABLE_DEBUG
  Serial.println("[INFO]Multi Fun Btn Short Press Detected... to reset wrap count");
#endif
  if (waitForOnMultiFuncBtnShortPress == true) {
    ProxEventCount = 0;
#if ENABLE_DEBUG
    Serial.println("[INFO]Reset Prox Event Wrap Count");
#endif
    waitForOnMultiFuncBtnShortPress = false;
    DisplayAnalytics(BALE_INFO_RESET_DONE);
  }

  // powerUp_hx711();
  // delay(100);
  // SetTare();
  // TransmitPayloadOverSerial(EN_DEV_ATTR);
  // powerDown_hx711();
  // delay(100);

  //To-Do: check any delays reqd
  //To-Do: Attach ProxSensor Interrupt?
  //To-Do: Powerup HX711?
}

// Function for long press
void OnMultiFuncBtnLongPress(void) {
//   serialCmdEvent = MAIN_MENU_OPT_SEL_SRL;
// #if ENABLE_SRL_CMD_DBG
//   DisplayMainMenu();
// #endif

//   powerUp_hx711();
//   delay(100);
//   SerialCommandsHandlr();
//   powerDown_hx711();
//   delay(100);
#if ENABLE_DEBUG
  Serial.println("[INFO]Multi Fun Btn Long Press Detected... Tare Offset");
#endif
  powerUp_hx711();
  delay(100);
  SetTare();
  TransmitPayloadOverSerial(EN_DEV_ATTR);
  powerDown_hx711();
  DisplayAnalytics(BALE_INFO_TARE);
  //delay(100);
  //To-Do: check need hx711 init here
}



void DisplayMainMenu(void) {
  Serial.println("\n****************CURRENT CONFIGURATIONS****************");
  Serial.println("[INFO]Current Configurations:");
  Serial.print("[INFO]MachineType:");
  Serial.println(cnfgJsonData.MachineType);
  Serial.print("[INFO]LoadCellCalibFactor:");
  Serial.println(cnfgJsonData.LoadCellCalibFactor);
  Serial.print("[INFO]ThresholdWrapCount:");
  Serial.println(cnfgJsonData.ThresholdWrapCount);
  Serial.print("[INFO]TareOffsetVal:");
  Serial.println(cnfgJsonData.TareOffsetVal);
  Serial.print("[INFO]BaleCount: "); // Added bale count -19/06/25
  Serial.println(cnfgJsonData.BaleCount);
  Serial.print("[INFO]TotalBaleWeight (grms): ");
  Serial.println(cnfgJsonData.TotalBaleWeight);    
  Serial.print("[INFO]VIN: ");
  Serial.println(cnfgJsonData.VIN);
  Serial.println("****************CURRENT CONFIGURATIONS****************\n");

  Serial.println("[INFO]Please Select any option below:");
  Serial.println("[Ex: Enter '2' to update weight calibration factor]");
  Serial.println("1. Update machine type");
  Serial.println("2. Update weight calibration factor");
  Serial.println("3. Update wrap count");
  Serial.println("4. Reset Bale Count");
  Serial.println("5. Set VIN");//21/06/25
  Serial.println("6. Reset Total Bale Weight");
  Serial.println("7. Exit");
}

void SerialCommandsHandlr(void) 
{
  bool breakLoop = false;
  unsigned char BaleWrapCount = 0;

  while (!breakLoop) 
  {
    IsDeviceInCmdMode = true;
    MultiFuncLEDStateHndlr();
    // Check if data is available to read
    if (Serial.available() > 0) 
    {
      String incomingString = Serial.readStringUntil('\n');  // Read the incoming string until a newline character

      Serial.print("[INFO]Serial Data Received:");
      Serial.println(incomingString);

      switch (serialCmdEvent) 
      {
        case CMD_PRMPT_SRL:
LABEL_CMD_PRMPT:
#if ENABLE_SRL_CMD_DBG
          Serial.println("[INFO]Please select any option:");
          Serial.println("1. Main Menu");
          Serial.println("2. Exit");
#endif
          serialCmdEvent = MAIN_MENU_OPT_SRL;
          break;

        case MAIN_MENU_OPT_SRL:
          if (incomingString == "1") 
          {
LABEL_MAIN_MENU:
#if ENABLE_SRL_CMD_DBG
            DisplayMainMenu();
#endif
            serialCmdEvent = MAIN_MENU_OPT_SEL_SRL;
          } 
          else if (incomingString == "2") 
          {
            breakLoop = true;
          } 
          else 
          {
#if ENABLE_SRL_CMD_DBG
            Serial.println("[INFO]Please enter a valid command");
#endif
            serialCmdEvent = CMD_PRMPT_SRL;
            goto LABEL_CMD_PRMPT;
          }
          break;

        case MAIN_MENU_OPT_SEL_SRL:
          if (incomingString == "1") 
          {
LABEL_MACHTYPE_MENU_SRL:
#if ENABLE_SRL_CMD_DBG
            Serial.println("[INFO]Select the machine type:");
            Serial.println("[Ex: Enter '1' to select machine type as MSB]");
            Serial.println("1. MSB");
            Serial.println("2. ASB");
            Serial.println("3. Exit");
#endif
            serialCmdEvent = MACH_TYPE_SRL;
          } 
          else if (incomingString == "2") 
          {
            cnfgJsonData.LoadCellCalibFactor = CalculateCalibrationFactor();
            SetScale(cnfgJsonData.LoadCellCalibFactor);
            WriteDataToSpiffs(EN_CALIB_FACTOR_SPIFFS, &cnfgJsonData);
            TransmitPayloadOverSerial(EN_DEV_ATTR);
           // DisplayAnalytics(BALE_INFO_ATTRIBUTES);
           if (isInConfigMode) {
           DisplayAnalytics(BALE_INFO_CONFIG_MODE);  // Refresh config screen
           } else {
           DisplayAnalytics(BALE_INFO_ATTRIBUTES);
           }

            serialCmdEvent = CMD_PRMPT_SRL;
            goto LABEL_CMD_PRMPT;
          } 
          else if (incomingString == "3") 
          {
#if ENABLE_SRL_CMD_DBG
            Serial.println("[INFO]Please enter the bale wrap count");
#endif
            serialCmdEvent = WRAP_COUNT_SRL;
          } 
          else if (incomingString == "4") // new -19/06/25
          {
            cnfgJsonData.BaleCount = 0;
            WriteDataToSpiffs(EN_BALE_COUNT_SPIFFS, &cnfgJsonData);
            Serial.println("[INFO]Bale count reset to 0!");
            DisplayAnalytics(BALECOUNT_RESET_DONE); 
            if (isInConfigMode) 
            {
            DisplayAnalytics(BALE_INFO_CONFIG_MODE);
            } 
            else 
            {
             DisplayAnalytics(BALE_INFO_ATTRIBUTES);
            }

           serialCmdEvent = CMD_PRMPT_SRL;
           goto LABEL_CMD_PRMPT;
          } 
         else if (incomingString == "5") 
         {
            Serial.println("[INFO]Enter new VIN (max 16 characters):");
            while (!Serial.available()) delay(10);
            String vinValue = Serial.readStringUntil('\n');
            vinValue.trim();
            if (vinValue.length() > 0 && vinValue.length() <= 16) 
            {
              cnfgJsonData.VIN = vinValue;
              WriteDataToSpiffs(EN_VIN_SPIFFS, &cnfgJsonData);
              Serial.println("[INFO]VIN updated and saved to SPIFFS: " + vinValue);
              if (isInConfigMode) 
              {
                DisplayAnalytics(BALE_INFO_CONFIG_MODE);
              } 
              else 
              {
                DisplayAnalytics(BALE_INFO_ATTRIBUTES);
              } 
            }
            else 
            {
              Serial.println("[ERROR]VIN length invalid. Max 16 characters allowed.");
            }
            serialCmdEvent = CMD_PRMPT_SRL;
            goto LABEL_CMD_PRMPT;
          } 
         else if (incomingString == "6")  // Reset TotalBaleWeight
         {
             cnfgJsonData.TotalBaleWeight = 0.0;
             WriteDataToSpiffs(EN_TOTAL_BALE_WEIGHT_SPIFFS, &cnfgJsonData);
             Serial.println("[INFO]Total bale weight reset to 0!");
             DisplayAnalytics(BALE_INFO_TOTAL_WEIGHT_RESET);  

              if (isInConfigMode) 
              {
                 DisplayAnalytics(BALE_INFO_CONFIG_MODE);
              } 
              else 
              {
                 DisplayAnalytics(BALE_INFO_ATTRIBUTES);
              }

          serialCmdEvent = CMD_PRMPT_SRL;
          goto LABEL_CMD_PRMPT;
         } 
         else if (incomingString == "7")  // Exit
         {
            breakLoop = true;
         } 
         else 
         {
#if ENABLE_SRL_CMD_DBG
            Serial.println("[INFO]Please enter a valid option");
#endif
            serialCmdEvent = MAIN_MENU_OPT_SRL;
            goto LABEL_MAIN_MENU;
         }
          break;

        case WRAP_COUNT_SRL:
          BaleWrapCount = incomingString.toInt();
          if (BaleWrapCount > 0) 
          {
            cnfgJsonData.ThresholdWrapCount = BaleWrapCount;
            WriteDataToSpiffs(EN_WRAP_COUNT_SPIFFS, &cnfgJsonData);
           // DisplayAnalytics(BALE_INFO_ATTRIBUTES);
          //  if (!isInConfigMode) // newly added-12/06
          //  {
          //   DisplayAnalytics(BALE_INFO_ATTRIBUTES);
          //  }
           if (isInConfigMode) {
           DisplayAnalytics(BALE_INFO_CONFIG_MODE);  // Refresh config screen
           } 
           else {
           DisplayAnalytics(BALE_INFO_ATTRIBUTES);
           }
            serialCmdEvent = CMD_PRMPT_SRL;
            goto LABEL_CMD_PRMPT;
          } 
          else 
          {
#if ENABLE_SRL_CMD_DBG
            Serial.println("[INFO]Please enter a valid non-zero positive value");
#endif
          }
          break;

        case MACH_TYPE_SRL:
          if (incomingString == "1") 
          {
#if ENABLE_SRL_CMD_DBG
            Serial.println("[INFO]MachineType updating as MSB...!");
#endif
            cnfgJsonData.MachineType = EN_MACHINE_TYPE_MSB;
            WriteDataToSpiffs(EN_MACHINE_TYPE_SPIFFS, &cnfgJsonData);
            TransmitPayloadOverSerial(EN_DEV_ATTR);
            //DisplayAnalytics(BALE_INFO_ATTRIBUTES);
             if (isInConfigMode) {
           DisplayAnalytics(BALE_INFO_CONFIG_MODE);  // Refresh config screen
           } else {
           DisplayAnalytics(BALE_INFO_ATTRIBUTES);
           }
            serialCmdEvent = CMD_PRMPT_SRL;
            goto LABEL_CMD_PRMPT;
          } 
          else if (incomingString == "2") 
          {
#if ENABLE_SRL_CMD_DBG
            Serial.println("[INFO]MachineType updating as ASB...!");
#endif
            cnfgJsonData.MachineType = EN_MACHINE_TYPE_ASB;
            WriteDataToSpiffs(EN_MACHINE_TYPE_SPIFFS, &cnfgJsonData);
            TransmitPayloadOverSerial(EN_DEV_ATTR);
            //DisplayAnalytics(BALE_INFO_ATTRIBUTES);
             if (isInConfigMode) {
           DisplayAnalytics(BALE_INFO_CONFIG_MODE);  // Refresh config screen
           } else {
           DisplayAnalytics(BALE_INFO_ATTRIBUTES);
           }
            serialCmdEvent = CMD_PRMPT_SRL;
            goto LABEL_CMD_PRMPT;
          } 
          else if (incomingString == "3") 
          {
            breakLoop = true;
          } 
          else 
          {
#if ENABLE_SRL_CMD_DBG
            Serial.println("[INFO]Please enter a valid option");
#endif
            serialCmdEvent = MAIN_MENU_OPT_SEL_SRL;
            goto LABEL_MACHTYPE_MENU_SRL;
          }

          break;

        default:
#if ENABLE_SRL_CMD_DBG
          Serial.println("[INFO]Invalid command");
#endif
          breakLoop = true;
          break;
      }

      if (breakLoop) 
      {
        IsDeviceInCmdMode = false;
        break;
      }
    }
  }
#if ENABLE_SRL_CMD_DBG
  Serial.println("[INFO]Loop Exited...!");
#endif
  MultiFuncLEDStateHndlr();
}

   

// Checksum calculation (matches Raspberry Pi's implementation)
uint8_t calculateChecksum(String data) {
    uint8_t checksum = 0;
    for (uint16_t i = 0; i < data.length(); i++) {
        checksum ^= data.charAt(i);
    }
    return checksum;
}

void HandleSBCFGCommand(String command) {
    command.trim();
    // 1. Validate basic structure
    if (!command.startsWith("$SBCFG,") || command.indexOf('*') == -1) {
        Serial.println("[ERROR] Invalid command format");
        return;
    }

    // 2. Extract checksum parts
    int starPos = command.indexOf('*');
    String message = command.substring(0, starPos); // "$SBCFG,2,50,A"
    String receivedChecksum = command.substring(starPos + 1);

    // 3. Verify checksum
    if (calculateChecksum(message) != strtol(receivedChecksum.c_str(), NULL, 16)) {
        Serial.println("[ERROR] Checksum mismatch");
        return;
    }

    // 4. Parse command parameters
    int firstComma = command.indexOf(',');
    int secondComma = command.indexOf(',', firstComma + 1);
    int thirdComma = command.indexOf(',', secondComma + 1);

    if (firstComma == -1 || secondComma == -1 || thirdComma == -1) {
        Serial.println("[ERROR] Malformed command");
        return;
    }

    int configType = command.substring(firstComma + 1, secondComma).toInt();
    String valueStr = command.substring(secondComma + 1, thirdComma);

    // 5. Process configuration
    switch (configType) {
        case 1: // Machine Type
            if (valueStr == "1") {
                cnfgJsonData.MachineType = EN_MACHINE_TYPE_MSB;
            } else if (valueStr == "0") {
                cnfgJsonData.MachineType = EN_MACHINE_TYPE_ASB;
            }
            WriteDataToSpiffs(EN_MACHINE_TYPE_SPIFFS, &cnfgJsonData);
            DisplayAnalytics(BALE_INFO_MACHINETYPE_UPDATE_FROM_CLOUD);
            TransmitPayloadOverSerial(EN_DEV_ATTR);
            break;

        case 2: // Threshold Wrap Count
            cnfgJsonData.ThresholdWrapCount = valueStr.toInt();
            WriteDataToSpiffs(EN_WRAP_COUNT_SPIFFS, &cnfgJsonData);
            DisplayAnalytics(BALE_INFO_THRESHOLDWRAPCNT_UPDATE_FROM_CLOUD);
            TransmitPayloadOverSerial(EN_DEV_ATTR);
            break;

        case 3: // Calibration Factor
            cnfgJsonData.LoadCellCalibFactor = valueStr.toFloat();
            WriteDataToSpiffs(EN_CALIB_FACTOR_SPIFFS, &cnfgJsonData);
            SetScale(cnfgJsonData.LoadCellCalibFactor);
            DisplayAnalytics(BALE_INFO_CALIBFAC_UPDATE_FROM_CLOUD);
            TransmitPayloadOverSerial(EN_DEV_ATTR); 
            break;

        case 4: // Tare Offset
            cnfgJsonData.TareOffsetVal = valueStr.toFloat();
            WriteDataToSpiffs(EN_TARE_OFFSET_SPIFFS, &cnfgJsonData);
            DisplayAnalytics( BALE_INFO_TAREOFFSET_UPDATE_FROM_CLOUD);
            TransmitPayloadOverSerial(EN_DEV_ATTR);
            break;

        case 5: // VIN
            if (valueStr.length() <= 16) {
                cnfgJsonData.VIN = valueStr;
                WriteDataToSpiffs(EN_VIN_SPIFFS, &cnfgJsonData);
            }
            DisplayAnalytics( BALE_INFO_VIN_UPDATE_FROM_CLOUD); 
            break;

        case 6: // Bale Count Reset
            //cnfgJsonData.BaleCount = 0;
            cnfgJsonData.BaleCount = valueStr.toInt();
            WriteDataToSpiffs(EN_BALE_COUNT_SPIFFS, &cnfgJsonData);
            DisplayAnalytics(BALE_INFO_BALECNT_RST_UPDATE_FROM_CLOUD); 
            TransmitPayloadOverSerial(EN_DEV_ANL);
           
            break;

        case 7: // Total Bale Weight Reset
            //cnfgJsonData.TotalBaleWeight = 0;
            cnfgJsonData.TotalBaleWeight =  valueStr.toFloat();
            WriteDataToSpiffs(EN_TOTAL_BALE_WEIGHT_SPIFFS, &cnfgJsonData);
            DisplayAnalytics(BALE_INFO_BALETOTALWGT_RST_UPDATE_FROM_CLOUD);
            TransmitPayloadOverSerial(EN_DEV_ANL);
            break;

        default:
            Serial.println("[ERROR] Unknown config type");
            return;
    }

    // 6. Update and respond
    //TransmitPayloadOverSerial(EN_DEV_ATTR);
    //DisplayAnalytics(isInConfigMode ? BALE_INFO_CONFIG_MODE : BALE_INFO_ATTRIBUTES);
    
    Serial.println("[INFO] Config updated successfully");
}



void waitForUserCalibCmd(En_SerialCmd cmd) {
  bool breakLoop = false;
  unsigned int weightInGrms = 0;
  String incomingString = "";

  while (!breakLoop) {
    MultiFuncLEDStateHndlr();
    // Check if data is available to read
    if (Serial.available() > 0) {
      incomingString = Serial.readStringUntil('\n');  // Read the incoming string until a newline character
#if ENABLE_SRL_CMD_DBG
      Serial.print("[INFO]Serial Data Received:");  // Print a confirmation message to the serial monitor
      Serial.println(incomingString);
#endif
      switch (cmd) {
        case OK_SRL:
          // Check if the received string is "ok"
          if (incomingString == "ok") {
            breakLoop = true;
          }
          break;

        case WEIGHT_SRL:
          weightInGrms = incomingString.toInt();
          if (weightInGrms > 0) {
            knownWeight = (float)weightInGrms;
            breakLoop = true;
          } else {
#if ENABLE_SRL_CMD_DBG
            Serial.println("[INFO]Please enter a valid non-zero positive value in grams");
#endif
          }
          break;

        default:
#if ENABLE_SRL_CMD_DBG
          Serial.println("[INFO]Invalid command");
#endif
          break;
      }

      if (breakLoop) {
        break;
      }
    }
  }
}

float Get_RoundOffWeight(float actualWeight_grm) {
  static float roundOffWeight_grm = 0.0;

  //Bale weight making to 0 to overcome minor fluctuations at 0 weight
  if ((actualWeight_grm < MAX_OFFSET_VALUE_AT_ZERO_WEIGHT) && (actualWeight_grm > MIN_OFFSET_VALUE_AT_ZERO_WEIGHT)) {
    actualWeight_grm = 0.00;
  }

  // if(actualWeight_grm > roundOffWeight_grm)
  // {
  //     if((actualWeight_grm - roundOffWeight_grm) > WEIGHT_ROUNDOFF_OFFSET_VALUE)
  //     {
  //         roundOffWeight_grm = actualWeight_grm;
  //     }
  // }
  // else
  // {
  //     if((roundOffWeight_grm - actualWeight_grm) > WEIGHT_ROUNDOFF_OFFSET_VALUE)
  //     {
  //         roundOffWeight_grm = actualWeight_grm;
  //     }
  // }

  // return roundOffWeight_grm;

  return actualWeight_grm;
}



void ProxSnsrEvntHndlr() 
{
  if (IgnoreProxSensEventFor30Sec != true) 
  {
    ProxEventCount++;

//#if ENABLE_DEBUG
    Serial.print("[INFO]ProxSnsr event detected. ProxEventCount:");
    Serial.println(ProxEventCount);
//#endif
    //update machine state for MSB
    if (Get_MachineType() == EN_MACHINE_TYPE_MSB) 
    {
      if (ProxEventCount == NUM_ONE) 
      {
        SetMachineState(EN_MACHINE_STATE_HR_WRAP_STARTED);
        clearLCDonProxEvent = true;
      } 
      else if (ProxEventCount == cnfgJsonData.ThresholdWrapCount) 
      {
        /********Write buzzer and led logic here********/
        BaleWrapSt = BALE_WRAP_COUNT_REACHED;
#if ENABLE_DEBUG
        Serial.print("[INFO]Baler wrap count reached the target count:");
        Serial.println(ProxEventCount);
#endif
      } 
      else 
      {
        //
      }
      //}
      if (ProxEventCount <= cnfgJsonData.ThresholdWrapCount) 
      {
        powerUp_hx711();
        ptrBalerPayload->LiveBaleWrapCount = ProxEventCount;
        ptrBalerPayload->LiveBaleWeight_grms = Get_WeightGrms(NUM_ONE);
        delay(100);
        powerDown_hx711();
        //delay(100);
        DisplayAnalytics(BALE_INFO_LIVE_WRAP_WEIGHT);  // Show live wrap + weight

#if ENABLE_DEBUG
        Serial.print("[INFO]Live wrap count : ");
        Serial.println(ProxEventCount);
        Serial.print("[INFO]Live weight : ");
        Serial.println(ptrBalerPayload->LiveBaleWeight_grms);
#endif
      }
    } 
    else if (Get_MachineType() == EN_MACHINE_TYPE_ASB) 
    {
      if (ProxEventCount == NUM_ONE) 
      {
        SetMachineState(EN_MACHINE_STATE_HR_WRAP_STARTED);
        detachInterrupt(digitalPinToInterrupt(UNLOADING_EVENT_PIN));//newly added
        Serial.println("[INFO] Unloading interrupt detached");
        clearLCDonProxEvent = true;
      } 
      else if (ProxEventCount == cnfgJsonData.ThresholdWrapCount) 
      {
       // balecnt++;
        // cnfgJsonData.BaleCount++; //new - 19/06/25
        // WriteDataToSpiffs(EN_BALE_COUNT_SPIFFS, &cnfgJsonData);    //Saving balecount to SPIFFS - 19/06/25

        detachInterrupt(digitalPinToInterrupt(PROX_SEN_EVENT_PIN));// new
        Serial.println("[INFO] Proximity interrupt detached");
        attachUnloadingInterrupt();//new
       
        /********Write buzzer and led logic here********/
        BaleWrapSt = BALE_WRAP_COUNT_REACHED;
#if ENABLE_DEBUG
        Serial.print("[INFO]Baler wrap count reached the target count:");
        Serial.println(ProxEventCount);
         Serial.print("[INFO]Total Bale Count (Saved): ");// new -19/06/25
        Serial.println(cnfgJsonData.BaleCount);
#endif
        //DetachProxSensInterrupt();
      } 
      else 
      {
        //
      }
      if (ProxEventCount <= cnfgJsonData.ThresholdWrapCount) 
      {
        ptrBalerPayload->LiveBaleWrapCount = ProxEventCount;
        ptrBalerPayload->LiveBaleWeight_grms = 0;
        DisplayAnalytics(BALE_INFO_LIVE_WRAP_WEIGHT);  // Show live wrap + weight

#if ENABLE_DEBUG
        Serial.print("[INFO]Live wrap count : ");
        Serial.println(ProxEventCount);
#endif
      }
    }
  }


  ProxSnsrEvntDtctd = true;
  if (Get_MachineType() == EN_MACHINE_TYPE_MSB) 
  {
     ResetTimerValue(EN_MACHINE_EVNT_PROXIMITY_SNSR);

     if (IsTimerStopped) 
     {
        StartTimer(EN_MACHINE_EVNT_PROXIMITY_SNSR);
        IsTimerStopped = false;
     }
  }

#if ENABLE_DEBUG
  // Serial.print("[INFO]CurrentWeightInGrms:");
  // Serial.println(Get_WeightGrms(NUM_ONE));
#endif
}

void ResetWrapCount(void) {
  waitForOnMultiFuncBtnShortPress = true;
  //To-Do: Detach Prox event interrupt?
  //To-Do: Powerdown hx711
}

void HndlBaleDataOnProxSnsrTmrExprd(void) {
  if (ProxEventCount >= cnfgJsonData.ThresholdWrapCount) 
  {
#if ENABLE_DEBUG
    Serial.println("[INFO]HndlBaleDataOnProxSnsrTmrExprd Assuming Baler Horizontal Wrap Completed!");
#endif
   // balecnt++;
    // cnfgJsonData.BaleCount++; //new - 19/06/25
    // WriteDataToSpiffs(EN_BALE_COUNT_SPIFFS, &cnfgJsonData);    //Saving balecount to SPIFFS - 19/06/25
    if(Get_MachineType() == EN_MACHINE_TYPE_MSB)
    {
      getWeightAndTrnsmtPayld = true;
    } 
     //getWeightAndTrnsmtPayld = true;   
    //Note: Updating wrap complete status manually, assuming there is no event from the machine
    SetMachineState(EN_MACHINE_STATE_HR_WRAP_COMPLETED);
    // if(Get_MachineType() == EN_MACHINE_TYPE_MSB)
    // {
    //   UpdatePayloadDataAndTrnsmt();
    //   //Turn OFF BaleWrap status LED after trnsmtng payload
    //   TurnOFFMultiFuncStatusLED();
    // }
    // if(Get_MachineType() == EN_MACHINE_TYPE_ASB)
    // {
    // //   DetachProxSensInterrupt();
    // }
  } 
  else {
    //TODO:What is the plan of action in this case???
    //What is the state of machine???
    //getWeightAndTrnsmtPayld = true;
#if ENABLE_DEBUG
    Serial.print("[INFO]Bale Wrap stopped and not reached the target count. WrapCount:");
    Serial.print(ProxEventCount);
    Serial.print(" BaleCount:");
    Serial.println(balecnt);
#endif
    SetMachineState(EN_MACHINE_STATE_HR_WRAP_STOP);
    //TODO:Should we reset??
    DisplayAnalytics(BALE_INFO_RESET_WRAP_PROMPT);
    ResetWrapCount();
    //ProxEventCount = 0;
  }
  // BaleCount++;
  // getWeightAndTrnsmtPayld = true;
}

void UpdatePayloadDataAndTrnsmt(void) 
{
   Serial.println("[DEBUG] Inside UpdatepayloadDataAndTrnsmt()");
  float CurBaleWeightGrms = 0.0;
  //powerUp_hx711();
  if(Get_MachineType() == EN_MACHINE_TYPE_MSB)
  {
    CurBaleWeightGrms = Get_WeightGrms(NUM_OF_READINGS);  //Get weight from HX711
     
  // else if (Get_MachineType() == EN_MACHINE_TYPE_ASB)
  // {
  //   CurBaleWeightGrms = Get_WeightGrms(NUM_ONE);  //Get weight from HX711
  // }

    // if(prevBaleCount != balecnt)
    // {
    //   TotalBaleWeight_grms += CurBaleWeightGrms;
    // }  
    cnfgJsonData.BaleCount++;
    WriteDataToSpiffs(EN_BALE_COUNT_SPIFFS, &cnfgJsonData);    //Saving balecount to SPIFFS - 19/06/25

    if(prevBaleCount !=cnfgJsonData.BaleCount)
    {
      //TotalBaleWeight_grms += CurBaleWeightGrms;
      cnfgJsonData.TotalBaleWeight += CurBaleWeightGrms;
      WriteDataToSpiffs(EN_TOTAL_BALE_WEIGHT_SPIFFS, &cnfgJsonData);
    }  
    
    ptrBalerPayload->CurrBaleWeight_grms = CurBaleWeightGrms;
    //ptrBalerPayload->TotBaleWeight_grms = TotalBaleWeight_grms;
    //cnfgJsonData.TotalBaleWeight = TotalBaleWeight_grms;
    //WriteDataToSpiffs(EN_TOTAL_BALE_WEIGHT_SPIFFS, &cnfgJsonData);
    ptrBalerPayload->CurrBaleWrapCount = ProxEventCount;
   // ptrBalerPayload->TotBaleCount = balecnt;
#if GPS_ENABLE
    ptrBalerPayload->latitude = GetLatitude();
    ptrBalerPayload->longitude = GetLongitude();
    ptrBalerPayload->GPSHeartBeatSts = GetGPSHeartBeatSts();
#endif

    //cnfgJsonData.BaleCount = balecnt; //new - 19/06/25
    
    TransmitPayloadOverSerial(EN_DEV_ANL);
    ProxEventCount = 0;  
    delay(100);
    //prevBaleCount = balecnt;
    prevBaleCount = cnfgJsonData.BaleCount;
    DetachProxSensInterrupt(); 
  }
  // For ASB: After sending data, reattach proximity and detach unloading
  else if (Get_MachineType() == EN_MACHINE_TYPE_ASB) 
  {
   // DisplayAnalytics(BALE_INFO_WEIGHT);

    detachInterrupt(digitalPinToInterrupt(UNLOADING_EVENT_PIN));
    Serial.println("[INFO] Unloading interrupt detached ");
    //attachProximityInterrupt();
    DetachProxSensInterrupt();  
#if ENABLE_DEBUG
    Serial.println("[INFO]ASB: After data transmission - reattached proximity, detached unloading");
#endif
  }
}



void DetachProxSensInterrupt(void)
{
  eventIgnoreStartTime = millis();
  IgnoreProxSensEventFor30Sec = true;
  detachInterrupt(digitalPinToInterrupt(PROX_SEN_EVENT_PIN));
  //ProxEventCount = 0;
#if ENABLE_DEBUG
  Serial.println("[INFO]IgnoreProxSensEvent for 30 sec Start. Detach Interrupt");
#endif
  DisplayAnalytics(BALE_INFO_PROX_EVENT_SUSPEND);
  //  for ASB machines: collect and handle 30 weight samples 
    if (Get_MachineType() == EN_MACHINE_TYPE_ASB) 
    {
      const int SAMPLE_COUNT = 30;
      float totalWeight = 0.0;
      int validSampleCount = 0;

        Serial.println("[INFO] Starting 30 weight samples (1 per second)");

        for (int i = 0; i < SAMPLE_COUNT; i++) 
           {
             float sample = Get_WeightGrms(NUM_ONE);
             // Take only readings that exceed the minimum threshold
            if (sample >= MIN_VALID_WEIGHT_GRMS)
            {
                totalWeight += sample;
                validSampleCount++;
            }
             delay(1000);  // 1 second delay
           }

        float avgWeight = 0.0;
        if (validSampleCount > 0)
        {
            avgWeight = totalWeight / validSampleCount;
        }
     // Update payload and transmit over serial 
        // if (prevBaleCount != balecnt)
        // {
        //     TotalBaleWeight_grms += avgWeight;
        // }
     cnfgJsonData.BaleCount++;
     WriteDataToSpiffs(EN_BALE_COUNT_SPIFFS, &cnfgJsonData);    //Saving balecount to SPIFFS - 19/06/25
       
    if(prevBaleCount !=cnfgJsonData.BaleCount)
    {
      //TotalBaleWeight_grms += CurBaleWeightGrms;
      cnfgJsonData.TotalBaleWeight +=  avgWeight;
      WriteDataToSpiffs(EN_TOTAL_BALE_WEIGHT_SPIFFS, &cnfgJsonData);
    }  

        ptrBalerPayload->CurrBaleWeight_grms = avgWeight;
        ptrBalerPayload->TotBaleWeight_grms = TotalBaleWeight_grms;
        ptrBalerPayload->CurrBaleWrapCount = ProxEventCount;
       // ptrBalerPayload->TotBaleCount = balecnt;
   
#if GPS_ENABLE
        ptrBalerPayload->latitude = GetLatitude();
        ptrBalerPayload->longitude = GetLongitude();
        ptrBalerPayload->GPSHeartBeatSts = GetGPSHeartBeatSts();
#endif
   // DisplayAnalytics(BALE_INFO_PROX_EVENT_REATTACH);
    //cnfgJsonData.BaleCount = balecnt; //new - 19/06/25
    // cnfgJsonData.BaleCount++;
    // WriteDataToSpiffs(EN_BALE_COUNT_SPIFFS, &cnfgJsonData);    //Saving balecount to SPIFFS - 19/06/25
    TransmitPayloadOverSerial(EN_DEV_ANL);
    ProxEventCount = 0;  
    delay(100);
   // prevBaleCount = balecnt;
    prevBaleCount =  cnfgJsonData.BaleCount;
    }
}
void IgnoreProxSensEvent(void) {

  if (IgnoreProxSensEventFor30Sec == true) {

    if (millis() - eventIgnoreStartTime >= PROX_SENSOR_EVENT_IGNORE_TIME) {
#if ENABLE_DEBUG
      Serial.println("[INFO]IgnoreProxSensEvent for 30 sec Completed. Attach Interrupt again");
#endif
      IgnoreProxSensEventFor30Sec = false;
      InterruptConfig_T MachEvntAtchIntrpts[] = {
        { PROX_SEN_EVENT_PIN, EN_MACHINE_EVNT_PROXIMITY_SNSR, FALLING }
      };
      attachInterruptFromConfig(MachEvntAtchIntrpts[0]);
      DisplayAnalytics(BALE_INFO_PROX_EVENT_REATTACH);
    }
  }
}

void WrapCountStsLEDandBzrHndlr(void) {
  if (BaleWrapSt == BALE_WRAP_COUNT_REACHED) {
    digitalWrite(MULTI_FUNC_STATUS_LED_PIN, HIGH);         // Turn ON LED
    digitalWrite(BALE_WRAP_STATUS_BZR_PIN_RELAY_1, HIGH);  // Turn ON BUZZER
    prevMillisBaleWrap = millis();                         // Record the time when LED was turned on
    BaleWrapSt = BALE_WRAP_BZR_HIGH;                       // Set the LED state to off
    ledcWrite(BUZZER_PIN, PWM_DUTYCYCLE);                  //buzzer should be on for 3 sec
    digitalWrite(INDICATOR_PIN, HIGH);

    //Making false to prevent LED off in case of ThresholdWrapCount reached
    IsLEDONDueToWrpCntExcd = true;
  }

  // Check if 3 seconds have passed
  if ((BaleWrapSt == BALE_WRAP_BZR_HIGH) && ((millis() - prevMillisBaleWrap) >= BALE_WRAP_STATUS_BZR_ON_TIME)) {
    // Turn off the Buzzer after 3 seconds
    digitalWrite(BALE_WRAP_STATUS_BZR_PIN_RELAY_1, LOW);  // Turn OFF BUZZER
    digitalWrite(INDICATOR_PIN, LOW);
    ledcWrite(BUZZER_PIN, LOW);  // Turn off the buzzer
    BaleWrapSt = BALE_WRAP_BZR_LOW;
  }

  if (ProxSnsrEvntDtctd && !IsLEDONDueToWrpCntExcd) {
    if (!MultiFunLEDCurState) {
      digitalWrite(MULTI_FUNC_STATUS_LED_PIN, HIGH);  // Turn ON LED
      MultiFunLEDCurState = true;
      prevMillisMultiFuncStsLED = millis();
    }

    // Check if the LED has been ON for 100 ms
    if ((MultiFunLEDCurState && millis() - prevMillisMultiFuncStsLED >= MULTI_FUNC_STATUS_LED_INTERVAL)) {
      MultiFunLEDCurState = false;
      digitalWrite(MULTI_FUNC_STATUS_LED_PIN, LOW);  // Turn off the LED
      ProxSnsrEvntDtctd = false;
    }
  }
}

void fetchStableWeightAndTrnsmtPayload(void) 
{
  if (getWeightAndTrnsmtPayld) //will become true only when machine type is MSB
  {
#if ENABLE_DEBUG
    Serial.println("[INFO]fetchStableWeightAndTrnsmtPayload getWeightAndTrnsmtPayld is true");
#endif
    powerUp_hx711();
    PrevMillisPwrUpHx711 = millis();
    getWeightAndTrnsmtPayld = false;
  }
  if (Get_MachineType() == EN_MACHINE_TYPE_ASB) 
  {
    if(baleUnloadingDownEvent)
    {
     #if ENABLE_DEBUG
        Serial.println("[INFO]fetchStableWeightAndTrnsmtPayload baleUnloadingDownEvent is true");
     #endif
      powerUp_hx711();
      PrevMillisPwrUpHx711 = millis();
      baleUnloadingDownEvent = false;
    }
  }
  if (IsHx711PwrUp() && ((millis() - PrevMillisPwrUpHx711) >= POWER_UP_DELAY_HX711)) {
    //detachInterrupt(digitalPinToInterrupt(PROX_SEN_EVENT_PIN));
    UpdatePayloadDataAndTrnsmt();

    //if (Get_MachineType() == EN_MACHINE_TYPE_MSB) 
    {
      //Turn OFF BaleWrap status LED after trnsmtng payload
      TurnOFFMultiFuncStatusLED();
      IsLEDONDueToWrpCntExcd = false;
    }
    powerDown_hx711();
  }
}

void TurnOFFMultiFuncStatusLED(void) {
  digitalWrite(MULTI_FUNC_STATUS_LED_PIN, LOW);  // Turn OFF LED
}

void ConfigRpiPowerRelayPins(void) {
  pinMode(RELAY_PIN_A_RPI_POWER, OUTPUT);
  pinMode(RELAY_PIN_B_RPI_POWER, OUTPUT);
}

void turnOnRelay(void) {
  digitalWrite(RELAY_PIN_A_RPI_POWER, HIGH);
  delay(2);  //2ms pulse signal
  digitalWrite(RELAY_PIN_A_RPI_POWER, LOW);
}

void turnOffRelay(void) {
  digitalWrite(RELAY_PIN_B_RPI_POWER, HIGH);
  delay(2);  //2ms pulse signal
  digitalWrite(RELAY_PIN_B_RPI_POWER, LOW);
}