
#include <Arduino.h>

#include <time.h> // wegen setTime
#include <TimeLib.h> // paulstoffregen/Time


#include <nxmc.h>

#if defined(ESP32) || defined(ESP8266)
  #include <Preferences.h> // ESP8266 https://github.com/vshymanskyy/Preferences
  Preferences preferences;
#endif
#ifdef ESP32
  #include <ArduinoJson.h>
#endif


/**
 * Liefert die vergangenen Millisekunden seit time zurueck.
 */
int since(int time) {
  return millis()-time;
}

String _name = "esp";

void nx_init(String name, bool use_flash) {
  #if defined(ESP32) || defined(ESP8266)
    if (use_flash) {
      preferences.begin("nx", false);
      _name = preferences.getString("name", name);
      //unsigned int counter = preferences.getUInt("counter", 0);
      //preferences.putUInt("counter", counter);
      preferences.end();
    } else {
      _name = name;
    }
  #else
    _name = name;
  #endif
}
String nx_name() {
  return _name;
}

//Item::Item() {}
/** wird beim add_item aufgerufen */void Item::setup() {}
void Item::loop() {
  if (this->active) {
    this->loopActive();
  }
}
void Item::activate() {
  this->active = true;
}
void Item::display() {}
void Item::loopActive() {}
boolean Item::isActive() {
  return this->active;
}
String Item::name() { return "item";}
String Item::type() { return "item";}
bool Item::cmd(String args[]) {
  if (args[0].equalsIgnoreCase(this->name())) {
    if (args[1].equals("activate")) {
      this->activate();
      return true;
    } else if (args[1].equals("deactivate")) {
      this->active = false;
      return true;
    }
  }
  return false;
}
void Item::page(Print* out, String param) {
  out->println(F("Item"));
}
void Item::pageDetail(Print* out) {}
String Item::val(String name) {
  return "unknown";
}
void Item::serial_print() {}


String exec_button(String cmd, String title) {
    return String(F("<form action='/cmd' method='GET'><input type='hidden' name='redirect' value='1' /><input name='cmd' type='hidden' value='")) + cmd + F("' /><input type='submit' value='") + title + F("' /></form>");
}

Pin::Pin(int pin, String dir, String* _name) {
  this->pin = pin;
  this->_name = String("pin" + String(pin));
  this->mode = dir;
  if (_name != NULL) {
    this->_name = String(_name->c_str());
  }
}
bool Pin::cmd(String args[]) {
  if (this->_name.equalsIgnoreCase(args[0])) {
    if (args[1].equals("1") || args[1].equals("0")) {
      this->value = args[1].toInt();
      if (this->mode.equals("out_blink")) {
        this->mode = "out";
      }
    } else if (args[1].equals("blink")) {
      if (args[2].length() > 0) {
        this->blink_interval = args[2].toInt();
      }
      this->mode = "out_blink";
    } else if (args[1].equals("pulse")) {
      this->mode = "out_pulse";
    } else if (args[1].equals("tone")) {
      this->mode = "out_tone";
    } else if (args[1].equals("pwm")) {
      this->mode = "pwm";
      this->written = -1; // Wechsel von digital auf PWM immer ausgeben
      this->value = args[2].toInt();
    }
    return true;
  } else {
    return false;
  }
}
String Pin::name() {
  return this->_name;
}
String Pin::type() {
  return "Pin";
}
void Pin::setupPinMode(int mode) {
  #ifdef NX_NATIVE
    Serial.print(F("pinMode "));
    Serial.print(this->pin);
    Serial.print(F(" "));
    Serial.print(mode);
    Serial.println(F(" ;"));
  #else
    pinMode(this->pin, mode);
  #endif
}
void Pin::writeDigital(int val) {
  #ifdef NX_NATIVE
    Serial.print(F("digitalWrite "));
    Serial.print(this->pin);
    Serial.print(F(" "));
    Serial.print(val);
    Serial.println(F(" ;"));
  #else
  digitalWrite(this->pin, val);
  #endif
  this->written = val;
}
void Pin::writeAnalog(int val) {
  analogWrite(this->pin, val);
  this->written = val;
}
void Pin::loopActive() {
  if (this->mode.equals("init_out")) {
    this->setupPinMode(OUTPUT);
    this->mode = "out";
  } else if (this->mode.equals("init_in")) {
    this->setupPinMode(INPUT);
    this->mode = "in";
  }
  // nur bei Aenderung schreiben: analogWrite in jedem Loop stoert auf dem ESP32 das WLAN
  if (this->mode.equals("out") && this->value!=-1 && this->value!=this->written) {
    this->writeDigital(this->value);
  } else if (this->mode.equals("in")) {
    this->value = digitalRead(this->pin);
  } else if (this->mode.equals("out_pulse")) {
    this->writeDigital(1);
    delay(1000);
    this->writeDigital(0);
    this->mode = "out";
  } else if (this->mode.equals("out_tone")) {
    tone(this->pin, 440, 1000);
    this->writeDigital(0);
    this->mode = "out";
  } else if (this->mode.equals("out_blink") && millis() - this->last_toggle >= this->blink_interval) {
    this->last_toggle = millis();
    this->value = this->value==1 ? 0 : 1;
    this->writeDigital(this->value);
  } else if (this->mode.equals("pwm") && this->value!=this->written) {
    this->writeAnalog(this->value);
  }
}
String Pin::val(String name) {
  if (name.equals("mode")) {
    return String(this->mode);
  } else if (name.equals("value")) {
    return String(this->value);
  } else if (name.equals("pin")) {
    return String(this->pin);
  } else if (name.equals("comment")) {
    return this->comment;
  } else if (name.equals("blink_interval")) {
    return String(this->blink_interval);
  }
  return "";
}

