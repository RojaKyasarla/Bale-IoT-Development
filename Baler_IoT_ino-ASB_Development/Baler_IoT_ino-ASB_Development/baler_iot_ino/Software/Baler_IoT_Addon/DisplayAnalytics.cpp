#include "DisplayAnalytics.h"
#ifdef ENABLE_LCD
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
// Initialize the LCD with I2C address (0x27 or 0x3F)
LiquidCrystal_I2C lcd(0x27, 20, 4);  // set the LCD address to 0x27 for a 16 chars and 2 line display
#endif                               //ENABLE_LCD

extern BalerPayload_S BalerPayload;
BalerPayload_S *ptrBalerInfoDisplay = &BalerPayload;

extern ConfigJson_T cnfgJsonData;
extern bool clearLCDonProxEvent;
//extern bool IgnoreProxSensEventFor30Sec;

String GetMachineTypeStr(En_BalerMachineType machType)
{
  String MachineType = "***";
  switch(machType)
  {
    case EN_MACHINE_TYPE_ASB:
      //Machine type is ASB
      MachineType = "ASB";
      break;

    case EN_MACHINE_TYPE_MSB:
      //Machine type is MSB
      MachineType = "MSB";
      break;

    case EN_MACHINE_TYPE_UNDEFINED:
      //Machine type undefined
      MachineType = "***";
      break;

    default:
      //Invalid machine type
      MachineType = "***";
      break;
  }
  return MachineType;
}



void InitLCDModule(void) {
  //Wire.begin(8, 9);  // Specify SDA and SCL pins if needed
  lcd.init();
  lcd.backlight();

  lcd.clear();
  
  DisplayAnalytics(BALE_INFO_DEFAULT);
  delay(2000);

  DisplayAnalytics(BALE_INFO_ATTRIBUTES);
  delay(2000);

  // DisplayAnalytics(BALE_INFO_WEIGHT);
  // delay(2000);

  // DisplayAnalytics(BALE_INFO_COUNT);
  // delay(2000);

  // DisplayAnalytics(BALE_INFO_MOISTURE);
  // delay(2000);
}


