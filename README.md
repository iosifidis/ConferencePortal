# Conference Captive Portal & Linktree (Banana Pi BPI-Leaf-S3)

![Banana Pi BPI-Leaf-S3](bpi_leaf_s3_banner.jpg)

Ένα ολοκληρωμένο, αυτόνομο **Captive Portal** και **Linktree Hub** για συνέδρια, εκδηλώσεις και workshops, σχεδιασμένο για το **Banana Pi BPI-Leaf-S3 (ESP32-S3)**.

> **Τι είναι το Banana Pi BPI-Leaf-S3;**  
> Είναι μια μικρού μεγέθους, χαμηλής κατανάλωσης πλακέτα ανάπτυξης βασισμένη στον μικροελεγκτή **ESP32-S3** (Dual-Core 240 MHz), με ενσωματωμένο **Wi-Fi / Bluetooth LE**, θύρα **USB-C**, **8 MB Flash**, **2 MB PSRAM** και ενσωματωμένο **RGB NeoPixel LED**. Χάρη στο μικρό της μέγεθος και τη δυνατότητα τροφοδοσίας από οποιαδήποτε θύρα USB ή power bank, είναι ιδανική για χρήση ως φορητός, αυτόνομος σταθμός υποδοχής Wi-Fi σε χώρους εκδηλώσεων.  
> Επίσημη τεκμηρίωση: [Banana Pi Wiki](https://docs.banana-pi.org/en/BPI-Leaf-S3/BananaPi_BPI-Leaf-S3) • [BPI-Steam Leaf-S3 Docs](https://bpi-steam.com/Leaf_S3_doc/en/)

Λειτουργεί χωρίς εξωτερικές βιβλιοθήκες (μόνο με το επίσημο ESP32 Arduino Core) και δεν απαιτεί σύνδεση στο internet για να σερβίρει τη σελίδα υποδοχής, τα κουμπιά πληροφοριών, το live banner ανακοινώσεων και τα εργαλεία διαχείρισης.

---

## Τι κάνει το Project

Όταν ένα συνέδριο έχει μεγάλο ή δύσκολο κωδικό Wi-Fi, οι συμμετέχοντες δυσκολεύονται να συνδεθούν. Το **BPI-Leaf-S3** λύνει αυτό το πρόβλημα λειτουργώντας ως **σταθμός υποδοχής (Onboarding Hub)**:

1. Εκπέμπει ένα ανοικτό (ή προαιρετικά κλειστό) Wi-Fi δίκτυο (`Conference-Welcome`).
2. Μόλις συνδεθεί ο σύνεδρος με το κινητό του, το **Captive Portal** ανοίγει αυτόματα στον browser.
3. Εμφανίζει (στα **Ελληνικά** ή **Αγγλικά** με κουμπί εναλλαγής `🇬🇧 English` / `🇬🇷 Ελληνικά` στην κορυφή):
   - **Live Banner Ανακοινώσεων** (με χρωματική σήμανση ανάλογα με τη σημασία).
   - **Κάρτα Κύριου Wi-Fi Συνεδρίου** με κουμπί **1-Tap Copy** για άμεση αντιγραφή του κωδικού.
   - **Έως 6 κουμπιά Linktree** (Πρόγραμμα, Ομιλητές, Χάρτης, Φόρμα Αξιολόγησης κ.λπ.).
   - **Offline Πληροφορίες** (π.χ. γραμματεία, πρώτες βοήθειες, αίθουσες).
4. Διαθέτει κρυφή σελίδα διαχείρισης (`/pinakas`) προστατευμένη με κωδικό (επίσης δίγλωσση EL/EN), όπου ο διοργανωτής αλλάζει live τα κείμενα και στις δύο γλώσσες, τα links και το banner, βλέπει **στατιστικά & analytics** και κάνει **Export σε CSV / JSON**.

### Στιγμιότυπα Οθόνης

| Σελίδα Επισκέπτη (Captive Portal) | Πίνακας Διαχείρισης (`/pinakas`) |
| :---: | :---: |
| ![Captive Portal](captive-portal.png) | ![Admin Panel](captive-portal-admin.png) |

---

## Τεχνικές Προδιαγραφές & Αρχιτεκτονική

- **Πλακέτα:** Banana Pi BPI-Leaf-S3 (ESP32-S3, Dual-Core 240 MHz, 8 MB Flash, 2 MB PSRAM)
- **Βιβλιοθήκες:** `WiFi.h`, `WebServer.h`, `DNSServer.h`, `Preferences.h` (όλες ενσωματωμένες στο `esp32:esp32` core)
- **Captive Portal Detection:** Υποστηρίζει τα endpoints ελέγχου συνδεσιμότητας για:
  - Android (`/generate_204`, `/gen_204`)
  - iOS / macOS (`/hotspot-detect.html`, `/library/test/success.html`)
  - Windows (`/connecttest.txt`, `/ncsi.txt`, `/redirect`)
- **Μόνιμη Αποθήκευση:** Όλες οι ρυθμίσεις και οι μετρητές αποθηκεύονται στη μνήμη Flash μέσω `Preferences` (NVS namespace `confportal`), ώστε να διατηρούνται μετά από διακοπή ρεύματος ή επανεκκίνηση.
- **Οπτική Ένδειξη (NeoPixel `GPIO48`):**
  - 🟠 **Πορτοκαλί:** Εκκίνηση / αρχικοποίηση
  - 🟢 **Πράσινο:** Έτοιμο σε λειτουργία
  - 🔵 **Στιγμιαίο Μπλε Flash:** Νέα προβολή σελίδας ή κλικ/αντιγραφή από επισκέπτη

---

## Αναλυτικός Οδηγός Εγκατάστασης, Build & Upload (Linux)

Ο παρακάτω οδηγός περιγράφει βήμα-βήμα τη διαδικασία σε Linux (δοκιμασμένο σε **Fedora Linux 45**) χρησιμοποιώντας το `arduino-cli` από το τερματικό.

### Βήμα 1: Έλεγχος σύνδεσης της πλακέτας
Σύνδεσε το **BPI-Leaf-S3** με καλώδιο USB-C στον υπολογιστή και έλεγξε αν αναγνωρίζεται από το σύστημα:

```bash
lsusb
```

Θα πρέπει να δεις μια γραμμή παρόμοια με:
```text
Bus 001 Device 010: ID 303a:80e0 Banana Pi BPI-Leaf-S3 Device
```

### Βήμα 2: Εγκατάσταση του `arduino-cli`
Κατέβασε και εγκατέστησε το `arduino-cli` στον φάκελο `~/.local/bin`:

```bash
mkdir -p ~/.local/bin
curl -fsSL https://raw.githubusercontent.com/arduino/arduino-cli/master/install.sh | BINDIR=~/.local/bin sh
```

*(Προαιρετικά, βεβαιώσου ότι ο φάκελος `~/.local/bin` βρίσκεται στο `PATH` σου, ή κάλεσε το εκτελέσιμο απευθείας ως `~/.local/bin/arduino-cli`.)*

### Βήμα 3: Ρύθμιση & Εγκατάσταση του ESP32 Board Core
Αρχικοποίησε το configuration του `arduino-cli`, πρόσθεσε το επίσημο Board Manager URL της Espressif και εγκατέστησε το `esp32:esp32` core:

```bash
~/.local/bin/arduino-cli config init --overwrite
~/.local/bin/arduino-cli config add board_manager.additional_urls https://espressif.github.io/arduino-esp32/package_esp32_index.json
~/.local/bin/arduino-cli core update-index
~/.local/bin/arduino-cli core install esp32:esp32
```

Για επιβεβαίωση ότι η πλακέτα **BPI-Leaf-S3** υποστηρίζεται:
```bash
~/.local/bin/arduino-cli board listall | grep -i leaf
```
Έξοδος:
```text
BPI-Leaf-S3                                 esp32:esp32:bpi_leaf_s3
```

### Βήμα 4: Ενεργοποίηση σειριακής θύρας (`/dev/ttyACM0`) στο Linux
Αν το σύστημα δεν εμφανίζει αυτόματα το `/dev/ttyACM0` (επειδή το module `cdc_acm` δεν έχει φορτωθεί ή ο χρήστης δεν έχει δικαιώματα εγγραφής):

1. Φόρτωσε τον kernel driver `cdc_acm`:
   ```bash
   sudo modprobe cdc_acm
   ```
2. Έλεγξε ότι εμφανίστηκε η θύρα:
   ```bash
   ls -la /dev/ttyACM*
   ```
3. Δώσε δικαιώματα εγγραφής στη θύρα:
   - **Προσωρινά (άμεσα, χωρίς logout):**
     ```bash
     sudo chmod a+rw /dev/ttyACM0
     ```
   - **Μόνιμα (ισχύει από το επόμενο login):**
     ```bash
     sudo usermod -aG dialout $USER
     ```

### Βήμα 5: Compile του κώδικα
Μετακινήσου στον φάκελο του project (ή δώσε τη διαδρομή του φακέλου `code/ConferencePortal`) και εκτέλεσε compile:

```bash
~/.local/bin/arduino-cli compile --fqbn esp32:esp32:bpi_leaf_s3 code/ConferencePortal
```

Επιτυχής έξοδος:
```text
Sketch uses 1079426 bytes (32%) of program storage space. Maximum is 3342336 bytes.
Global variables use 81196 bytes (24%) of dynamic memory, leaving 246484 bytes for local variables.
```

### Βήμα 6: Upload στην πλακέτα (και Bootloader Mode)
Εκτέλεσε το upload στη θύρα `/dev/ttyACM0`:

```bash
~/.local/bin/arduino-cli upload -p /dev/ttyACM0 --fqbn esp32:esp32:bpi_leaf_s3 code/ConferencePortal
```

#### Αν εμφανιστεί σφάλμα σύνδεσης (`Failed to connect to ESP32-S3: No serial data received`)
Αν η πλακέτα τρέχει προηγούμενο firmware που δεν κάνει αυτόματο reset σε bootloader mode, βάλε τη χειροκίνητα σε **Bootloader Mode**:
1. Κράτα πατημένο το κουμπί **BOOT** (`IO0`).
2. Όσο το κρατάς πατημένο, πάτα και άφησε το κουμπί **RST**.
3. Άφησε το κουμπί **BOOT**.
4. Αν επαναδημιουργηθεί το `/dev/ttyACM0` με τα προεπιλεγμένα δικαιώματα, τρέξε ξανά `sudo chmod a+rw /dev/ttyACM0`.
5. Τρέξε πάλι την εντολή `upload`.

Όταν ολοκληρωθεί το flash, το `esptool` θα κάνει `Hard resetting via RTS pin...` και το NeoPixel LED της πλακέτας θα ανάψει **πράσινο**.

---

## Αρχικές Ρυθμίσεις Κώδικα (πριν το Upload)

Στο αρχείο `code/ConferencePortal/ConferencePortal.ino` μπορείς να προσαρμόσεις τα βασικά στοιχεία πρόσβασης:

```cpp
static const char* PORTAL_AP_SSID  = "Conference-Welcome"; // Το Wi-Fi που εκπέμπει το BPI-Leaf-S3
static const char* PORTAL_AP_PASS  = "";                   // Κενό "" για ανοικτό, ή >=8 χαρακτήρες για κωδικό

static const char* ADMIN_PATH      = "/pinakas";           // Κρυφή διαδρομή διαχείρισης
static const char* ADMIN_USER      = "admin";              // Όνομα χρήστη για /pinakas
static const char* ADMIN_PASS      = "conf2026!";          // Κωδικός για /pinakas (ΑΛΛΑΞΤΕ ΤΟΝ!)
```

> Για αναλυτικές οδηγίες χρήσης κατά τη διάρκεια του συνεδρίου, διαχείριση banner, Linktree και analytics, δες το [Manual.md](Manual.md).

---

## Άδεια Χρήσης

Αυτό το έργο διατίθεται υπό την άδεια **GNU Affero General Public License v3.0 (AGPL-3.0)** — δες το αρχείο [LICENSE](LICENSE) για λεπτομέρειες.