void Pin::page(Print* out, String param) {
  out->print(this->name());
  out->print(F("Pin: "));
  out->print(this->pin);
  out->print(F(" Mode: "));
  out->print(this->mode);
  out->print(F(" Value: "));
  out->print(this->value);
  out->print(F(" Comment: "));
  out->print(this->comment);
  out->print(F("<div>"));
  out->print(exec_button(this->name()+" 1", "Ein"));
  out->print(exec_button(this->name()+" 0", "Aus"));
  out->print(exec_button(this->name()+" pulse", "Pulse"));
  out->print(F("</div>"));
}
void Pin::pageDetail(Print* out)  {
  out->print(F("Pin: "));
  out->print(this->pin);
  out->print(F("<br />Mode: "));
  out->print(this->mode);
  out->print(F("<br />Value: "));
  out->print(this->value);
  out->print(F("<br />Flags: "));
  if (this->value == 0) {
    out->print(F("gpio_is_low"));
  } else {
    out->print(F("gpio_is_high"));
  }
  out->print(F("<div>"));
  out->print(exec_button(this->name()+" 1", "Ein"));
  out->print(exec_button(this->name()+" 0", "Aus"));
  out->print(exec_button(this->name()+" pulse", "Pulse"));
  out->print(F("</div>"));
}
void Pin::serial_print() {
  if (this->mode.equals("in")) {
    Serial.print(F("?name="));
    Serial.print(this->_name);
    Serial.print(F("&kind=in&value="));
    Serial.print(this->value);
    Serial.print(F("&system="));
    Serial.println(nx_name());
  }
}


HotPin::HotPin(int pin) {
  this->pin = pin;
  this->_name = String("pin" + String(pin));
}
bool HotPin::cmd(String args[]) {
  if (this->_name.equalsIgnoreCase(args[0])) {
    if (args[1].equals("trigger")) {
      this->value = 1;
      this->lasttrigger = millis();
      digitalWrite(this->pin, 1);
      return true;
    } else {
      return false;
    }
  } else {
    return false;
  }
}
String HotPin::name() {
  return this->_name;
}
String HotPin::type() {
  return "HotPin";
}
void HotPin::loopActive() {
  if (since(this->lasttrigger) > this->threshold) {
    this->value = 0;
    digitalWrite(this->pin, 0);
  }
}
String HotPin::val(String name) {
  if (name.equals("mode")) {
    return "out";
  } else if (name.equals("value")) {
    return String(this->value);
  }
  return "";
}
void HotPin::page(Print* out, String param)  {
  out->print(F("Pin: "));
  out->print(this->pin);
  out->print(F("Value: "));
  out->print(this->value);
  out->print(F("Last Trigger: "));
  out->print(since(this->lasttrigger));
}
void HotPin::pageDetail(Print* out)  {

}