void DisplayAnalytics(En_BaleInformation baleInfo) {
  //lcd.clear();
  delay(500);

  switch (baleInfo) {
    case BALE_INFO_WEIGHT:
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("Bales Weight & Count");

      lcd.setCursor(0, 1);
      lcd.print("Current : ");
      lcd.print(String(ptrBalerInfoDisplay->CurrBaleWeight_grms / 1000.0, 2));
      lcd.setCursor(18, 1);
      lcd.print(KILOGRAMS);

      lcd.setCursor(2, 2);
      lcd.print("Total : ");
      //lcd.print(String(ptrBalerInfoDisplay->TotBaleWeight_grms / 1000.0, 2));
      lcd.print(String(cnfgJsonData.TotalBaleWeight / 1000.0, 2));
      lcd.setCursor(18, 2);
      lcd.print(KILOGRAMS);

      lcd.setCursor(2, 3);
      lcd.print("Bales : ");
     // lcd.print(String(ptrBalerInfoDisplay->TotBaleCount));
      lcd.print(String(cnfgJsonData.BaleCount));  // SPIFFS-based count
      lcd.setCursor(18, 3);
      lcd.print(" ");
      //delay(500);
      break;

    case BALE_INFO_COUNT:
      lcd.clear();
      lcd.setCursor(5, 0);
      lcd.print("Count Info");

      lcd.setCursor(0, 1);
      lcd.print("Total Bale : ");
      //lcd.print(String(ptrBalerInfoDisplay->TotBaleCount));
      lcd.print(String(cnfgJsonData.BaleCount));  // SPIFFS-based count

      lcd.setCursor(1, 2);
      lcd.print("Bale Wrap : ");
      lcd.print(String(ptrBalerInfoDisplay->CurrBaleWrapCount));

      //delay(500);
      break;

    case BALE_INFO_MOISTURE:
      lcd.clear();
      lcd.setCursor(6, 0);
      lcd.print("Moisture");

      lcd.setCursor(0, 1);
      lcd.print("Moisture % : ");
      lcd.print(String(ptrBalerInfoDisplay->MoistureLevel));

      //delay(500);
      break;

    case BALE_INFO_DEFAULT:
      lcd.clear();
      lcd.setCursor(2, 0);
      lcd.print("CORNEXT");
      lcd.setCursor(16, 0);
      lcd.print(SW_VERSION);
      lcd.setCursor(0, 1);
      lcd.print("DELTA THINGS Pvt Ltd");
      lcd.setCursor(4, 2);
      lcd.print("Silage Baler");
      lcd.setCursor(1, 3);
      //lcd.print(BALER_DEVICE_NAME);     
      lcd.print(cnfgJsonData.VIN);  
      lcd.setCursor(16, 3);
      lcd.print(GetMachineTypeStr(cnfgJsonData.MachineType));

      //delay(500);
      break;

    case BALE_INFO_ERROR:

      lcd.setCursor(6, 0);
      lcd.print("ERROR");

      //delay(500);
      break;

    case BALE_INFO_ATTRIBUTES:
      lcd.clear();
      lcd.setCursor(6, 0);
      //lcd.print(BALER_DEVICE_NAME); 
      lcd.print(cnfgJsonData.VIN); 

      lcd.setCursor(0, 1); 
      lcd.print("Machine Type : ");
      lcd.print(GetMachineTypeStr(cnfgJsonData.MachineType));

      lcd.setCursor(0, 2); 
      lcd.print("Max Wrap Cnt : ");
      lcd.print(String(cnfgJsonData.ThresholdWrapCount));

      lcd.setCursor(0, 3); 
      lcd.print("Calib Factor : ");
      lcd.print(String(cnfgJsonData.LoadCellCalibFactor));

      break;

    case BALE_INFO_LIVE_WRAP_WEIGHT:
      if(clearLCDonProxEvent)
      {
        lcd.clear();
        clearLCDonProxEvent = false;
      }
      lcd.setCursor(1, 0);
      lcd.print("Live Wrap & Weight");

      lcd.setCursor(0, 1);
      lcd.print("WrapCount : ");
      lcd.print("        ");

      lcd.setCursor(0, 2);
      lcd.print("Weight : ");
      lcd.print("         ");
      lcd.setCursor(18, 2);
      lcd.print(KILOGRAMS);

      delay(10);

      lcd.setCursor(0, 1);
      lcd.print("WrapCount : ");
      lcd.print(String(ptrBalerInfoDisplay->LiveBaleWrapCount));

      lcd.setCursor(0, 2);
      lcd.print("Weight : ");
      lcd.print(String(ptrBalerInfoDisplay->LiveBaleWeight_grms / 1000.0, 2));
      lcd.setCursor(18, 2);
      lcd.print(KILOGRAMS);

       break;

    case BALE_INFO_RESET_WRAP_PROMPT:
       lcd.clear();
       lcd.setCursor(1, 1);
       lcd.print("Reset Wrap Count?");
       lcd.setCursor(4, 2);
       lcd.print("Press Button...");
       
       break;

    case  BALE_INFO_RESET_DONE:
       lcd.clear();
       lcd.setCursor(2, 1);
       lcd.print("Wrap Reset Done");
       delay(1000);
       clearLCDonProxEvent = true;
       DisplayAnalytics(BALE_INFO_WEIGHT);
       break;

    case  BALE_INFO_TARE:
       lcd.clear();
       lcd.setCursor(2, 1);
       lcd.print("Scale Tare Done");
       delay(1000);
       clearLCDonProxEvent = true;
       DisplayAnalytics(BALE_INFO_ATTRIBUTES);
       break;

    case BALE_INFO_PROX_EVENT_SUSPEND:
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("Bales Weight & Count");

      lcd.setCursor(0, 1);
      lcd.print("Current : ");
      lcd.print(String(ptrBalerInfoDisplay->CurrBaleWeight_grms / 1000.0, 2));
      lcd.setCursor(18, 1);
      lcd.print(KILOGRAMS);

      lcd.setCursor(2, 2);
      lcd.print("Total : ");
      //lcd.print(String(ptrBalerInfoDisplay->TotBaleWeight_grms / 1000.0, 2));
      lcd.print(String(cnfgJsonData.TotalBaleWeight / 1000.0, 2));
      lcd.setCursor(18, 2);
      lcd.print(KILOGRAMS);

      lcd.setCursor(2, 3);
      lcd.print("Bales : ");
      //lcd.print(String(ptrBalerInfoDisplay->TotBaleCount));
      lcd.print(String(cnfgJsonData.BaleCount));  // SPIFFS-based count
      lcd.setCursor(18, 3);
      lcd.print("X");
      
      break;

    case BALE_INFO_PROX_EVENT_REATTACH:

      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("Bales Weight & Count");

      lcd.setCursor(0, 1);
      lcd.print("Current : ");
      lcd.print(String(ptrBalerInfoDisplay->CurrBaleWeight_grms / 1000.0, 2));
      lcd.setCursor(18, 1);
      lcd.print(KILOGRAMS);

      lcd.setCursor(2, 2);
      lcd.print("Total : ");
      //lcd.print(String(ptrBalerInfoDisplay->TotBaleWeight_grms / 1000.0, 2));
      lcd.print(String(cnfgJsonData.TotalBaleWeight / 1000.0, 2));
      lcd.setCursor(18, 2);
      lcd.print(KILOGRAMS);

      lcd.setCursor(2, 3);
      lcd.print("Bales : ");
      //lcd.print(String(ptrBalerInfoDisplay->TotBaleCount));
      lcd.print(String(cnfgJsonData.BaleCount));  // SPIFFS-based count
      lcd.setCursor(18, 3);
      lcd.print(" ");

      break; 
    
  
   case BALE_INFO_CONFIG_MODE:
   lcd.clear();
   lcd.setCursor(1, 0);
   lcd.print("Configuration Mode");

   lcd.setCursor(0, 1); 
   lcd.print("Machine Type :");
   lcd.print(GetMachineTypeStr(cnfgJsonData.MachineType));

   lcd.setCursor(0, 2); 
   lcd.print("Max Wrap Cnt :");
   lcd.print(String(cnfgJsonData.ThresholdWrapCount));

   lcd.setCursor(0, 3); 
   lcd.print("Calib Factor :");
   lcd.print(String(cnfgJsonData.LoadCellCalibFactor));

   delay(1000);
  break;

  case BALECOUNT_RESET_DONE: //new -19/06/25
  lcd.clear();
  lcd.setCursor(2, 1);
  lcd.print("BaleCount Reset");

  lcd.setCursor(2, 2);
  lcd.print("Done Successfully");
  
  delay(1000); 
  clearLCDonProxEvent = true;
 // DisplayAnalytics(BALE_INFO_WEIGHT);  
  break;

  case BALE_INFO_TOTAL_WEIGHT_RESET:
  lcd.clear();
  lcd.setCursor(2, 1);
  lcd.print("Total Weight");

  lcd.setCursor(2, 2);
  lcd.print("Reset Successfully");

  delay(1000); 
  clearLCDonProxEvent = true;
  // DisplayAnalytics(BALE_INFO_WEIGHT);  
  break;

  case BALE_INFO_CFGMODE_CLOUD:
  lcd.clear();
  lcd.setCursor(1, 1);
  lcd.print("Entered ConfigMode");
  lcd.setCursor(4, 2);
  lcd.print("via Cloud");
  delay(1000);
  clearLCDonProxEvent = true;
  break;

  case BALE_INFO_CFGMODE_UPDATE_FROM_CLOUD:
  lcd.clear();
  lcd.setCursor(1, 1);
  lcd.print("Exited Config Mode");
  lcd.setCursor(4, 2);
  lcd.print("via Cloud");
  delay(500);
  clearLCDonProxEvent = true;
  break;

  case BALE_INFO_BALECNT_RST_UPDATE_FROM_CLOUD:
  lcd.clear();
  lcd.setCursor(1, 1);
  lcd.print("Bale count reset");
  lcd.setCursor(3, 2);
  lcd.print("from cloud");
  delay(1000);
  clearLCDonProxEvent = true;
  break;

  case BALE_INFO_BALETOTALWGT_RST_UPDATE_FROM_CLOUD:
  lcd.clear();
  lcd.setCursor(1, 1);
  lcd.print("Total weight reset");
  lcd.setCursor(3, 2);
  lcd.print("from cloud");
  delay(1000);
  clearLCDonProxEvent = true;
  break;

  case BALE_INFO_VIN_UPDATE_FROM_CLOUD:
  lcd.clear();
  lcd.setCursor(1, 1);
  lcd.print("VIN updated");
  lcd.setCursor(3, 2);
  lcd.print("from cloud");
  delay(1000);
  clearLCDonProxEvent = true;
  break;

  
case BALE_INFO_CALIBFAC_UPDATE_FROM_CLOUD:
  lcd.clear();
  lcd.setCursor(1, 1);
  lcd.print("Calibfactor updated");
  lcd.setCursor(3, 2);
  lcd.print("from cloud");
  delay(1000);
  clearLCDonProxEvent = true;
  break;

case BALE_INFO_TAREOFFSET_UPDATE_FROM_CLOUD:
  lcd.clear();
  lcd.setCursor(1, 1);
  lcd.print("Tareoffset updated");
  lcd.setCursor(3, 2);
  lcd.print("from cloud");
  delay(1000);
  //clearLCDonProxEvent = true;
  break;


  case BALE_INFO_MACHINETYPE_UPDATE_FROM_CLOUD:
  lcd.clear();
  lcd.setCursor(1, 1);
  lcd.print("Machinetype updated");
  lcd.setCursor(3, 2);
  lcd.print("from cloud");
  delay(1000);
  clearLCDonProxEvent = true;
  break;


  case BALE_INFO_THRESHOLDWRAPCNT_UPDATE_FROM_CLOUD:
  lcd.clear();
  lcd.setCursor(2, 1);
  lcd.print("ThresholdWrapCnt");
  lcd.setCursor(3, 2);
  lcd.print("updated from cloud");
  delay(1000);
  clearLCDonProxEvent = true;
  break;



  }
}
