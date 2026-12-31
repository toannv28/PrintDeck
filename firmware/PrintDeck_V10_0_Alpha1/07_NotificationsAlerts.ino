// ---- Optional Telegram HTTPS, background task, no camera ----
char telegramToken[128]="",telegramChat[32]="";
String telegramCA;
bool telegramEnabled=false,telegramPhoto=true;
char telegramLast[64]="Not sent";
struct Notice {char text[360];uint16_t* pixels;uint32_t queuedAt;};
struct NoticeJob {Notice msg;char token[128],chat[32];String ca;};
bool telegramPost(NoticeJob& j,bool photo);
QueueHandle_t noticeQueue=nullptr,noticeResultQueue=nullptr;
// Roots from local OS CA trust store; optional PEM override for future chain rotation.
static const char TELEGRAM_ROOTS[]=R"PEM(
-----BEGIN CERTIFICATE-----
MIIDxTCCAq2gAwIBAgIBADANBgkqhkiG9w0BAQsFADCBgzELMAkGA1UEBhMCVVMx
EDAOBgNVBAgTB0FyaXpvbmExEzARBgNVBAcTClNjb3R0c2RhbGUxGjAYBgNVBAoT
EUdvRGFkZHkuY29tLCBJbmMuMTEwLwYDVQQDEyhHbyBEYWRkeSBSb290IENlcnRp
ZmljYXRlIEF1dGhvcml0eSAtIEcyMB4XDTA5MDkwMTAwMDAwMFoXDTM3MTIzMTIz
NTk1OVowgYMxCzAJBgNVBAYTAlVTMRAwDgYDVQQIEwdBcml6b25hMRMwEQYDVQQH
EwpTY290dHNkYWxlMRowGAYDVQQKExFHb0RhZGR5LmNvbSwgSW5jLjExMC8GA1UE
AxMoR28gRGFkZHkgUm9vdCBDZXJ0aWZpY2F0ZSBBdXRob3JpdHkgLSBHMjCCASIw
DQYJKoZIhvcNAQEBBQADggEPADCCAQoCggEBAL9xYgjx+lk09xvJGKP3gElY6SKD
E6bFIEMBO4Tx5oVJnyfq9oQbTqC023CYxzIBsQU+B07u9PpPL1kwIuerGVZr4oAH
/PMWdYA5UXvl+TW2dE6pjYIT5LY/qQOD+qK+ihVqf94Lw7YZFAXK6sOoBJQ7Rnwy
DfMAZiLIjWltNowRGLfTshxgtDj6AozO091GB94KPutdfMh8+7ArU6SSYmlRJQVh
GkSBjCypQ5Yj36w6gZoOKcUcqeldHraenjAKOc7xiID7S13MMuyFYkMlNAJWJwGR
tDtwKj9useiciAF9n9T521NtYJ2/LOdYq7hfRvzOxBsDPAnrSTFcaUaz4EcCAwEA
AaNCMEAwDwYDVR0TAQH/BAUwAwEB/zAOBgNVHQ8BAf8EBAMCAQYwHQYDVR0OBBYE
FDqahQcQZyi27/a9BUFuIMGU2g/eMA0GCSqGSIb3DQEBCwUAA4IBAQCZ21151fmX
WWcDYfF+OwYxdS2hII5PZYe096acvNjpL9DbWu7PdIxztDhC2gV7+AJ1uP2lsdeu
9tfeE8tTEH6KRtGX+rcuKxGrkLAngPnon1rpN5+r5N9ss4UXnT3ZJE95kTXWXwTr
gIOrmgIttRD02JDHBHNA7XIloKmf7J6raBKZV8aPEjoJpL1E/QYVN8Gb5DKj7Tjo
2GTzLH4U/ALqn83/B2gX2yKQOC16jdFU8WnjXzPKej17CuPKf1855eJ1usV2GDPO
LPAvTK33sefOT6jEm0pUBsV/fdUID+Ic/n4XuKxe9tQWskMJDE32p2u0mYRlynqI
4uJEvlz36hz1
-----END CERTIFICATE-----
-----BEGIN CERTIFICATE-----
MIIDjjCCAnagAwIBAgIQAzrx5qcRqaC7KGSxHQn65TANBgkqhkiG9w0BAQsFADBh
MQswCQYDVQQGEwJVUzEVMBMGA1UEChMMRGlnaUNlcnQgSW5jMRkwFwYDVQQLExB3
d3cuZGlnaWNlcnQuY29tMSAwHgYDVQQDExdEaWdpQ2VydCBHbG9iYWwgUm9vdCBH
MjAeFw0xMzA4MDExMjAwMDBaFw0zODAxMTUxMjAwMDBaMGExCzAJBgNVBAYTAlVT
MRUwEwYDVQQKEwxEaWdpQ2VydCBJbmMxGTAXBgNVBAsTEHd3dy5kaWdpY2VydC5j
b20xIDAeBgNVBAMTF0RpZ2lDZXJ0IEdsb2JhbCBSb290IEcyMIIBIjANBgkqhkiG
9w0BAQEFAAOCAQ8AMIIBCgKCAQEAuzfNNNx7a8myaJCtSnX/RrohCgiN9RlUyfuI
2/Ou8jqJkTx65qsGGmvPrC3oXgkkRLpimn7Wo6h+4FR1IAWsULecYxpsMNzaHxmx
1x7e/dfgy5SDN67sH0NO3Xss0r0upS/kqbitOtSZpLYl6ZtrAGCSYP9PIUkY92eQ
q2EGnI/yuum06ZIya7XzV+hdG82MHauVBJVJ8zUtluNJbd134/tJS7SsVQepj5Wz
tCO7TG1F8PapspUwtP1MVYwnSlcUfIKdzXOS0xZKBgyMUNGPHgm+F6HmIcr9g+UQ
vIOlCsRnKPZzFBQ9RnbDhxSJITRNrw9FDKZJobq7nMWxM4MphQIDAQABo0IwQDAP
BgNVHRMBAf8EBTADAQH/MA4GA1UdDwEB/wQEAwIBhjAdBgNVHQ4EFgQUTiJUIBiV
5uNu5g/6+rkS7QYXjzkwDQYJKoZIhvcNAQELBQADggEBAGBnKJRvDkhj6zHd6mcY
1Yl9PMWLSn/pvtsrF9+wX3N3KjITOYFnQoQj8kVnNeyIv/iPsGEMNKSuIEyExtv4
NeF22d+mQrvHRAiGfzZ0JFrabA0UWTW98kndth/Jsw1HKj2ZL7tcu7XUIOGZX1NG
Fdtom/DzMNU+MeKNhJ7jitralj41E6Vf8PlwUHBHQRFXGU7Aj64GxJUTFy8bJZ91
8rGOmaFvE7FBcf6IKshPECBV1/MUReXgRPTqh5Uykw7+U0b6LJ3/iyK5S9kJRaTe
pLiaWN0bfVKfjllDiIGknibVb63dDcY3fe0Dkhvld1927jyNxF1WW6LZZm6zNTfl
MrY=
-----END CERTIFICATE-----
-----BEGIN CERTIFICATE-----
MIIDrzCCApegAwIBAgIQCDvgVpBCRrGhdWrJWZHHSjANBgkqhkiG9w0BAQUFADBh
MQswCQYDVQQGEwJVUzEVMBMGA1UEChMMRGlnaUNlcnQgSW5jMRkwFwYDVQQLExB3
d3cuZGlnaWNlcnQuY29tMSAwHgYDVQQDExdEaWdpQ2VydCBHbG9iYWwgUm9vdCBD
QTAeFw0wNjExMTAwMDAwMDBaFw0zMTExMTAwMDAwMDBaMGExCzAJBgNVBAYTAlVT
MRUwEwYDVQQKEwxEaWdpQ2VydCBJbmMxGTAXBgNVBAsTEHd3dy5kaWdpY2VydC5j
b20xIDAeBgNVBAMTF0RpZ2lDZXJ0IEdsb2JhbCBSb290IENBMIIBIjANBgkqhkiG
9w0BAQEFAAOCAQ8AMIIBCgKCAQEA4jvhEXLeqKTTo1eqUKKPC3eQyaKl7hLOllsB
CSDMAZOnTjC3U/dDxGkAV53ijSLdhwZAAIEJzs4bg7/fzTtxRuLWZscFs3YnFo97
nh6Vfe63SKMI2tavegw5BmV/Sl0fvBf4q77uKNd0f3p4mVmFaG5cIzJLv07A6Fpt
43C/dxC//AH2hdmoRBBYMql1GNXRor5H4idq9Joz+EkIYIvUX7Q6hL+hqkpMfT7P
T19sdl6gSzeRntwi5m3OFBqOasv+zbMUZBfHWymeMr/y7vrTC0LUq7dBMtoM1O/4
gdW7jVg/tRvoSSiicNoxBN33shbyTApOB6jtSj1etX+jkMOvJwIDAQABo2MwYTAO
BgNVHQ8BAf8EBAMCAYYwDwYDVR0TAQH/BAUwAwEB/zAdBgNVHQ4EFgQUA95QNVbR
TLtm8KPiGxvDl7I90VUwHwYDVR0jBBgwFoAUA95QNVbRTLtm8KPiGxvDl7I90VUw
DQYJKoZIhvcNAQEFBQADggEBAMucN6pIExIK+t1EnE9SsPTfrgT1eXkIoyQY/Esr
hMAtudXH/vTBH1jLuG2cenTnmCmrEbXjcKChzUyImZOMkXDiqw8cvpOp/2PV5Adg
06O/nVsJ8dWO41P0jmP6P6fbtGbfYmbW0W5BjfIttep3Sp+dWOIrWcBAI+0tKIJF
PnlUkiaY4IBIqDfv8NZ5YBberOgOzW6sRBc4L0na4UU+Krk2U886UAb3LujEV0ls
YSEY1QSteDwsOoBrp+uvFRTp2InBuThs4pFsiv9kuXclVzDAGySj4dzp30d8tbQk
CAUw7C29C79Fv1C5qfPrmAESrciIxpg0X40KPMbp1ZWVbd4=
-----END CERTIFICATE-----
-----BEGIN CERTIFICATE-----
MIIFazCCA1OgAwIBAgIRAIIQz7DSQONZRGPgu2OCiwAwDQYJKoZIhvcNAQELBQAw
TzELMAkGA1UEBhMCVVMxKTAnBgNVBAoTIEludGVybmV0IFNlY3VyaXR5IFJlc2Vh
cmNoIEdyb3VwMRUwEwYDVQQDEwxJU1JHIFJvb3QgWDEwHhcNMTUwNjA0MTEwNDM4
WhcNMzUwNjA0MTEwNDM4WjBPMQswCQYDVQQGEwJVUzEpMCcGA1UEChMgSW50ZXJu
ZXQgU2VjdXJpdHkgUmVzZWFyY2ggR3JvdXAxFTATBgNVBAMTDElTUkcgUm9vdCBY
MTCCAiIwDQYJKoZIhvcNAQEBBQADggIPADCCAgoCggIBAK3oJHP0FDfzm54rVygc
h77ct984kIxuPOZXoHj3dcKi/vVqbvYATyjb3miGbESTtrFj/RQSa78f0uoxmyF+
0TM8ukj13Xnfs7j/EvEhmkvBioZxaUpmZmyPfjxwv60pIgbz5MDmgK7iS4+3mX6U
A5/TR5d8mUgjU+g4rk8Kb4Mu0UlXjIB0ttov0DiNewNwIRt18jA8+o+u3dpjq+sW
T8KOEUt+zwvo/7V3LvSye0rgTBIlDHCNAymg4VMk7BPZ7hm/ELNKjD+Jo2FR3qyH
B5T0Y3HsLuJvW5iB4YlcNHlsdu87kGJ55tukmi8mxdAQ4Q7e2RCOFvu396j3x+UC
B5iPNgiV5+I3lg02dZ77DnKxHZu8A/lJBdiB3QW0KtZB6awBdpUKD9jf1b0SHzUv
KBds0pjBqAlkd25HN7rOrFleaJ1/ctaJxQZBKT5ZPt0m9STJEadao0xAH0ahmbWn
OlFuhjuefXKnEgV4We0+UXgVCwOPjdAvBbI+e0ocS3MFEvzG6uBQE3xDk3SzynTn
jh8BCNAw1FtxNrQHusEwMFxIt4I7mKZ9YIqioymCzLq9gwQbooMDQaHWBfEbwrbw
qHyGO0aoSCqI3Haadr8faqU9GY/rOPNk3sgrDQoo//fb4hVC1CLQJ13hef4Y53CI
rU7m2Ys6xt0nUW7/vGT1M0NPAgMBAAGjQjBAMA4GA1UdDwEB/wQEAwIBBjAPBgNV
HRMBAf8EBTADAQH/MB0GA1UdDgQWBBR5tFnme7bl5AFzgAiIyBpY9umbbjANBgkq
hkiG9w0BAQsFAAOCAgEAVR9YqbyyqFDQDLHYGmkgJykIrGF1XIpu+ILlaS/V9lZL
ubhzEFnTIZd+50xx+7LSYK05qAvqFyFWhfFQDlnrzuBZ6brJFe+GnY+EgPbk6ZGQ
3BebYhtF8GaV0nxvwuo77x/Py9auJ/GpsMiu/X1+mvoiBOv/2X/qkSsisRcOj/KK
NFtY2PwByVS5uCbMiogziUwthDyC3+6WVwW6LLv3xLfHTjuCvjHIInNzktHCgKQ5
ORAzI4JMPJ+GslWYHb4phowim57iaztXOoJwTdwJx4nLCgdNbOhdjsnvzqvHu7Ur
TkXWStAmzOVyyghqpZXjFaH3pO3JLF+l+/+sKAIuvtd7u+Nxe5AW0wdeRlN8NwdC
jNPElpzVmbUq4JUagEiuTDkHzsxHpFKVK7q4+63SM1N95R1NbdWhscdCb+ZAJzVc
oyi3B43njTOQ5yOf+1CceWxG1bQVs5ZufpsMljq4Ui0/1lvh+wjChP4kqKOJ2qxq
4RgqsahDYVvTH9w7jXbyLeiNdd8XM2w9U/t7y0Ff/9yi0GE44Za4rF2LN9d11TPA
mRGunUHBcnWEvgJBQl9nJEiU0Zsnvgc/ubhPgXRR4Xq37Z0j4r7g1SgEEzwxA57d
emyPxgcYxn/eR44/KJ4EBs+lVDR3veyJm+kXQ99b21/+jh5Xos1AnX5iItreGCc=
-----END CERTIFICATE-----
-----BEGIN CERTIFICATE-----
MIIDdTCCAl2gAwIBAgILBAAAAAABFUtaw5QwDQYJKoZIhvcNAQEFBQAwVzELMAkG
A1UEBhMCQkUxGTAXBgNVBAoTEEdsb2JhbFNpZ24gbnYtc2ExEDAOBgNVBAsTB1Jv
b3QgQ0ExGzAZBgNVBAMTEkdsb2JhbFNpZ24gUm9vdCBDQTAeFw05ODA5MDExMjAw
MDBaFw0yODAxMjgxMjAwMDBaMFcxCzAJBgNVBAYTAkJFMRkwFwYDVQQKExBHbG9i
YWxTaWduIG52LXNhMRAwDgYDVQQLEwdSb290IENBMRswGQYDVQQDExJHbG9iYWxT
aWduIFJvb3QgQ0EwggEiMA0GCSqGSIb3DQEBAQUAA4IBDwAwggEKAoIBAQDaDuaZ
jc6j40+Kfvvxi4Mla+pIH/EqsLmVEQS98GPR4mdmzxzdzxtIK+6NiY6arymAZavp
xy0Sy6scTHAHoT0KMM0VjU/43dSMUBUc71DuxC73/OlS8pF94G3VNTCOXkNz8kHp
1Wrjsok6Vjk4bwY8iGlbKk3Fp1S4bInMm/k8yuX9ifUSPJJ4ltbcdG6TRGHRjcdG
snUOhugZitVtbNV4FpWi6cgKOOvyJBNPc1STE4U6G7weNLWLBYy5d4ux2x8gkasJ
U26Qzns3dLlwR5EiUWMWea6xrkEmCMgZK9FGqkjWZCrXgzT/LCrBbBlDSgeF59N8
9iFo7+ryUp9/k5DPAgMBAAGjQjBAMA4GA1UdDwEB/wQEAwIBBjAPBgNVHRMBAf8E
BTADAQH/MB0GA1UdDgQWBBRge2YaRQ2XyolQL30EzTSo//z9SzANBgkqhkiG9w0B
AQUFAAOCAQEA1nPnfE920I2/7LqivjTFKDK1fPxsnCwrvQmeU79rXqoRSLblCKOz
yj1hTdNGCbM+w6DjY1Ub8rrvrTnhQ7k4o+YviiY776BQVvnGCv04zcQLcFGUl5gE
38NflNUVyRRBnMRddWQVDf9VMOyGj/8N7yy5Y0b2qvzfvGn9LhJIZJrglfCm7ymP
AbEVtQwdpf5pLGkkeB6zpxxxYu7KyJesF12KwvhHhm4qxFYxldBniYUr+WymXUad
DKqC5JlR3XC321Y9YeRq4VzW9v493kHMB65jUr9TU/Qr6cf9tveCX4XSQRjbgbME
HMUfpIBvFSDJ3gyICh3WZlXi/EjJKSZp4A==
-----END CERTIFICATE-----
)PEM";
void loadConnectedSettings(){
  Preferences p;if(!p.begin(NVS_NAMESPACE,true))return;
  p.getString("printer_name","Bambu Lab A1").toCharArray(printerName,sizeof(printerName));
  p.getString("tg_token","").toCharArray(telegramToken,sizeof(telegramToken));
  p.getString("tg_chat","").toCharArray(telegramChat,sizeof(telegramChat));
  telegramEnabled=p.getBool("tg_enabled",false);telegramPhoto=p.getBool("tg_photo",true);telegramCA=p.getString("tg_ca","");p.end();
  if(!printerName[0])strcpy(printerName,"Bambu Lab A1");
}
bool enqueueNotice(Notice& n,bool routine);
bool enqueueNotice(Notice& n,bool routine){
  if(!noticeQueue||(routine&&uxQueueMessagesWaiting(noticeQueue)>=2)||xQueueSend(noticeQueue,&n,0)!=pdTRUE){
    free(n.pixels);noticeDropped++;strcpy(telegramLast,"Queue full; event dropped");return false;
  }
  noticeQueued++;return true;
}
bool queueNotice(const char* event,bool photo){
  if(demo80)return false;
  if(safeMode75){noticeDropped++;return false;}
  if(!telegramEnabled||!telegramToken[0]||!telegramChat[0])return false;
  bool routine=!strcmp(event,"Print started")||!strcmp(event,"Printer returned to idle")||
    !strncmp(event,"Progress reached ",17)||!strcmp(event,"Printer reconnected")||!strcmp(event,"Print resumed");
  if(routine&&quietEnabled&&clockReady()&&quietStart!=quietEnd){
    time_t t=time(nullptr);struct tm local{};
    if(localtime_r(&t,&local)){
      int hr=local.tm_hour;
      bool quiet=quietStart<quietEnd?(hr>=quietStart&&hr<quietEnd):(hr>=quietStart||hr<quietEnd);
      if(quiet){noticeMuted++;return false;}
    }
  }
  if(!noticeQueue)noticeQueue=xQueueCreate(3,sizeof(Notice));
  if(!noticeQueue){noticeDropped++;return false;}
  Notice n{};n.queuedAt=millis();
  if(recordedOutcomeThisLoop&&stats.count&&(!strcmp(event,"Print completed")||!strcmp(event,"Print failed")||!strcmp(event,"Print stopped"))){
    const PrintRecord& rec=stats.history[(stats.head+PRINT_HISTORY_MAX-1)%PRINT_HISTORY_MAX];
    snprintf(n.text,sizeof(n.text),"%s\n%s\nJob: %.64s\nObserved running: %luh %02lum\nResult: %s",printerName,event,rec.name,(unsigned long)(rec.seconds/3600),(unsigned long)(rec.seconds/60%60),outcomeName(rec.outcome));
  }else snprintf(n.text,sizeof(n.text),"%s\n%s\nJob: %.150s\nProgress: %s\nRemaining: %s",
    printerName,event,printerOnline() ? printer.filename.c_str():"--",printerOnline()&&printer.progress>=0?(String(printer.progress)+"%").c_str():"--",printerOnline()?formatTime(printer.remaining).c_str():"--");
  if(photo&&!safeMode75&&!perf75.textOnly&&telegramPhoto&&previewPixels&&psramFound()&&uxQueueMessagesWaiting(noticeQueue)==0&&!telegramBusy){
    n.pixels=(uint16_t*)heap_caps_malloc(PreviewCodec::W*PreviewCodec::H*2,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
    if(n.pixels)memcpy(n.pixels,previewPixels,PreviewCodec::W*PreviewCodec::H*2);
  }
  return enqueueNotice(n,routine);
}
void queueAutomationNotice(const char* event){
  if(demo80)return;
  if(safeMode75){noticeDropped++;return;}
  if(!telegramEnabled||!telegramToken[0]||!telegramChat[0])return;
  if(!noticeQueue)noticeQueue=xQueueCreate(3,sizeof(Notice));
  if(!noticeQueue){noticeDropped++;return;}
  Notice n{};n.queuedAt=millis();
  snprintf(n.text,sizeof(n.text),"%s\n%s\nRoom %.1f C / %.1f%% RH",printerName,event,roomTemp,roomHumidity);
  enqueueNotice(n,false);
}
void serviceEnvironmentAlert(){
  if(!envEnabled||!sensorValid){envAlarm=0;envCandidate=0;envCandidateAt=envLastNotice86=millis();return;}
  int next=0;
  if(roomTemp<envTMin||(envAlarm&1&&roomTemp<envTMin+1))next|=1;
  if(roomTemp>envTMax||(envAlarm&2&&roomTemp>envTMax-1))next|=2;
  if(roomHumidity<envHMin||(envAlarm&4&&roomHumidity<envHMin+2))next|=4;
  if(roomHumidity>envHMax||(envAlarm&8&&roomHumidity>envHMax-2))next|=8;
  if(next!=envCandidate){envCandidate=next;envCandidateAt=millis();return;}
  uint32_t now=millis();
  if(next==envAlarm){
    if(next&&auto86.envRepeatMin&&now-envLastNotice86>=(uint32_t)auto86.envRepeatMin*60000UL&&
       wifiReady85()&&clockReady()&&telegramEnabled&&telegramToken[0]&&telegramChat[0]){
      envLastNotice86=now;++envReminders86;queueAutomationNotice("Room environment still outside configured range");
    }
    return;
  }
  if(now-envCandidateAt<(uint32_t)auto86.envHoldSec*1000UL)return;
  envAlarm=next;envLastNotice86=now;uiDirty=true;
  char detail[40];snprintf(detail,sizeof(detail),"%.1f C / %.1f%% RH",roomTemp,roomHumidity);
  recordEvent(next?EV_ROOM_WARN:EV_ROOM_OK,detail,-1);
  if(next)queueAutomationNotice("Room environment outside configured range");
  else queueAutomationNotice("Room environment back in range");
}
void writeBE(uint8_t* p,uint32_t n){p[0]=n>>24;p[1]=n>>16;p[2]=n>>8;p[3]=n;}
uint8_t* pngChunk(uint8_t* p,const char* tag,const uint8_t* data,size_t n){
  writeBE(p,n);memcpy(p+4,tag,4);if(n&&data!=p+8)memcpy(p+8,data,n);
  writeBE(p+8+n,PreviewCodec::crc(p+4,n+4));return p+12+n;
}
// Build small RGB PNG using stored DEFLATE blocks, directly into multipart buffer.
constexpr int TG_W=160,TG_H=116;
constexpr size_t TG_RAW=(TG_W*3+1)*TG_H,TG_Z=TG_RAW+11,TG_PNG=8+25+12+TG_Z+12;
size_t encodeNoticePng(uint8_t* out,const uint16_t* pix){
  const uint8_t sig[]={137,80,78,71,13,10,26,10};memcpy(out,sig,8);
  uint8_t ih[13]={};writeBE(ih,TG_W);writeBE(ih+4,TG_H);ih[8]=8;ih[9]=2;
  uint8_t* p=pngChunk(out+8,"IHDR",ih,13);
  uint8_t* z=p+8;*z++=0x78;*z++=0x01;*z++=1;
  uint16_t len=TG_RAW;*z++=len&255;*z++=len>>8;uint16_t inv=~len;*z++=inv&255;*z++=inv>>8;
  uint32_t a=1,b=0;auto emit=[&](uint8_t v){*z++=v;a=(a+v)%65521;b=(b+a)%65521;};
  for(int y=0;y<TG_H;y++){emit(0);for(int x=0;x<TG_W;x++){
    uint16_t c=pix[(y*PreviewCodec::H/TG_H)*PreviewCodec::W+x*PreviewCodec::W/TG_W];
    emit(((c>>11)&31)*255/31);emit(((c>>5)&63)*255/63);emit((c&31)*255/31);
  }}
  writeBE(z,(b<<16)|a);p=pngChunk(p,"IDAT",p+8,TG_Z);p=pngChunk(p,"IEND",nullptr,0);return p-out;
}
bool telegramPost(NoticeJob& j,bool photo){
  WiFiClientSecure client;client.setCACert(j.ca.length()?j.ca.c_str():TELEGRAM_ROOTS);client.setHandshakeTimeout(8);
  HTTPClient http;http.useHTTP10(true);http.setConnectTimeout(6000);http.setTimeout(8000);
  String url=String("https://api.telegram.org/bot")+j.token+(photo?"/sendPhoto":"/sendMessage");
  if(!http.begin(client,url))return false;
  int status=-1;
  if(photo){
    const char* boundary="BambuMon64Boundary8c1";
    String prefix=String("--")+boundary+"\r\nContent-Disposition: form-data; name=\"chat_id\"\r\n\r\n"+j.chat+
      "\r\n--"+boundary+"\r\nContent-Disposition: form-data; name=\"caption\"\r\n\r\n"+j.msg.text+
      "\n(3MF model thumbnail, not live camera)\r\n--"+boundary+"\r\nContent-Disposition: form-data; name=\"photo\"; filename=\"model.png\"\r\nContent-Type: image/png\r\n\r\n";
    String suffix=String("\r\n--")+boundary+"--\r\n";
    size_t total=prefix.length()+TG_PNG+suffix.length();
    uint8_t* body=(uint8_t*)heap_caps_malloc(total,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
    if(body){memcpy(body,prefix.c_str(),prefix.length());size_t n=encodeNoticePng(body+prefix.length(),j.msg.pixels);
      if(n==TG_PNG){memcpy(body+prefix.length()+n,suffix.c_str(),suffix.length());
        http.addHeader("Content-Type",String("multipart/form-data; boundary=")+boundary);
        status=http.POST(body,total);}
      free(body);}
  }else{
    JsonDocument doc;doc["chat_id"]=j.chat;doc["text"]=j.msg.text;String body;serializeJson(doc,body);
    http.addHeader("Content-Type","application/json");status=http.POST(body);
  }
  // Telegram uses HTTP 200 for successful API calls; validate JSON ok also.
  bool ok=false;if(status==200){JsonDocument f;f["ok"]=true;JsonDocument doc;
    if(!deserializeJson(doc,http.getStream(),DeserializationOption::Filter(f)))ok=doc["ok"]|false;}
  http.end();client.stop();return ok;
}
void telegramTask(void* arg){
  NoticeJob* job=(NoticeJob*)arg;bool ok=false;int result=0;
  if(job->msg.pixels){ok=telegramPost(*job,true);if(ok)result=2;}
  if(!ok){ok=telegramPost(*job,false);if(ok)result=1;}
  free(job->msg.pixels);memset(job->token,0,sizeof(job->token));delete job;
  xQueueSend(noticeResultQueue,&result,0);vTaskDelete(nullptr);
}
void serviceTelegram(){
  int result;
  if(noticeResultQueue&&xQueueReceive(noticeResultQueue,&result,0)==pdTRUE){
    telegramBusy=false;if(result)noticeSent++;else noticeFailed++;strcpy(telegramLast,result==2?"Sent thumbnail":result==1?"Sent text":"Failed: check network / CA / bot");
    Serial.println(telegramLast);
  }
  if(!noticeQueue||safeMode75||otaPending75||fleetBusy75||telegramBusy||previewBusy||otaArmed()||otaWriting||pendingAction!=NO_ACTION||WiFi.status()!=WL_CONNECTED||!clockReady())return;
  if(!telegramEnabled){Notice old;while(xQueueReceive(noticeQueue,&old,0)==pdTRUE){free(old.pixels);noticeDropped++;}return;}
  if(ESP.getFreeHeap()<65000)return; // conserve internal memory for MQTT
  if(!noticeResultQueue)noticeResultQueue=xQueueCreate(1,sizeof(int));
  if(!noticeResultQueue||uxQueueMessagesWaiting(noticeQueue)==0)return;
  NoticeJob* j=new(std::nothrow) NoticeJob();if(!j)return;
  if(xQueueReceive(noticeQueue,&j->msg,0)!=pdTRUE){delete j;return;}
  if(millis()-j->msg.queuedAt>300000UL){free(j->msg.pixels);delete j;noticeDropped++;strcpy(telegramLast,"Expired event dropped");return;}
  if(perf75.textOnly&&j->msg.pixels){free(j->msg.pixels);j->msg.pixels=nullptr;}
  strcpy(j->token,telegramToken);strcpy(j->chat,telegramChat);j->ca=telegramCA;
  telegramBusy=true;
  if(xTaskCreate(telegramTask,"telegram",12288,j,1,nullptr)!=pdPASS){telegramBusy=false;free(j->msg.pixels);delete j;noticeDropped++;strcpy(telegramLast,"Worker allocation failed");}
}

struct MilestoneTracker {uint32_t job;uint8_t highest;bool initialized,continuous,running;};
MilestoneTracker milestones{};
uint8_t milestoneBucket(int progress){return progress>=90?4:progress>=75?3:progress>=50?2:progress>=25?1:0;}
int observeMilestone(MilestoneTracker& m,uint32_t job,bool live,bool active,bool running,int progress);
int observeMilestone(MilestoneTracker& m,uint32_t job,bool live,bool active,bool running,int progress){
  static const uint8_t thresholds[]={0,25,50,75,90};
  if(!live){m.continuous=false;return 0;}
  if(!active){m=MilestoneTracker{};return 0;}
  if(progress<0||progress>100||!job){m.continuous=false;return 0;}
  uint8_t bucket=milestoneBucket(progress);
  if(!m.initialized||m.job!=job){m={job,bucket,true,true,running};return 0;}
  bool crossing=m.continuous&&m.running&&running&&bucket>m.highest;
  m.highest=max(m.highest,bucket);m.continuous=true;m.running=running;
  return crossing?thresholds[bucket]:0;
}
uint32_t liveJobHash(){
  // No raw job identifier is stored in the event journal.
  if(!previewTask.length()&&(!printer.filename.length()||printer.filename=="--"))return 0;
  const String& id=previewTask.length()?previewTask:printer.filename;
  uint32_t h=2166136261u;for(size_t i=0;i<id.length();i++)h=(h^(uint8_t)id[i])*16777619u;return h?h:1;
}
void serviceExtraNotices(){
  static bool wasLive=false,everLive=false;static String previous;
  bool live=printerOnline()&&stateSeen;
  if(live&&!wasLive&&everLive&&tgRecovery)queueNotice("Printer reconnected",false);
  if(live&&wasLive&&previous=="PAUSE"&&printer.state=="RUNNING"&&tgResume)queueNotice("Print resumed",false);
  int reached=observeMilestone(milestones,live?liveJobHash():0,live,live&&isPreviewJob(printer.state),live&&printer.state=="RUNNING",printer.progress);
  if(reached){
    char msg[32];snprintf(msg,sizeof(msg),"Progress reached %d%%",reached);
    recordEvent(EV_MILESTONE,msg,printer.progress);
    if(tgMilestones)queueNotice(msg,false);
  }
  if(live){everLive=true;previous=printer.state;}wasLive=live;
}
void dismissAlert(){
  manualSaver=false;alertKind=ALERT_NONE;screenPage=PAGE_PRINTER;printerEditing=false;settingsEditing=false;
  saverActive=false;slideDirection=0;touchUi();uiDirty=true;
}
bool terminalAlert861(AlertKind kind){return kind==ALERT_FAIL||kind==ALERT_STOP;}
String printErrorCode861(uint32_t code){
  char text[12];snprintf(text,sizeof(text),"%04lX-%04lX",(unsigned long)(code>>16),(unsigned long)(code&0xffff));
  return String(text);
}
void captureAlert861(bool newIncident){
  if(newIncident){
    alertDetail861=AlertDetail861{};
    alertDetail861.progress=printer.progress;
    printer.filename.toCharArray(alertDetail861.job,sizeof(alertDetail861.job));
  }
  // Preserve the most recently reported nonzero codes even if the printer clears
  // them following a terminal state. Ordinary HMS still auto-dismisses on clear.
  if(printer.printError||printer.hmsTotal){
    if(printer.printError)alertDetail861.printError=printer.printError;
    if(printer.hmsTotal){
      alertDetail861.count=min((uint8_t)2,printer.hmsCount);
      alertDetail861.total=printer.hmsTotal;
      for(uint8_t i=0;i<alertDetail861.count;i++)alertDetail861.hms[i]=printer.hms[i];
    }
  }
  uiDirty=true;
}
void serviceAlert(){
  bool online=printerOnline();
  AlertKind next=ALERT_NONE;
  uint32_t signature=hmsSignature();
  bool newWarning=online&&signature&&signature!=seenHms;
  bool stateChanged=online&&stateSeen&&(!alertInitialized||printer.state!=previousPrinterState);
  bool terminalState=online&&stateSeen&&(printer.state=="FAILED"||printer.state=="STOPPED");
  bool stoppedIdle=online&&stateSeen&&printer.state=="IDLE"&&recordedOutcomeThisLoop&&stats.count&&
    stats.history[(stats.head+PRINT_HISTORY_MAX-1)%PRINT_HISTORY_MAX].outcome==3;
  bool active=online&&stateSeen&&(isPreviewJob(printer.state)||printer.state=="PREPARING");
  bool previousActive=isPreviewJob(previousPrinterState)||previousPrinterState=="PREPARING";
  if(alertInitialized&&wasOnline&&!online){next=ALERT_OFFLINE;queueNotice("Printer offline",false);}
  if(online&&stateSeen){
    if(stateChanged||stoppedIdle){
      if(terminalState||stoppedIdle){
        next=printer.state=="FAILED"?ALERT_FAIL:ALERT_STOP;
        // An initial snapshot may be a previous job: show it but do not re-send a historical result.
        if(alertInitialized)queueNotice(next==ALERT_FAIL?"Print failed":"Print stopped",true);
      }else if(alertInitialized){
        if(printer.state=="FINISH"){next=ALERT_FINISH;summaryAlertSeq=recordedOutcomeThisLoop?jobSequence():0;queueNotice("Print completed",true);}
        else if(printer.state=="PAUSE"){queueNotice("Print paused",false);}
        else if(printer.state=="IDLE"&&previousActive)queueNotice("Printer returned to idle",false);
        else if(active&&!previousActive){
          queueNotice("Print started",false);
          if(perf75.autoIdle)touchUi();
          if(screenPage<PAGE_SETTINGS&&!printerEditing&&!revealCode&&!saverActive&&alertKind==ALERT_NONE){
            screenPage=PAGE_PRINTER;slideDirection=0;lastCycle=millis();uiDirty=true;
          }
        }
      }
      // A terminal result stays on screen until acknowledged, or a new print begins.
      if(terminalAlert861(alertKind)&&active&&!previousActive)dismissAlert();
    }
    previousPrinterState=printer.state;alertInitialized=true;
    if(alertKind==ALERT_OFFLINE)dismissAlert();
  }
  wasOnline=online;
  if(online)seenHms=signature;
  if(alertKind==ALERT_HMS&&online&&!signature)dismissAlert();
  if(newWarning){
    if(terminalAlert861(next)){
      // A terminal update wins over a simultaneous generic warning; codes are captured below.
    }else if(terminalState){
      // The same failed/stopped job can report its error codes in a later MQTT delta.
      AlertKind terminal=printer.state=="FAILED"?ALERT_FAIL:ALERT_STOP;
      if(alertKind==terminal){captureAlert861(false);}
      else next=terminal;
      queueNotice("Printer warning - check printer",true);
    }else if(terminalAlert861(alertKind)&&online&&stateSeen&&printer.state=="IDLE"){
      captureAlert861(false);queueNotice("Printer warning - check printer",true);
    }else{
      next=ALERT_HMS;queueNotice("Printer warning - check printer",true);
    }
  }
  if(next!=ALERT_NONE){
    if(terminalAlert861(alertKind)&&next==ALERT_OFFLINE)return;
    if(alertKind==ALERT_HMS&&next!=ALERT_HMS&&!terminalAlert861(next)&&(!online||signature))return;
    if(next==ALERT_HMS||terminalAlert861(next))captureAlert861(true);
    alertKind=next;alertStarted=millis();slideDirection=0;manualSaver=false;saverActive=false;revealCode=false;touchUi();uiDirty=true;
  }
  if(alertKind!=ALERT_NONE&&alertKind!=ALERT_HMS&&!terminalAlert861(alertKind)&&
     millis()-alertStarted>=(alertKind==ALERT_FINISH?20000UL:10000UL))dismissAlert();
}