AnalogPin::AnalogPin(int pin, unsigned long interval) {
  this->pin = pin;
  this->interval = interval;
  this->_name = String("pin" + String(pin));
}
bool AnalogPin::cmd(String args[]) {
  if (this->_name.equalsIgnoreCase(args[0])) {
    if (args[1].equals("read")) {
      this->value = 1;
    } else if (args[1].equals("print")) {
      this->print_serial = true;
    } else if (args[1].equals("interval")) {
      this->interval = args[2].toInt();
    }
    return true;
  } else {
    return false;
  }
}
String AnalogPin::name() {
  return this->_name;
}
String AnalogPin::type() {
  return "AnalogPin";
}
void AnalogPin::loopActive() {
  if (this->value != -1 && millis() - this->last_read < this->interval) {
    return;
  }
  this->last_read = millis();
  this->value = analogRead(this->pin);
  if (this->print_serial) {
    Serial.print(String(this->name() + ":" + String(this->value)));
  }
}
String AnalogPin::val(String name) {
  if (name.equals("value")) {
    return String(this->value);
  } else if (name.equals("interval")) {
    return String(this->interval);
  }
  return "";
}
void AnalogPin::page(Print* out, String param) {
  out->print(this->name());
  out->print(F("Pin: "));
  out->print(this->pin);
  out->print(F(" Value: "));
  out->print(this->value);
  out->print(F(" Comment: "));
  out->print(this->comment);
}
void AnalogPin::pageDetail(Print* out)  {
  out->print(F("Pin: "));
  out->print(this->pin);
  out->print(F("<br />Value: "));
  out->print(this->value);
}
void AnalogPin::serial_print() {
  Serial.print(F("?name="));
  Serial.print(this->_name);
  Serial.print(F("&kind=a&value="));
  Serial.print(this->value);
  Serial.print(F("&system="));
  Serial.println(nx_name());
}

class PrintVal : public Item { 
  public:
    String item_name;
    String val_name;
    int interval = 100;
    int last = 0;
    PrintVal(String item_name, String val_name, int interval) {
        this->item_name = item_name;
        this->val_name = val_name;
        this->interval = interval;
    }
    void init() {}
    virtual void setup() override {}
    void loopActive() override {
      if (millis() > this->interval + this->last) {
        Item* item = item_get(this->item_name);
        if (item == NULL) return;
        Serial.println(String(
            "?system="+nx_name()+
            "&item="+this->item_name+
            "&name="+this->item_name+"&val="
          ) +  item->val(this->val_name));
        this->last = millis();
      }
    }
    String name() override {
        return item_name + "_" + val_name;
    }
    virtual void page(Print* out, String param) override {
        out->print(F("PrintVal"));
    }
    virtual String val(String name) override {
        return "";
    }
    virtual bool cmd(String args[]) override {
      return Item::cmd(args);
    }
};


class NxAlias : public Item { 
  public:
    String _name;
    String _to_name;
    NxAlias(String name, String to_name) {
      this->_name = name;
      this->_to_name = to_name;
    }
    void init() {}
    virtual void setup() override {}
    void loopActive() override {
    }
    String name() override {
        return this->_name;
    }
    virtual void page(Print* out, String param) override {
        out->print(F("NxAlias"));
    }
    virtual String val(String name) override {
        Item* item = item_get(this->_to_name);
        return item != NULL ? item->val(name) : "";
    }
    virtual bool cmd(String args[]) override {
      if (args[0].equalsIgnoreCase(this->_name)) {
        Item* item = item_get(this->_to_name);
        if (item == NULL) return false;
        args[0] = this->_to_name;
        return item->cmd(args);
      }
      return false;
    }
};


void processResponse(const char* str);

static String nx_feature_list = "\"nxesp\",\"nxmc\"";

void nx_feature_add(String feature) {
  String quoted = "\"" + feature + "\"";
  if (nx_feature_list.indexOf(quoted) >= 0) return;
  nx_feature_list += "," + quoted;
}

String nx_features() {
  return "[" + nx_feature_list + "]";
}

