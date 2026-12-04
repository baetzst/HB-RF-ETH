# HB-RF-ETH Firmware

> **Hinweis zur Herkunft:** Dieses Repository ist ein inoffizieller Fork. Die Firmware wurde ursprünglich von **Alexander Reinert** entwickelt ([alexreinert/HB-RF-ETH](https://github.com/alexreinert/HB-RF-ETH)). Dieser Fork basiert auf dem Fork von **irqnet** ([irqnet/HB-RF-ETH](https://github.com/irqnet/HB-RF-ETH)), der die REST-API und die MQTT-Anbindung ergänzt hat. Die Urheberschaft am ursprünglichen Projekt liegt vollständig bei Alexander Reinert, die Erweiterungen von irqnet stammen von irqnet. Dieser Fork steht in keiner Verbindung zu den genannten Autoren und wird von ihnen weder unterstützt noch empfohlen.
> 
> **Zweck dieses Forks:** Diagnose und Stabilität. Er ergänzt die Firmware von irqnet um Laufzeit und Neustartgrund, einen Neustart-Button in der WebUI, einen Fix für einen Absturz im mDNS-Task sowie zusätzliche LED-Einstellungen (siehe [Änderungen gegenüber dem Fork von irqnet](#änderungen-gegenüber-dem-fork-von-irqnet)).
> 

### Unterstützung des ursprünglichen Autors [<img src="https://ko-fi.com/img/githubbutton_sm.svg" height="20" alt="Support me on Ko-fi">](https://ko-fi.com/alexreinert) [<img src="https://img.shields.io/badge/donate-PayPal-green.svg" height="20" alt="Donate via Paypal">](https://www.paypal.com/donate/?cmd=_s-xclick&hosted_button_id=4PW43VJ2DZ7R2)
Die folgenden Spendenlinks gehören zum ursprünglichen Autor Alexander Reinert, nicht zu diesem Fork. Wer das Projekt unterstützen möchte, unterstützt damit seine Arbeit. Alexander Reinert schreibt dazu: Meine (Alexander Reinert) Entwicklungen im Homematic Umfeld sind sehr kostenintensiv, z.B. werden viele verschiedene Testgeräte oder auch diverse Prototypen von Platinen benötigt. Allerdings erhält meine Projekt keine Unterstützung durch kommerzielle Anbieter. Ich freue mich daher durch eine Unterstützung mit einer Spende via [Ko-fi](https://ko-fi.com/alexreinert), [PayPal](https://www.paypal.com/donate/?cmd=_s-xclick&hosted_button_id=4PW43VJ2DZ7R2) oder durch eine Aufmerksamkeit auf meinem [Amazon Wunschzettel](https://www.amazon.de/gp/registry/wishlist/3NNUQIQO20AAP/ref=nav_wishlist_lists_1).

### Worum es geht
Dieses Repository enhält die Firmware für die HB-RF-ETH Platine, welches es ermöglicht, ein Homematic Funkmodul HM-MOD-RPI-PCB oder RPI-RF-MOD per Netzwerk an eine debmatic oder piVCCU3 Installation anzubinden.

Hierbei gilt, dass bei einer debmatic oder piVCCU3 Installation immer nur ein Funkmodul angebunden werden kann, egal ob die Anbindung direkt per GPIO Leiste, USB mittels HB-RF-USB(-2) Platine oder per HB-RF-ETH Platine erfolgt.

### Was kann die Firmware
* Bereitstellung des Funkmoduls RPI-RF-MOD oder HM-MOD-RPI-PCB per UDP als raw-uart Gerät inkl. Ansteuerung der LEDs des RPI-RF-MODs
* (S)NTP Server für die Verteilung der Zeit im lokalen Netzwerk
* Unterstützung der RTC des RPI-RF-MODs oder eines [DS3231 Aufsteckmoduls](https://www.amazon.de/ANGEEK-DS3231-Precision-Arduino-Raspberry/dp/B07WJSQ6M2)
* Verschiedene mögliche Zeitquellen
  * (S)NTP Client
  * DCF77 Empfänger (aka Funkuhr) mittels [optionalem Moduls](https://de.elv.com/elv-gehaeuse-fuer-externe-dcf-antenne-dcf-et1-komplettbausatz-ohne-dcf-modul-142883):
    * Konnektor J5
    * Pin 1: VCC
    * Pin 2: DCF Signal
    * Pin 3: Gnd
  * GPS Empfänger mittels [optionalem Moduls](https://www.amazon.de/AZDelivery-NEO-6M-GPS-baugleich-u-blox/dp/B01N38EMBF):
    * Konnektor J5
    * Pin 1: VCC
    * Pin 2: TX
    * Pin 3: Gnd
* MDNS Server um Platine im Netzwerk bekannt zu machen (mit Fix für einen Absturz, siehe unten)
* Netzwerkeinsellungen per DHCP oder statisch konfigurierbar
* WebUI zur Konfiguration
  * Intialpasswort: admin
* Firmware Update per Webinterface
* Erkennung des Funkmoduls und Ausgabe von Typ, Seriennummer, Funkadresse und SGTIN in der WebUI
* Anzeige von Laufzeit (Tage, Stunden, Minuten, Sekunden) und Neustartgrund in der WebUI
* Neustart der Platine über die WebUI
* Einstellbare LED Helligkeit, Power LED abschaltbar
* Regelmäßige Prüfung auf Firmwareupdates
* Werksreset per Taster
* REST-API zum Auslesen des System- und Funkmodulstatus (siehe unten)
* MQTT Anbindung inkl. optionaler Home Assistant Discovery (siehe unten)

### REST-API
Der Status kann ohne Anmeldung per `GET http://<hb-rf-eth>/api/v1/status` als JSON abgerufen werden:

```json
{
  "device": {
    "serial": "8CAAB5AA186B",
    "hostname": "HB-RF-ETH-AA186B",
    "boardType": "REV 1.10 PUB",
    "firmwareVersion": "1.3.2",
    "latestFirmwareVersion": "1.3.2",
    "uptime": 86400,
    "resetReason": "poweron",
    "bootCount": 12,
    "cpuUsage": 1.95,
    "memoryUsage": 41.71,
    "ipAddress": "192.168.20.10"
  },
  "ccu": {
    "connected": true,
    "address": "192.168.20.2"
  },
  "radioModule": {
    "detected": true,
    "type": "HM-MOD-RPI-PCB",
    "serial": "OEQ0607369",
    "bidCosRadioMAC": "0x59D9A9",
    "hmIPRadioMAC": "0xBE8379",
    "sgtin": "3014F711A061A7D70992AC89",
    "firmwareVersion": "1.4.1"
  }
}
```

* `uptime` in Sekunden, `cpuUsage` und `memoryUsage` in Prozent
* `resetReason` ist der Grund des letzten Neustarts: `poweron`, `brownout` (Spannungseinbruch), `panic` (Absturz der Firmware), `int_wdt`, `task_wdt`, `wdt` (Watchdog), `software` (Neustart durch die Firmware), `webui` (Neustart über die WebUI), `external` (Reset-Pin)
* `bootCount` zählt die Neustarts seit der ersten Installation dieser Firmware
* `ccu.connected` ist `true`, solange eine CCU (debmatic / piVCCU3) per raw-uart verbunden ist, `ccu.address` ist dann ihre IP Adresse

### MQTT
MQTT wird in der WebUI unter Einstellungen aktiviert (Broker, Port, optional Benutzer/Passwort, Topic Präfix, Sendeintervall, Home Assistant Discovery). Änderungen werden nach einem Neustart aktiv.

| Topic | Inhalt |
| --- | --- |
| `<präfix>/status` | `online` bzw. `offline` (retained, `offline` als Last Will) |
| `<präfix>/state` | JSON, identisch zu `/api/v1/status` (retained) |

Der Präfix ist standardmäßig `hb-rf-eth/<Seriennummer>`. Der Status wird im eingestellten Intervall (Standard 60 Sekunden) und zusätzlich sofort bei einer Verbindung oder Trennung der CCU gesendet.

Ist die Home Assistant Discovery aktiv, werden unter `homeassistant/...` Konfigurationen gesendet, sodass Home Assistant das HB-RF-ETH automatisch als Gerät mit Sensoren (u.a. CCU verbunden, Funkmodultyp, Seriennummer, Funkadressen, SGTIN, CPU/Speicher, Uptime, Neustartgrund, Neustart-Zähler) anlegt.

### Änderungen gegenüber dem Fork von irqnet
Dieser Fork enthält folgende Änderungen am Stand von irqnet (Basis: Version 1.3.1):

* **Laufzeit, Neustartgrund und Neustart-Zähler:** Laufzeit (in Tagen, Stunden, Minuten und Sekunden) und Neustartgrund werden in der WebUI (Systeminformationen) angezeigt. Zusätzlich gibt es sie in der REST-API (`device.uptime`, `device.resetReason`, `device.bootCount`), im MQTT-Status und als Home Assistant Entitäten (`reset_reason`, `boot_count`); der Neustart-Zähler wird nicht in der WebUI angezeigt. Der Neustartgrund wird zusätzlich im seriellen Log ausgegeben.
* **Neustart-Button in der WebUI** und `POST /reboot.json` (siehe unten).
* **Fix für Abstürze im mDNS-Task:** Die in ESP-IDF 4.3.2 enthaltene mDNS-Komponente greift in `_mdns_remove_scheduled_answer` auf einen NULL-Zeiger zu (Neustartgrund `panic`), wenn andere Geräte im Netzwerk bestimmte mDNS-Pakete senden. Dieser Fork ergänzt beim Bauen eine NULL-Prüfung in der `mdns.c` des PlatformIO-Pakets `framework-espidf` (Skript `patch_mdns.py`, eingebunden über `extra_scripts` in `platformio.ini`). Das Skript ändert eine einzelne Zeile, ist wiederholbar ausführbar und enthält keinen kopierten Espressif-Code. Das Problem ist bekannt und in neueren Versionen der mDNS-Komponente von Espressif behoben. Die Änderung wirkt auf das PlatformIO-Paket und damit auf alle Projekte auf dem Build-Rechner, die dasselbe ESP-IDF verwenden.
* **LED Einstellungen:** zusätzliche Helligkeitsstufen (1, 2 und 3 %), die Power LED lässt sich dauerhaft abschalten. Status LED und die LED des Funkmoduls sind davon nicht betroffen. Änderungen werden nach einem Neustart aktiv.
* **Build:** Der Versionsstring wird ohne Zeilenumbruch gelesen (`append_version_to_progname.py`).

### Neustart über die WebUI
Unter Einstellungen und Firmware gibt es den Button "Modul neu starten", sodass die Stromversorgung dafür nicht mehr getrennt werden muss. Die Funktion steht auch als `POST /reboot.json` zur Verfügung und benötigt wie die Einstellungen die Anmeldung (Header `Authorization: Token <token>`, siehe `/login.json`). Nach dem Neustart muss die CCU Software ebenfalls neu gestartet werden.

### Bekannte Einschränkungen
* Nach einem Neustart der Platine (z.B. bei Stromausfall) findet kein automatischer Reconnect statt, in diesem Fall muss die CCU Software daher neu gestartet werden.
* Die Stromversorgung mittels des Funkmoduls RPI-RF-MOD darf nur erfolgen, wenn keine andere Stromversorgung (USB oder PoE) angeschlossen ist.

### Werksreset
Die Firmware kann per Taster auf Werkseinstellungen zurückgesetzt werden:
1. Platine vom Strom trennen
2. Taster drücken und gedrückt halten
3. Stromversorgung wiederherstellen
4. Nach ca. 4 Sekunden fängt die rote Status LED schnell zu blinken an und die grüne Power LED hört auf zu leuchten
5. Taster kurz loslassen und wieder drücken und gedrückt halten
6. Nach ca. 4 Sekunden leuchten die grüne Power LED und die rote Status LED für eine Sekunde
7. Danach ist der Werkreset abgeschlossen und es folgt der normale Bootvorgang

### Blinkcodes der LEDs
#### RPI-RF-MOD
Siehe Hilfe zum RPI-RF-MOD

#### Grüne Power LED und rote Status LED
* Blinken abwechselnd mit grüner Power LED: System bootet
* Schnelles Blinken der roten Status LED, grüne Power LED leuchtet nicht: Siehe Werksreset
* Schnelles Blinken der roten Status LED, grüne Power LED leuchtet dauerhaft: Firmware Update wird eingespielt
* Langsames Blinken der roten Status LED, grüne Power LED leuchtet dauerhaft: Es ist ein Firmware Update verfügbar
* Dauerhaftes Leuchten der grünen Power LED: Sytem ist gestartet

### Firmware Updates
Firmware Updates sind fertig kompiliert in den Releases dieses Repositories zu finden und können per Webinterface eingespielt werden. Zum Übernehmen der Firmware muss die Platine neu gestartet werden, dafür kann der Neustart-Button in der WebUI genutzt werden. Zu jedem Release gehört eine `.elf` Datei, mit der sich Backtraces eines Absturzes im seriellen Log auflösen lassen (`addr2line`). Sie passt immer nur zu der `.bin` Datei desselben Releases.

### Einbindung in piVCCU3 und debmatic
Die Unterstützung für die Platine HB-RF-ETH ist in piVCCU3 ab Version 3.51.6-41 und in debmatic ab Version 3.51.6-46 eingebaut. Die Installation der Platine erfolgt über das Paket "hb-rf-eth". Weiteres Details findet man in der Installationsanleitung von piVCCU3 bzw. debmatic.

### Wo bekomme ich die Hardware her?
Die Platine ist veröffentlicht auf [Github](https://github.com/alexreinert/PCB/?tab=readme-ov-file#hb-rf-eth) und kann selbst gefertigt werden.
Alternativ kann diese auch als Bausatz mit vollständig vorbestückten SMD Bauteilen bei [viopcb](https://www.viopcb.de/Bausatz-HB-RF-ETH-mit-PoE) gekauft werden.

### Roadmap
Folgende Punkte sind angedacht für zukünftige Releases. Die Sortierung ist als zufällig anzusehen und es ist nicht garantiert, dass alle Punkte auch umgesetzt werden.

* Transportverschlüsselung raw-uart
* LED Fading
* SNMP
* CheckMK Agent
* LAN GW Modus
* AskSin Analyzer Light

### Lizenz und Urheber
Die Firmware steht unter der [Creative Commons Attribution-NonCommercial-ShareAlike 4.0 International Lizenz](https://creativecommons.org/licenses/by-nc-sa/4.0/) (CC BY-NC-SA 4.0), siehe [LICENSE.md](LICENSE.md). Dieser Fork steht unverändert unter derselben Lizenz.

* **Namensnennung:** Copyright © 2022 Alexander Reinert, [alexreinert/HB-RF-ETH](https://github.com/alexreinert/HB-RF-ETH). Erweiterungen (REST-API, MQTT) von [irqnet](https://github.com/irqnet/HB-RF-ETH). Änderungen dieses Forks sind im Abschnitt [Änderungen gegenüber dem Fork von irqnet](#änderungen-gegenüber-dem-fork-von-irqnet) beschrieben.
* **Nicht kommerziell:** Die Firmware darf nicht für kommerzielle Zwecke genutzt oder weitergegeben werden.
* **Weitergabe unter gleichen Bedingungen:** Abgeleitete Werke, auch Änderungen an diesem Fork, müssen unter derselben Lizenz stehen.
* Die Lizenzköpfe in den Quelldateien bleiben unverändert. Dieser Fork ist nicht vom ursprünglichen Autor oder von irqnet autorisiert oder unterstützt.
* Enthaltener Code von Drittanbietern behält seine eigene Lizenz, zum Beispiel ESP-IDF von Espressif Systems (Apache License 2.0).
