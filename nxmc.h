#pragma once

#ifndef MAINLIB_H
#define MAINLIB_H

#include <Arduino.h>

/**
 * Mindestgroesse des args-Arrays, das an Item::cmd() uebergeben wird.
 * args[0] bis args[NX_MIN_ARGS-1] existieren immer (ggf. leer),
 * bei mehr Argumenten ist das Array entsprechend groesser.
 */
#ifndef NX_MIN_ARGS
#define NX_MIN_ARGS 8
#endif

class Item {
    public:
      Item* __next = NULL;
		  //Item();
      virtual void setup();
      virtual void loop();
      virtual void loopActive();
      virtual void display();
      virtual bool cmd(String args[]);
      virtual String name();
      virtual String type();
      virtual String val(String name);
      virtual void page(Print* out, String param);
      virtual void pageDetail(Print* out);
      boolean isActive();
      virtual void activate();
      virtual void serial_print();
    protected:
      boolean active = false;
};

/**
 * Liefert die vergangenen Millisekunden seit time zurueck.
 */
extern int since(int time);

#ifndef NX_BLINK_INTERVAL_MS
#define NX_BLINK_INTERVAL_MS 500
#endif

class Pin : public Item {
    public:
      int pin;
      int value = -1;
      String _name = "";
      String mode;
      String comment = "";
      /** Umschaltintervall im Modus "out_blink". */
      unsigned long blink_interval = NX_BLINK_INTERVAL_MS;
      /**  dir="in"|"out" */
		  Pin(int pin, String dir, String* _name = NULL);
      virtual bool cmd(String args[]);
      virtual String name();
      virtual String type();
      virtual String val(String name);
      virtual void loopActive();
      virtual void page(Print* out, String param);
      virtual void pageDetail(Print* out);
      virtual void serial_print();
    protected:
      /** Zuletzt geschriebener Wert; "out"/"pwm" schreiben nur bei Aenderung. */
      int written = -1;
      unsigned long last_toggle = 0;
      void setupPinMode(int mode); 
      void writeDigital(int val);
      void writeAnalog(int val);
};

class HotPin : public Item {
    public:
      int pin;
      int value = -1;
      String _name;
      int lasttrigger = 0;
      int threshold = 500;
		  HotPin(int pin);
      virtual bool cmd(String args[]);
      virtual String name();
      virtual String type();
      virtual String val(String name);
      virtual void loopActive();
      virtual void page(Print* out, String param);
      virtual void pageDetail(Print* out);
};

#ifndef NX_ANALOG_INTERVAL_MS
#define NX_ANALOG_INTERVAL_MS 100
#endif

/**
 * Liest einen Analog-Pin alle interval ms (nicht in jedem Loop:
 * analogRead in jedem Durchlauf stoert auf dem ESP32 das WLAN).
 */
class AnalogPin : public Item {
    public:
      int pin;
      int value = -1;
      bool print_serial = false;
      String _name = "";
      String comment = "";
      unsigned long interval = NX_ANALOG_INTERVAL_MS;
		  AnalogPin(int pin, unsigned long interval = NX_ANALOG_INTERVAL_MS);
      virtual bool cmd(String args[]);
      virtual String name();
      virtual String type();
      virtual String val(String name);
      virtual void loopActive();
      virtual void page(Print* out, String param);
      virtual void pageDetail(Print* out);
      virtual void serial_print();
    protected:
      unsigned long last_read = 0;
};


extern int getMainDelay();
extern void processCommand(String cmd);
extern void processScript(String cmd, bool loop=false);
extern void nx_println(String str);
extern void nx_init(String name, bool use_flash);
extern String nx_name();
/** Meldet ein Feature der Firmware (z.B. "stepper"); doppelte werden ignoriert. */
extern void nx_feature_add(String feature);
/** Alle Features als JSON-Array, z.B. ["nxesp","nxmc","stepper"] (GET /nxfeatures, Befehl nxfeatures). */
extern String nx_features();
extern void items_loop(bool serial_print=false);
extern boolean items_cmd(String args[]);
extern Item* add_item(Item* item);
extern Item* item_get_root();
extern Item* item_get(String name);
extern void nx_script();

#endif