class NxCmds : public Item { 
  public:
    int rs485_pin = -1;
    void init() {}
    virtual void setup() override {}
    void loopActive() override {
    }
    String name() override {
        return "NxCmds";
    }
    virtual void page(Print* out, String param) override {
        out->print(F("NxCmds"));
    }
    virtual String val(String name) override {
        return "val";
    }
    bool cmd_gpio(String args[]) {
      if (args[1].equals("init_out")) {
        // genauer befehl   gpio init_out 1 ["Beschreibung"]
        Pin* pin = new Pin(args[2].toInt(), args[1]);
        pin->comment = args[3];
        add_item(pin)->activate();
        return true;
      } else if (args[1].equals("write")) {
        processCommand("pin" + args[2] + " " + args[3]);
        return true;
      }
      return false;
    }
    virtual bool cmd(String args[]) override {
      if (args[0].equals("settime")) {
        setTime(args[1].toInt());
        return true;
      } else if (args[0].equals("gpio")) { // 
        if (this->cmd_gpio(args)) {
          return true;
        }
      } else if (args[0].equals("hotpin")) {
        add_item(new HotPin(args[1].toInt()))->activate();
        return true;
      } else if (args[0].equals("n")) {
        if (!args[1].equals(nx_name())) {
          return true; // fuer ein anderes Geraet: ignorieren
        }
        args++; args++;
        return items_cmd(args);
      } else if (args[0].equals("rs485_init")) {
        this->rs485_pin = args[1].toInt();
        return true;
      } else if (args[0].equals("rs485_start")) {
        if (this->rs485_pin != -1) digitalWrite(this->rs485_pin, 1);
        return true;
      } else if (args[0].equals("rs485_end")) {
        if (this->rs485_pin != -1) {
          delay(100);
          digitalWrite(this->rs485_pin, 0);
        }
        return true;
      } else if (args[0].equals("nack")) {
        if (!args[1].equals(nx_name())) {
          return true; // fuer ein anderes Geraet: ignorieren
        }
        if (this->rs485_pin!=-1) digitalWrite(this->rs485_pin, 1);
        Serial.print(F("ack "));
        Serial.println(args[2]);
        Serial.flush();
        args++; args++;args++;
        items_cmd(args);
        if (this->rs485_pin!=-1) digitalWrite(this->rs485_pin, 0);
        return true;
      } else if (args[0].equals("ack")) {
        if (this->rs485_pin!=-1) digitalWrite(this->rs485_pin, 1);
        Serial.print(F("ack "));
        Serial.println(args[1]);
        Serial.flush();
        args++; args++;
        items_cmd(args);
        if (this->rs485_pin!=-1) digitalWrite(this->rs485_pin, 0);
        return true;
      } else if (args[0].equals("set_name")) {
        #if defined(ESP32) || defined(ESP8266)
        preferences.begin("nx", false);
        preferences.putString("name", args[1]);
        preferences.end();
        #endif
        return true;
      } else if (args[0].equals("nxfeatures")) {
        processResponse(nx_features().c_str());
        return true;
      } else if (args[0].equals("nxname")) {
        processResponse(nx_name().c_str());
        return true;
      } else if (args[0].equals("print_val")) {
        add_item(new PrintVal(args[1], args[2], args[3].toInt()))->activate();
        return true;
      } else if (args[0].equals("print")) {
        Item* item = item_get(args[1]);
        if (item == NULL) return false;
        Serial.println(item->val(args[2]));
        return true;
      } else if (args[0].equals("print_page")) {
        Item* item = item_get(args[1]);
        if (item == NULL) return false;
        item->page(&Serial, "");
        return true;
      } else if (args[0].equals("alias")) {
        add_item(new NxAlias(args[1], args[2]))->activate();
        return true;
      }
      return false;
    }
};

Item* root = new NxCmds();

void items_loop(bool serial_print) {
  if (root != NULL) {
    Item* current = root;
    while (current->__next != NULL) {
      current->loop();
      if (serial_print) {
        current->serial_print();
      }
      current = current->__next;
    }
    current->loop();
  }
  if (serial_print) {
    Serial.flush();
  }
}

/**
 * Zerlegt s an Leerzeichen (mehrfache Leerzeichen zaehlen als eins).
 * Text in "..." bleibt ein Teil, auch mit Leerzeichen; darin steht \" fuer "
 * und \\ fuer \. Fehlt das schliessende ", reicht der Teil bis zum Ende.
 * Schreibt hoechstens max Teile nach res (res==NULL: nur zaehlen)
 * und liefert die Anzahl aller Teile zurueck.
 */
int split(const String& s, String res[], int max) {
  int count = 0;
  int len = s.length();
  int i = 0;
  while (i < len) {
    while (i < len && isspace(s.charAt(i))) i++;
    if (i >= len) break;
    String part = "";
    bool quoted = false;
    while (i < len && (quoted || !isspace(s.charAt(i)))) {
      char c = s.charAt(i);
      if (c == '"') {
        quoted = !quoted;
      } else if (quoted && c == '\\' && i + 1 < len
                 && (s.charAt(i + 1) == '"' || s.charAt(i + 1) == '\\')) {
        i++;
        part += s.charAt(i);
      } else {
        part += c;
      }
      i++;
    }
    if (res != NULL && count < max) {
      res[count] = part;
    }
    count++;
  }
  return count;
}

/** Legt ein args-Array mit mindestens NX_MIN_ARGS (leeren) Elementen an. */
String* new_args(int count) {
  return new String[count > NX_MIN_ARGS ? count : NX_MIN_ARGS];
}

boolean items_cmd(String args[]) {
  if (root != NULL) {
    Item* current = root;
    while (true) {
      if (current->cmd(args)) {
        return true;
      }
      current = current->__next;
      if (current == NULL) break;
    }  
  }
  return false;
}

Item* add_item(Item* item) {
  if (root == NULL) {
    root = item;
  } else {
    Item* current = root;
    while (current->__next != NULL) {
      current = current->__next;
    }
    current->__next = item;
  }
  item->setup();
  return item;
}

Item* item_get_root() {
  return root;
}

Item* item_get(String name) {
  for (Item* current = root; current != NULL; current = current->__next) {
    if (current->name().equals(name)) {
      return current;
    }
  }
  return NULL;
}

void processResponse(const char* str) {
  //#ifdef NX_SERVER
  //  pages_response_async(str);
  //#endif
  //#ifdef NX_SERIAL
  //  #ifdef NX_SERIAL_RESPONSE
  //  Serial.println(str);
  //  #endif
  // #endif 
  String r[NX_MIN_ARGS] = {"response", str};
  items_cmd(r);
}


void processCommandArray(String args[], String cmd) {
  if (!items_cmd(args)) {
    if (!args[0].equals("response")) {
      processResponse(String("Error: Unknown CMD." + cmd).c_str());
    }
  } 
}

void processCommand(String cmd) {
  cmd.trim();
  if (cmd.length() == 0) {
    return;
  }
  String* args = NULL;
  // JSON
  #ifdef ESP32
    if (cmd.charAt(0)=='[') {
      JsonDocument doc;
      if (deserializeJson(doc, cmd)) {
        processResponse(String("Error: Invalid JSON." + cmd).c_str());
        return;
      }
      JsonArray array = doc.as<JsonArray>();
      args = new_args(array.size());
      int i = 0;
      for(JsonVariant v : array) {
        args[i] = v.as<String>();
        i++;
      }
    }
  #endif

  if (args == NULL) {
    int count = split(cmd, NULL, 0);
    args = new_args(count);
    split(cmd, args, count);
  }
  args[0].toLowerCase();
  processCommandArray(args, cmd);
  delete[] args;
}

/** Fuehrt cmd zeilenweise aus; leere Zeilen werden uebersprungen. */
void processScript(String cmd, bool loop) {
  int start = 0;
  while (start < (int)cmd.length()) {
    int end = cmd.indexOf('\n', start);
    if (end == -1) {
      end = cmd.length();
    }
    String line = cmd.substring(start, end);
    line.trim();
    if (line.length() > 0) {
      processCommand(line);
      if (loop) items_loop();
    }
    start = end + 1;
  }
}

void nx_script() {
  #ifdef ESP32
    preferences.begin("nx", false);
    if (preferences.isKey("script")) {
      processScript(preferences.getString("script", ""), true);
    }
    preferences.end();
  #endif
}

void nx_println(String str) {
  #ifdef NX_NATIVE
  Serial.println(str);
  #endif
  processCommand("response " + str);
}
